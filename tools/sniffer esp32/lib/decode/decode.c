/*
 * decode.c - decodificação CANopen do Sevcon Gen4 (ver decode.h).
 *
 * Regras deste arquivo, para ele poder ir para o STM32 sem mudança:
 *   - nada de hardware (nem Arduino.h, nem registradores);
 *   - nada de printf/snprintf: no STM32 com newlib-nano, "%f" e "%llu" não
 *     funcionam sem configuração extra. As funções s_* abaixo fazem a
 *     formatação na mão, escrevendo num buffer com tamanho controlado;
 *   - nada de malloc: tabelas de tamanho fixo.
 */
#include "decode.h"

#include <string.h>

#include "od.h"
#include "od_sevcon.h"

/* ====================================================================== */
/* Escrita em buffer (substitui o snprintf)                                */
/* ====================================================================== */

typedef struct {
    char  *p;       /* próxima posição livre */
    size_t livre;   /* quantos caracteres ainda cabem (sem contar o '\0') */
    size_t n;       /* quantos já foram escritos */
} saida_t;

static void s_ini(saida_t *s, char *buf, size_t tam)
{
    s->p = buf;
    s->n = 0;
    s->livre = tam ? tam - 1u : 0u;
    if (tam) buf[0] = '\0';
}

static void s_c(saida_t *s, char c)
{
    if (s->livre == 0) return;          /* buffer cheio: corta, nunca estoura */
    *s->p++ = c;
    *s->p = '\0';
    s->livre--;
    s->n++;
}

static void s_str(saida_t *s, const char *t)
{
    while (*t) s_c(s, *t++);
}

static void s_u64(saida_t *s, uint64_t v)
{
    char tmp[20];
    int i = 0;
    do { tmp[i++] = (char)('0' + (int)(v % 10u)); v /= 10u; } while (v);
    while (i) s_c(s, tmp[--i]);
}

static uint64_t modulo(int64_t v)
{
    return v < 0 ? (uint64_t)(-(v + 1)) + 1u : (uint64_t)v;
}

static void s_i64(saida_t *s, int64_t v)
{
    if (v < 0) s_c(s, '-');
    s_u64(s, modulo(v));
}

static void s_hex(saida_t *s, uint64_t v, int digitos)
{
    static const char H[] = "0123456789ABCDEF";
    for (int i = digitos - 1; i >= 0; i--) s_c(s, H[(v >> (4 * i)) & 0xFu]);
}

/* Número com 'casas' decimais fixas: s_fix(s, 12345, 2) escreve "123.45" */
static void s_fix(saida_t *s, int64_t v, int casas)
{
    uint64_t p10 = 1;
    for (int i = 0; i < casas; i++) p10 *= 10u;
    uint64_t a = modulo(v);
    if (v < 0) s_c(s, '-');
    s_u64(s, a / p10);
    if (casas > 0) {
        uint64_t f = a % p10;
        s_c(s, '.');
        for (uint64_t d = p10 / 10u; d > 0; d /= 10u) s_c(s, (char)('0' + (int)((f / d) % 10u)));
    }
}

static void s_float(saida_t *s, float v, int casas)
{
    float m = 1.0f;
    for (int i = 0; i < casas; i++) m *= 10.0f;
    float x = v * m;
    if (x != x) { s_str(s, "nan"); return; }
    if (x > 9.0e18f || x < -9.0e18f) { s_str(s, "fora-de-faixa"); return; }
    s_fix(s, (int64_t)(x < 0 ? x - 0.5f : x + 0.5f), casas);
}

/* Bytes em hexadecimal, sem espaço: 01A2FF */
static void s_bytes(saida_t *s, const uint8_t *d, unsigned n)
{
    for (unsigned i = 0; i < n; i++) s_hex(s, d[i], 2);
}

/* ====================================================================== */
/* Dicionário de objetos                                                   */
/* ====================================================================== */

const od_obj_t *od_buscar(uint16_t indice, uint8_t sub)
{
    uint32_t chave = ((uint32_t)indice << 8) | sub;
    int ini = 0, fim = OD_N_OBJS - 1;
    while (ini <= fim) {                      /* busca binária: tabela ordenada */
        int meio = (ini + fim) / 2;
        uint32_t k = ((uint32_t)OD_OBJS[meio].indice << 8) | OD_OBJS[meio].sub;
        if (k == chave) return &OD_OBJS[meio];
        if (k < chave) ini = meio + 1; else fim = meio - 1;
    }
    return NULL;
}

