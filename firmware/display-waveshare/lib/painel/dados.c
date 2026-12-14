#include "dados.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define EMUS_BASE 0x19B50000u   // base 0x19B5 (configuravel no EMUS Control Panel), ID de 29 bits

// Limites de aviso: PROPOSTAS, a equipe precisa confirmar.
#define AVISO_TCEL 55.0f        // limite da regra: 60 C (EV.8.5.2)
#define AVISO_TMOT 110.0f       // maximo do datasheet: 130 C

// Depois deste tempo sem receber, o sinal deixa de valer.
static const uint16_t VALIDADE_MS[S_TOTAL] = {
    [S_RPM] = 300, [S_TORQUE] = 300, [S_VBUS] = 300, [S_TMOT] = 300, [S_TINV] = 300,
    [S_HB] = 1500,
    [S_EMCY] = 0,               // 0 = nao expira: vale ate chegar "erro apagado" (codigo 0)
    [S_VMIN] = 5000, [S_TCEL] = 5000, [S_SOC] = 5000, [S_PROT] = 5000, [S_REDUZ] = 5000,
    [S_ESTADO] = 300, [S_APPS] = 300, [S_FREIO] = 300, [S_FALHAS] = 300,
};

static int16_t i16_le(const uint8_t *b) { return (int16_t)(b[0] | b[1] << 8); }
static int32_t i32_le(const uint8_t *b) {
    return (int32_t)((uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24);
}

static void guarda(dados_t *d, sinal_id_t s, float v, uint32_t t) {
    d->s[s] = (sinal_t){ v, t, true };
}

void dados_iniciar(dados_t *d) { memset(d, 0, sizeof *d); }

bool dados_receber(dados_t *d, uint32_t id, bool ext, const uint8_t *b, uint8_t dlc, uint32_t t) {
    if (ext) {
        switch (id) {
        case EMUS_BASE + 0x0001:                    // tensoes: 0,01 V com base de 2,00 V
            if (dlc < 1) return false;
            guarda(d, S_VMIN, 2.0f + 0.01f * b[0], t);
            return true;
        case EMUS_BASE + 0x0007:                    // diagnostico
            if (dlc < 5) return false;
            // 23 bits uteis: cabem exatos num float (24 bits de mantissa)
            guarda(d, S_PROT, (float)((uint32_t)i32_le(b) & 0x7FFFFFu), t);
            guarda(d, S_REDUZ, (float)(b[4] & 0x3F), t);
            return true;
        case EMUS_BASE + 0x0008:                    // temperatura das celulas: base -100 C
            if (dlc < 2) return false;
            guarda(d, S_TCEL, (float)b[1] - 100.0f, t);
            return true;
        case EMUS_BASE + 0x0500:                    // carga
            if (dlc < 7) return false;
            guarda(d, S_SOC, b[6], t);
            return true;
        }
        return false;
    }
    switch (id) {
    case 0x381:                                     // TPDO3
        if (dlc < 4) return false;
        guarda(d, S_TMOT, i16_le(b), t);            // 4600h:03
        guarda(d, S_TORQUE, i16_le(b + 2) * 0.0625f, t);   // 4602h:0C
        return true;
    case 0x481:                                     // TPDO4
        if (dlc < 3) return false;
        guarda(d, S_VBUS, (uint16_t)i16_le(b) * 0.0625f, t);   // 5100h:03
        guarda(d, S_TINV, (int8_t)b[2], t);         // 5100h:04
        return true;
    case 0x444:                                     // TPDO5
        if (dlc < 4) return false;
        guarda(d, S_RPM, (float)i32_le(b), t);      // 606Ch
        return true;
    case 0x701:
        guarda(d, S_HB, dlc ? b[0] : 0, t);
        return true;
    case 0x081:
        if (dlc < 2) return false;
        guarda(d, S_EMCY, (uint16_t)i16_le(b), t);
        return true;
    case 0x500:                                     // ECU: layout proposto, ver README
        if (dlc < 5) return false;
        guarda(d, S_ESTADO, b[0], t);
        guarda(d, S_APPS, b[1], t);
        guarda(d, S_FREIO, b[3], t);
        guarda(d, S_FALHAS, b[4], t);
        return true;
    }
    return false;
}

bool dados_ler(const dados_t *d, sinal_id_t s, uint32_t agora, float *v) {
    const sinal_t *x = &d->s[s];
    bool ok = x->visto && (VALIDADE_MS[s] == 0 || agora - x->t_ms <= VALIDADE_MS[s]);
    *v = ok ? x->v : NAN;
    return ok;
}

static void alerta(painel_t *p, nivel_t n, const char *titulo, const char *detalhe) {
    p->alerta = n;
    snprintf(p->titulo, sizeof p->titulo, "%s", titulo);
    snprintf(p->detalhe, sizeof p->detalhe, "%s", detalhe);
}

// Protecoes do EMUS por bit (pagina 12 do protocolo 3.2.3), da mais util ao piloto para a menos.
static const struct { uint8_t bit; const char *texto; } PROTECOES[] = {
    { 11, "Célula quente demais" },          { 4, "Módulo de célula quente demais" },
    { 5, "Fuga de isolação detectada" },     { 2, "Corrente de descarga alta demais" },
    { 0, "Célula com tensão baixa" },        { 1, "Célula com tensão alta" },
    { 3, "Corrente de carga alta demais" },  { 6, "Sem comunicação com as células" },
    { 20, "Fio de célula rompido" },         { 12, "Sem sensor de corrente" },
    { 19, "Sensor de temperatura perdido" }, { 13, "Tensão do pack baixa" },
    { 14, "Tensão do pack alta" },           { 15, "Célula fria demais" },
    { 18, "Módulo de célula frio demais" },
};
#define PROT_CARREGADOR (1u << 10)   // apenas "carregador ligado": nao e falha

static const char *texto_protecao(uint32_t f) {
    for (unsigned i = 0; i < sizeof PROTECOES / sizeof *PROTECOES; i++)
        if (f & (1u << PROTECOES[i].bit)) return PROTECOES[i].texto;
    return "Proteção ativa: ver EMUS Control Panel";
}

void painel_montar(const dados_t *d, const painel_cfg_t *cfg, uint32_t agora, painel_t *p) {
    memset(p, 0, sizeof *p);
    float torque, est, fal, prot, reduz, hb, emcy;
    char txt[72];

    dados_ler(d, S_VBUS, agora, &p->v);
    dados_ler(d, S_TMOT, agora, &p->tmot);
    dados_ler(d, S_TINV, agora, &p->tinv);
    dados_ler(d, S_SOC, agora, &p->soc);
    dados_ler(d, S_TCEL, agora, &p->tcel);
    dados_ler(d, S_APPS, agora, &p->acel);
    dados_ler(d, S_FREIO, agora, &p->freio);
    dados_ler(d, S_RPM, agora, &p->rpm);
    dados_ler(d, S_TORQUE, agora, &torque);
    p->kw = p->rpm * torque / 9549.3f;              // NAN se faltar qualquer um dos dois
    p->rpm = fabsf(p->rpm);
    p->vel_kmh = (cfg->relacao > 0 && cfg->raio_pneu_m > 0)
               ? p->rpm / cfg->relacao * 6.2831853f * cfg->raio_pneu_m * 0.06f : NAN;

    bool tem_ecu = dados_ler(d, S_ESTADO, agora, &est);
    unsigned e = tem_ecu ? (unsigned)est : 0;
    p->rtd = !tem_ecu ? RTD_SEM_DADO : (e & EST_RTD) ? RTD_ATIVO : RTD_DESLIGADO;
    p->ts_ativa = e & EST_TS;
    p->freio_ok = e & EST_FREIO;
    p->start_ok = e & EST_START;

    unsigned f = dados_ler(d, S_FALHAS, agora, &fal) ? (unsigned)fal : 0;
    uint32_t pr = dados_ler(d, S_PROT, agora, &prot) ? (uint32_t)prot & ~PROT_CARREGADOR : 0;
    unsigned rd = dados_ler(d, S_REDUZ, agora, &reduz) ? (unsigned)reduz : 0;
    bool sevcon = dados_ler(d, S_HB, agora, &hb);
    unsigned em = dados_ler(d, S_EMCY, agora, &emcy) ? (unsigned)emcy : 0;

    p->bms = (pr || (f & FAL_BMS)) ? LAMP_FALHA : (isnan(prot) ? LAMP_SEM_DADO : LAMP_OK);
    p->imd = !tem_ecu ? LAMP_SEM_DADO : (f & FAL_IMD) ? LAMP_FALHA : LAMP_OK;
    p->apps = !tem_ecu ? LAMP_SEM_DADO : (f & FAL_APPS) ? LAMP_FALHA : LAMP_OK;
    p->can = sevcon ? LAMP_OK : LAMP_FALHA;
    p->destaca_tcel = p->tcel >= AVISO_TCEL;        // falso com NAN
    p->destaca_tmot = p->tmot >= AVISO_TMOT;

    // Um alerta por vez, do mais grave para o menos grave.
    if (f & FAL_IMD) {
        alerta(p, ALERTA_FALHA, "Falha de isolamento (IMD)", "Pare em local seguro e espere a equipe.");
    } else if (p->bms == LAMP_FALHA) {
        alerta(p, ALERTA_FALHA, "Falha do BMS: pare o carro",
               pr ? texto_protecao(pr) : "Sinal de falha recebido da ECU");
    } else if (f & FAL_APPS) {
        alerta(p, ALERTA_FALHA, "Falha no acelerador", "Solte o pedal. Os dois sensores não concordam.");
    } else if (em) {
        snprintf(txt, sizeof txt, "Código 0x%04X. Avise a equipe.", em);
        alerta(p, ALERTA_FALHA, "Falha do inversor", txt);
    } else if (!sevcon) {
        alerta(p, ALERTA_AVISO, "Sem sinal do inversor", "Verifique o cabo CAN e a chave do Sevcon.");
    } else if (p->destaca_tcel) {
        snprintf(txt, sizeof txt, "Célula em %d °C. O limite é 60 °C.", (int)lroundf(p->tcel));
        alerta(p, ALERTA_AVISO, "Bateria quente: reduza", txt);
    } else if (p->destaca_tmot) {
        snprintf(txt, sizeof txt, "Motor em %d °C. O máximo é 130 °C.", (int)lroundf(p->tmot));
        alerta(p, ALERTA_AVISO, "Motor quente: reduza", txt);
    } else if (rd) {
        alerta(p, ALERTA_AVISO, "BMS pede menos potência",
               (rd & 1) ? "Célula perto da tensão mínima." :
               (rd & 2) ? "Corrente de descarga alta." : "Temperatura ou comunicação no limite.");
    }
}