/* Quantas casas decimais mostrar para uma escala: 0.0625 -> 2, 0.1 -> 1 */
static int casas_para(float escala)
{
    int d = 0;
    if (escala < 0) escala = -escala;
    while (escala < 0.95f && d < 4) { escala *= 10.0f; d++; }
    return d;
}

static int com_sinal(uint8_t tipo)
{
    return tipo == OD_INT8 || tipo == OD_INT16 || tipo == OD_INT24 ||
           tipo == OD_INT32 || tipo == OD_INT64;
}

static unsigned bits_do_tipo(uint8_t tipo)
{
    switch (tipo) {
    case OD_BOOL: case OD_INT8: case OD_UINT8:   return 8;
    case OD_INT16: case OD_UINT16:               return 16;
    case OD_INT24: case OD_UINT24:               return 24;
    case OD_INT64: case OD_UINT64:               return 64;
    default:                                     return 32;
    }
}

/* Lê 'n' bits a partir do bit 'ini' (CANopen é little-endian: o bit 0 é o
 * bit menos significativo do byte 0). */
static uint64_t ler_bits(const uint8_t *d, unsigned ini, unsigned n)
{
    uint64_t v = 0;
    for (unsigned i = 0; i < n; i++) {
        unsigned b = ini + i;
        if ((d[b >> 3] >> (b & 7u)) & 1u) v |= (uint64_t)1u << i;
    }
    return v;
}

static void s_unidade(saida_t *s, const char *u)
{
    if (u && u[0]) { s_c(s, ' '); s_str(s, u); }
}

/* Escreve o valor físico de um objeto: bruto -> (sinal) -> * escala -> unidade */
static void s_valor(saida_t *s, const od_obj_t *o, uint64_t bruto, unsigned bits)
{
    if (o == NULL || o->tipo == OD_OCTETS || o->tipo == OD_DOMAIN) {
        s_str(s, "0x");
        s_hex(s, bruto, (int)((bits + 3u) / 4u));
        return;
    }
    if (o->tipo == OD_TEXTO) {
        s_c(s, '\'');
        for (unsigned i = 0; i < bits / 8u; i++) {
            char c = (char)(bruto >> (8u * i));
            if (c == 0) break;
            s_c(s, (c >= 32 && c < 127) ? c : '?');
        }
        s_c(s, '\'');
        return;
    }
    if (o->tipo == OD_REAL32 && bits == 32u) {
        uint32_t u = (uint32_t)bruto;
        float f;
        memcpy(&f, &u, sizeof f);
        s_float(s, f * o->escala, 3);
        s_unidade(s, o->unidade);
        return;
    }
    int64_t v = (int64_t)bruto;
    if (com_sinal(o->tipo) && bits > 0u && bits < 64u && ((bruto >> (bits - 1u)) & 1u)) {
        v = (int64_t)(bruto | (~(uint64_t)0 << bits));   /* estende o sinal */
    }
    if (o->escala == 1.0f) s_i64(s, v);
    else                   s_float(s, (float)v * o->escala, casas_para(o->escala));
    s_unidade(s, o->unidade);
}

/* "0x5100:03 Capacitor Voltage" */
static const od_obj_t *s_objeto(saida_t *s, uint16_t indice, uint8_t sub)
{
    const od_obj_t *o = od_buscar(indice, sub);
    s_str(s, "0x");
    s_hex(s, indice, 4);
    s_c(s, ':');
    s_hex(s, sub, 2);
    s_c(s, ' ');
    s_str(s, o ? o->nome : "(fora do .dcf)");
    return o;
}

/* ====================================================================== */
/* Classificação pelo .dcf                                                 */
/* ====================================================================== */

dec_tipo_t dec_classificar(const can_quadro_t *q, int *pdo_idx)
{
    if (q->ext) return DEC_DESCONHECIDO;          /* CANopen usa só 11 bits */
    if (q->id == 0x000) return DEC_NMT;
    if (q->id == OD_DISP.cob_sync) return DEC_SYNC;
    if (q->id == OD_DISP.cob_emcy) return DEC_EMCY;
    if (q->id == OD_DISP.cob_sdo_req) return DEC_SDO_REQ;
    if (q->id == OD_DISP.cob_sdo_resp) return DEC_SDO_RESP;
    if (q->id == 0x700u + OD_DISP.node_id) return DEC_HEARTBEAT;
    for (int k = 0; k < OD_N_PDOS; k++) {
        if (OD_PDOS[k].cob_id != 0 && OD_PDOS[k].cob_id == q->id) {
            if (pdo_idx) *pdo_idx = k;
            return OD_PDOS[k].tx ? DEC_TPDO : DEC_RPDO;
        }
    }
    return DEC_DESCONHECIDO;
}

/* ====================================================================== */
/* Textos de cada tipo de mensagem                                         */
/* ====================================================================== */

static const char *texto_estado_nmt(uint8_t e)
{
    switch (e & 0x7Fu) {                  /* bit 7 = toggle (node guarding) */
    case 0x00: return "boot-up (acabou de ligar)";
    case 0x04: return "Stopped";
    case 0x05: return "Operational";
    case 0x7F: return "Pre-operational";
    default:   return "estado desconhecido";
    }
}

static const char *texto_comando_nmt(uint8_t c)
{
    switch (c) {
    case 0x01: return "Start (-> Operational)";
    case 0x02: return "Stop (-> Stopped)";
    case 0x80: return "Enter Pre-operational";
    case 0x81: return "Reset node";
    case 0x82: return "Reset communication";
    default:   return "comando desconhecido";
    }
}

/* Grupos de código de erro do CiA 301 / CiA 402 */
static const char *texto_emcy(uint16_t cod)
{
    switch (cod) {
    case 0x0000: return "falha resolvida / sem erro";
    case 0x3210: return "sobretensao no barramento DC";
    case 0x3220: return "subtensao no barramento DC";
    case 0x4310: return "sobretemperatura do inversor";
    case 0x8110: return "CAN: fila de recepcao estourou";
    case 0x8120: return "CAN: erro passivo";
    case 0x8130: return "CAN: heartbeat/guarding perdido";
    case 0x8140: return "CAN: saiu de bus-off";
    default: break;
    }
    if ((cod >> 8) == 0xFF) return "especifico do fabricante";
    switch (cod >> 12) {
    case 0x1: return "generico";
    case 0x2: return "corrente";
    case 0x3: return "tensao";
    case 0x4: return "temperatura";
    case 0x5: return "hardware";
    case 0x6: return "software";
    case 0x7: return "modulo adicional (motor/encoder)";
    case 0x8: return "comunicacao/monitoramento";
    case 0x9: return "externo";
    default:  return "outro";
    }
}

static const char *texto_abort(uint32_t c)
{
    switch (c) {
    case 0x05030000u: return "toggle bit nao alternou";
    case 0x05040000u: return "timeout do SDO";
    case 0x05040001u: return "comando SDO invalido";
    case 0x06010000u: return "acesso nao suportado";
    case 0x06010001u: return "objeto somente escrita";
    case 0x06010002u: return "objeto somente leitura";
    case 0x06020000u: return "objeto nao existe";
    case 0x06040041u: return "objeto nao mapeavel em PDO";
    case 0x06060000u: return "erro de hardware";
    case 0x06070010u: return "tipo/tamanho errado";
    case 0x06090011u: return "sub-indice nao existe";
    case 0x06090030u: return "valor fora da faixa";
    case 0x08000000u: return "erro geral";
    case 0x08000020u: return "nao pode transferir/guardar";
    case 0x08000021u: return "bloqueado por controle local";
    case 0x08000022u: return "estado do dispositivo nao permite (ex.: exige pre-operational)";
    default:          return "codigo nao listado";
    }
}

static uint32_t le32(const uint8_t *d)
{
    return (uint32_t)d[0] | ((uint32_t)d[1] << 8) | ((uint32_t)d[2] << 16) | ((uint32_t)d[3] << 24);
}

static void texto_pdo(saida_t *s, const can_quadro_t *q, const od_pdo_t *p)
{
    s_str(s, p->tx ? "TPDO" : "RPDO");
    s_u64(s, p->num);
    if (!p->ativo) s_str(s, " (desabilitado no .dcf)");
    if (q->rtr) { s_str(s, " RTR"); return; }
    if (p->n_map == 0) {
        s_str(s, " sem mapeamento no .dcf: ");
        s_bytes(s, q->dados, q->dlc);
        return;
    }
    unsigned pos = 0, campo = 0;
    for (unsigned i = 0; i < p->n_map; i++) {
        const od_map_t *m = &p->map[i];
        if (m->indice < 0x0020u) { pos += m->bits; continue; }   /* "dummy": só ocupa espaço */
        const od_obj_t *o = od_buscar(m->indice, m->sub);
        s_str(s, campo++ ? "; " : " ");
        if (o) s_str(s, o->nome);
        else { s_str(s, "0x"); s_hex(s, m->indice, 4); s_c(s, ':'); s_hex(s, m->sub, 2); }
        s_c(s, '=');
        if (m->bits > 64u || pos + m->bits > (unsigned)q->dlc * 8u) s_c(s, '?');
        else s_valor(s, o, ler_bits(q->dados, pos, m->bits), m->bits);
        pos += m->bits;
    }
    unsigned esperado = (pos + 7u) / 8u;
    if (q->dlc != esperado) {
        s_str(s, " [ATENCAO: DLC=");
        s_u64(s, q->dlc);
        s_str(s, " mas o .dcf mapeia ");
        s_u64(s, esperado);
        s_str(s, " bytes]");
    }
}

/* Valor de um SDO "expedited" (até 4 bytes dentro do próprio quadro) */
static void s_valor_sdo(saida_t *s, const can_quadro_t *q, const od_obj_t *o)
{
    uint8_t b0 = q->dados[0];
    unsigned bytes;
    if (b0 & 0x01u) bytes = 4u - ((b0 >> 2) & 3u);                 /* tamanho indicado */
    else bytes = o ? (bits_do_tipo(o->tipo) <= 32u ? bits_do_tipo(o->tipo) / 8u : 4u) : 4u;
    if (q->dlc < 4u + bytes) { s_str(s, " = ?"); return; }
    s_str(s, " = ");
    s_valor(s, o, ler_bits(q->dados + 4, 0, bytes * 8u), bytes * 8u);
}

static void texto_sdo(saida_t *s, const can_quadro_t *q, int resposta)
{
    const uint8_t *d = q->dados;
    if (q->dlc < 1 || q->rtr) { s_str(s, "SDO (quadro curto)"); return; }
    uint8_t cs = d[0] >> 5;                       /* command specifier */
    uint16_t indice = (uint16_t)(d[1] | (d[2] << 8));
    uint8_t sub = d[3];
    int tem_indice = q->dlc >= 4;

    if (cs == 4) {                                /* abort: igual nos dois sentidos */
        s_str(s, resposta ? "SDO ABORT do Sevcon " : "SDO ABORT do cliente ");
        if (tem_indice) s_objeto(s, indice, sub);
        if (q->dlc >= 8) {
            uint32_t c = le32(d + 4);
            s_str(s, " codigo=0x");
            s_hex(s, c, 8);
            s_str(s, " (");
            s_str(s, texto_abort(c));
            s_c(s, ')');
        }
        return;
    }
    if (cs == 5 || cs == 6) { s_str(s, "SDO transferencia em bloco"); return; }

    if (!resposta) {                              /* cliente (DVT) -> Sevcon */
        switch (cs) {
        case 1:                                   /* initiate download = escrita */
            s_str(s, "SDO escreve ");
            if (!tem_indice) break;
            {
                const od_obj_t *o = s_objeto(s, indice, sub);
                if (d[0] & 0x02u) s_valor_sdo(s, q, o);
                else {
                    s_str(s, " (segmentado");
                    if ((d[0] & 0x01u) && q->dlc >= 8) { s_str(s, ", "); s_u64(s, le32(d + 4)); s_str(s, " bytes"); }
                    s_c(s, ')');
                }
            }
            break;
        case 2:                                   /* initiate upload = leitura */
            s_str(s, "SDO le ");
            if (tem_indice) s_objeto(s, indice, sub);
            break;
        case 0:
            s_str(s, "SDO segmento de escrita: ");
            s_bytes(s, d + 1, q->dlc > 1 ? (unsigned)q->dlc - 1u : 0u);
            if (d[0] & 0x01u) s_str(s, " (ultimo)");
            break;
        case 3:
            s_str(s, "SDO pede proximo segmento");
            break;
        default:
            s_str(s, "SDO comando desconhecido");
            break;
        }
    } else {                                      /* Sevcon -> cliente */
        switch (cs) {
        case 2:                                   /* resposta de leitura */
            s_str(s, "SDO resposta ");
            if (!tem_indice) break;
            {
                const od_obj_t *o = s_objeto(s, indice, sub);
                if (d[0] & 0x02u) s_valor_sdo(s, q, o);
                else {
                    s_str(s, " (segmentado");
                    if ((d[0] & 0x01u) && q->dlc >= 8) { s_str(s, ", "); s_u64(s, le32(d + 4)); s_str(s, " bytes"); }
                    s_c(s, ')');
                }
            }
            break;
        case 3:
            s_str(s, "SDO escrita OK ");
            if (tem_indice) s_objeto(s, indice, sub);
            break;
        case 0:
            s_str(s, "SDO segmento de leitura: ");
            s_bytes(s, d + 1, q->dlc > 1 ? (unsigned)q->dlc - 1u : 0u);
            if (d[0] & 0x01u) s_str(s, " (ultimo)");
            break;
        case 1:
            s_str(s, "SDO segmento de escrita confirmado");
            break;
        default:
            s_str(s, "SDO resposta desconhecida");
            break;
        }
    }
}

/* Escreve o texto decodificado. Devolve 1 se o ID está no .dcf. */
static int escrever_texto(saida_t *s, const can_quadro_t *q)
{
    int k = -1;
    switch (dec_classificar(q, &k)) {
    case DEC_NMT:
        if (q->dlc < 2) { s_str(s, "NMT (quadro curto)"); break; }
        s_str(s, "NMT ");
        s_str(s, texto_comando_nmt(q->dados[0]));
        if (q->dados[1] == 0) s_str(s, " -> todos os nos");
        else { s_str(s, " -> no="); s_u64(s, q->dados[1]); }
        break;
    case DEC_SYNC:
        s_str(s, "SYNC");
        if (q->dlc >= 1) { s_str(s, " contador="); s_u64(s, q->dados[0]); }
        break;
    case DEC_EMCY: {
        s_str(s, "EMCY no=");
        s_u64(s, OD_DISP.node_id);
        if (q->dlc < 3) { s_str(s, " (quadro curto)"); break; }
        uint16_t cod = (uint16_t)(q->dados[0] | (q->dados[1] << 8));
        s_str(s, " erro=0x");
        s_hex(s, cod, 4);
        s_str(s, " (");
        s_str(s, texto_emcy(cod));
        s_str(s, ") reg=0x");
        s_hex(s, q->dados[2], 2);
        if (q->dlc > 3) { s_str(s, " fabricante="); s_bytes(s, q->dados + 3, (unsigned)q->dlc - 3u); }
        break;
    }
    case DEC_HEARTBEAT:
        s_str(s, "HEARTBEAT no=");
        s_u64(s, OD_DISP.node_id);
        s_c(s, ' ');
        if (q->dlc < 1) s_str(s, "(sem dados)");
        else s_str(s, texto_estado_nmt(q->dados[0]));
        break;
    case DEC_TPDO:
    case DEC_RPDO:
        texto_pdo(s, q, &OD_PDOS[k]);
        break;
    case DEC_SDO_REQ:
        texto_sdo(s, q, 0);
        break;
    case DEC_SDO_RESP:
        texto_sdo(s, q, 1);
        break;
    default:
        return 0;
    }
    return 1;
}

static void escrever_palpite(saida_t *s, const can_quadro_t *q)
{
    if (q->ext) { s_str(s, "ID de 29 bits: nao e CANopen (EMUS usa IDs estendidos)"); return; }
    uint32_t id = q->id, no = id & 0x7Fu;
    if (id == 0x080) { s_str(s, "SYNC (mas o .dcf diz outro COB-ID)"); return; }
    if (id == 0x100) { s_str(s, "TIME"); return; }
    if (id == 0x7E4 || id == 0x7E5) { s_str(s, "LSS"); return; }
    if (no == 0) { s_str(s, "sem palpite"); return; }
    static const char *const FUNCAO[16] = {
        0, "EMCY", 0, "TPDO1", "RPDO1", "TPDO2", "RPDO2", "TPDO3",
        "RPDO3", "TPDO4", "RPDO4", "SDO resposta", "SDO pedido", 0, "heartbeat", 0
    };
    const char *f = FUNCAO[(id >> 7) & 0xFu];
    if (!f) { s_str(s, "sem palpite"); return; }
    s_str(s, "padrao CANopen: ");
    s_str(s, f);
    s_str(s, " do no=");
    s_u64(s, no);
    if (((id >> 7) & 0xFu) == 0xE && q->dlc >= 1) { s_c(s, ' '); s_str(s, texto_estado_nmt(q->dados[0])); }
}

/* ====================================================================== */
/* API pública de texto                                                    */
/* ====================================================================== */

const char *dec_csv_cabecalho(void)
{
    return "t_us,id,dlc,dados";
}

size_t dec_csv(const can_quadro_t *q, char *buf, size_t tam)
{
    saida_t s;
    s_ini(&s, buf, tam);
    s_u64(&s, q->t_us);
    s_c(&s, ',');
    s_hex(&s, q->id, q->ext ? 8 : 3);     /* 3 dígitos = 11 bits, 8 = 29 bits */
    s_c(&s, ',');
    s_u64(&s, q->dlc);
    s_c(&s, ',');
    if (q->rtr) s_c(&s, 'R');
    else s_bytes(&s, q->dados, q->dlc);
    return s.n;
}

size_t dec_texto(const can_quadro_t *q, char *buf, size_t tam)
{
    saida_t s;
    s_ini(&s, buf, tam);
    if (!escrever_texto(&s, q)) { if (tam) buf[0] = '\0'; return 0; }
    return s.n;
}

size_t dec_palpite(const can_quadro_t *q, char *buf, size_t tam)
{
    saida_t s;
    s_ini(&s, buf, tam);
    escrever_palpite(&s, q);
    return s.n;
}

/* ====================================================================== */
/* Estatística por ID                                                      */
/* ====================================================================== */

typedef struct {
    uint32_t id;
    uint8_t  ext;
    uint8_t  esperado;      /* 1 = o .dcf diz que o Sevcon manda sozinho */
    uint8_t  rtr;
    uint8_t  dlc;
    uint8_t  dados[8];
    uint32_t n;
    uint64_t t_prim, t_ult;
} estat_t;

#define MAX_CONHECIDOS    (6 + OD_N_PDOS)
#define MAX_DESCONHECIDOS 48

static estat_t  g_conh[MAX_CONHECIDOS];
static unsigned g_n_conh;
static estat_t  g_desc[MAX_DESCONHECIDOS];
static unsigned g_n_desc;
static uint32_t g_desc_descartados;   /* quadros de IDs que não couberam na tabela */

static void adicionar_conhecido(uint32_t id, uint8_t esperado)
{
    for (unsigned i = 0; i < g_n_conh; i++) if (g_conh[i].id == id) return;
    if (g_n_conh >= MAX_CONHECIDOS) return;
    memset(&g_conh[g_n_conh], 0, sizeof g_conh[0]);
    g_conh[g_n_conh].id = id;
    g_conh[g_n_conh].esperado = esperado;
    g_n_conh++;
}

void dec_iniciar(void)
{
    g_n_conh = 0;
    adicionar_conhecido(0x000, 0);                                     /* NMT */
    adicionar_conhecido(OD_DISP.cob_sync, OD_DISP.sync_produtor);
    adicionar_conhecido(0x700u + OD_DISP.node_id, OD_DISP.heartbeat_ms > 0);
    for (int k = 0; k < OD_N_PDOS; k++) {
        const od_pdo_t *p = &OD_PDOS[k];
        if (p->cob_id != 0) adicionar_conhecido(p->cob_id, p->tx && p->ativo);
    }
    adicionar_conhecido(OD_DISP.cob_emcy, 0);
    adicionar_conhecido(OD_DISP.cob_sdo_req, 0);
    adicionar_conhecido(OD_DISP.cob_sdo_resp, 0);
    dec_zerar();
}

void dec_zerar(void)
{
    for (unsigned i = 0; i < g_n_conh; i++) {
        g_conh[i].n = 0;
        g_conh[i].t_prim = g_conh[i].t_ult = 0;
    }
    g_n_desc = 0;
    g_desc_descartados = 0;
}

static void atualizar(estat_t *e, const can_quadro_t *q)
{
    if (e->n == 0) e->t_prim = q->t_us;
    e->n++;
    e->t_ult = q->t_us;
    e->rtr = q->rtr;
    e->dlc = q->dlc;
    memcpy(e->dados, q->dados, sizeof e->dados);
}

void dec_registrar(const can_quadro_t *q)
{
    if (!q->ext) {
        for (unsigned i = 0; i < g_n_conh; i++) {
            if (g_conh[i].id == q->id) { atualizar(&g_conh[i], q); return; }
        }
    }
    for (unsigned i = 0; i < g_n_desc; i++) {
        if (g_desc[i].id == q->id && g_desc[i].ext == q->ext) { atualizar(&g_desc[i], q); return; }
    }
    if (g_n_desc >= MAX_DESCONHECIDOS) { g_desc_descartados++; return; }
    memset(&g_desc[g_n_desc], 0, sizeof g_desc[0]);
    g_desc[g_n_desc].id = q->id;
    g_desc[g_n_desc].ext = q->ext;
    atualizar(&g_desc[g_n_desc], q);
    g_n_desc++;
}

static void quadro_de(const estat_t *e, can_quadro_t *q)
{
    q->t_us = e->t_ult;
    q->id = e->id;
    q->ext = e->ext;
    q->rtr = e->rtr;
    q->dlc = e->dlc;
    memcpy(q->dados, e->dados, sizeof q->dados);
}

/* "0x181 n=123 periodo=20.0 ms" */
static void s_cabeca_id(saida_t *s, const estat_t *e)
{
    s_str(s, "0x");
    s_hex(s, e->id, e->ext ? 8 : 3);
    s_str(s, " n=");
    s_u64(s, e->n);
    s_str(s, " periodo=");
    if (e->n >= 2) {
        uint64_t us = (e->t_ult - e->t_prim) / (e->n - 1u);
        s_fix(s, (int64_t)(us / 100u), 1);          /* décimos de ms */
        s_str(s, " ms");
    } else {
        s_c(s, '-');
    }
}

size_t dec_resumo(unsigned i, char *buf, size_t tam)
{
    saida_t s;
    s_ini(&s, buf, tam);

    unsigned vistos = 0;
    for (unsigned k = 0; k < g_n_conh; k++) if (g_conh[k].n) vistos++;

    if (i == 0) {
        s_str(&s, "conhecidos (");
        s_str(&s, OD_DISP.arquivo);
        s_str(&s, ", no=");
        s_u64(&s, OD_DISP.node_id);
        s_str(&s, "): vistos ");
        s_u64(&s, vistos);
        s_str(&s, " de ");
        s_u64(&s, g_n_conh);
        return s.n;
    }
    i -= 1;

    if (i < vistos) {
        for (unsigned k = 0; k < g_n_conh; k++) {
            if (!g_conh[k].n) continue;
            if (i-- != 0) continue;
            can_quadro_t q;
            quadro_de(&g_conh[k], &q);
            s_c(&s, ' ');
            s_cabeca_id(&s, &g_conh[k]);
            s_str(&s, " | ");
            escrever_texto(&s, &q);
            return s.n;
        }
    }
    i -= vistos;

    if (i == 0) {
        unsigned faltando = 0;
        s_str(&s, "esperados e ainda nao vistos:");
        for (unsigned k = 0; k < g_n_conh; k++) {
            if (g_conh[k].esperado && !g_conh[k].n) {
                s_str(&s, " 0x");
                s_hex(&s, g_conh[k].id, 3);
                faltando++;
            }
        }
        if (!faltando) s_str(&s, " nenhum (tudo que o .dcf promete apareceu)");
        return s.n;
    }
    i -= 1;

    if (i == 0) {
        s_str(&s, "desconhecidos (fora do .dcf): ");
        s_u64(&s, g_n_desc);
        s_str(&s, " IDs");
        if (g_desc_descartados) {
            s_str(&s, " (+");
            s_u64(&s, g_desc_descartados);
            s_str(&s, " quadros de IDs que nao couberam na tabela)");
        }
        return s.n;
    }
    i -= 1;

    if (i < g_n_desc) {
        const estat_t *e = &g_desc[i];
        can_quadro_t q;
        quadro_de(e, &q);
        s_c(&s, ' ');
        s_cabeca_id(&s, e);
        s_str(&s, " dlc=");
        s_u64(&s, e->dlc);
        s_str(&s, " dados=");
        if (e->rtr) s_c(&s, 'R'); else s_bytes(&s, e->dados, e->dlc);
        s_str(&s, " | ");
        escrever_palpite(&s, &q);
        return s.n;
    }
    return 0;
}
