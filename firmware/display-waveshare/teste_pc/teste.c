// Teste no PC: confere a decodificacao e desenha as telas com o MESMO codigo da placa.
// Uso: make teste        (gera telas/*.ppm)
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "demo.h"
#include "lvgl.h"
#include "ui.h"

static int falhas, feitos;
#define CONFERE(c) do { feitos++; if (!(c)) { falhas++; printf("FALHOU linha %d: %s\n", __LINE__, #c); } } while (0)
#define PERTO(a, b, tol) CONFERE(fabsf((a) - (b)) <= (tol))

static uint16_t quadro[800 * 480];
static uint8_t memoria[800 * 480 * 2];
static uint32_t relogio;
static uint32_t tique(void) { return relogio; }

static void descarrega(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
    int w = lv_area_get_width(a);
    for (int y = a->y1; y <= a->y2; y++, px += 2 * w) memcpy(&quadro[y * 800 + a->x1], px, 2 * w);
    lv_display_flush_ready(d);
}

static void salva(const char *nome) {
    char cam[96];
    snprintf(cam, sizeof cam, "telas/%s.ppm", nome);
    FILE *f = fopen(cam, "wb");
    if (!f) { perror(cam); exit(1); }
    fprintf(f, "P6 800 480 255\n");
    for (int i = 0; i < 800 * 480; i++) {
        unsigned c = quadro[i], r = c >> 11, g = c >> 5 & 63, b = c & 31;
        uint8_t o[3] = { (uint8_t)(r * 255 / 31), (uint8_t)(g * 255 / 63), (uint8_t)(b * 255 / 31) };
        fwrite(o, 1, 3, f);
    }
    fclose(f);
}

static void tela(const painel_t *p, const char *nome) {
    ui_atualizar(p);
    relogio += 100;
    lv_timer_handler();
    lv_refr_now(NULL);
    salva(nome);
}

static void testa_dados(void) {
    dados_t d;
    painel_t p;
    painel_cfg_t cfg = DEMO_CFG, sem = { 0, 0 };

    dados_iniciar(&d);                              // nada recebido
    painel_montar(&d, &cfg, 1000, &p);
    CONFERE(isnan(p.vel_kmh) && isnan(p.soc) && isnan(p.kw) && isnan(p.tcel));
    CONFERE(p.rtd == RTD_SEM_DADO && p.bms == LAMP_SEM_DADO && p.can == LAMP_FALHA);
    CONFERE(p.alerta == ALERTA_AVISO);

    demo_alimentar(&d, DEMO_RODANDO, 1000);
    painel_montar(&d, &cfg, 1010, &p);
    PERTO(p.rpm, 4180, 0.1f); PERTO(p.kw, 24.51f, 0.02f); PERTO(p.vel_kmh, 80.2f, 0.2f);
    PERTO(p.v, 103.6f, 0.07f); PERTO(p.tmot, 78, 0); PERTO(p.tinv, 52, 0);
    PERTO(p.soc, 78, 0); PERTO(p.tcel, 41, 0); PERTO(p.acel, 62, 0);
    CONFERE(p.rtd == RTD_ATIVO && p.alerta == ALERTA_NENHUM && p.bms == LAMP_OK && p.can == LAMP_OK);
    painel_montar(&d, &sem, 1010, &p);              // sem raio do pneu: nao inventa velocidade
    CONFERE(isnan(p.vel_kmh) && !isnan(p.rpm));

    painel_montar(&d, &cfg, 1400, &p);              // 400 ms: Sevcon rapido venceu, BMS ainda vale
    CONFERE(isnan(p.rpm) && isnan(p.v) && !isnan(p.soc) && p.rtd == RTD_SEM_DADO);
    painel_montar(&d, &cfg, 7000, &p);
    CONFERE(isnan(p.soc) && p.can == LAMP_FALHA && p.bms == LAMP_SEM_DADO);

    // exemplos que o proprio protocolo da EMUS cita: 101 -> 3,01 V; 115 -> 15 C; 56 -> 56 %
    float x;
    dados_receber(&d, 0x19B50001, true, (uint8_t[8]){ 101 }, 8, 0); dados_ler(&d, S_VMIN, 0, &x); PERTO(x, 3.01f, 0.001f);
    dados_receber(&d, 0x19B50008, true, (uint8_t[8]){ 0, 115 }, 8, 0); dados_ler(&d, S_TCEL, 0, &x); PERTO(x, 15, 0);
    dados_receber(&d, 0x19B50500, true, (uint8_t[8]){ [6] = 56 }, 8, 0); dados_ler(&d, S_SOC, 0, &x); PERTO(x, 56, 0);

    // negativos: temperatura, re e torque de frenagem
    dados_receber(&d, 0x481, false, (uint8_t[8]){ 0, 0, 0xF6 }, 8, 0); dados_ler(&d, S_TINV, 0, &x); PERTO(x, -10, 0);
    dados_receber(&d, 0x444, false, (uint8_t[8]){ 0x18, 0xFC, 0xFF, 0xFF }, 8, 0); dados_ler(&d, S_RPM, 0, &x); PERTO(x, -1000, 0);
    dados_receber(&d, 0x381, false, (uint8_t[8]){ 30, 0, 0x60, 0xFF }, 8, 0); dados_ler(&d, S_TORQUE, 0, &x); PERTO(x, -10, 0);

    // quadro curto, ID de 11 bits igual ao de 29 e ID desconhecido sao ignorados
    CONFERE(!dados_receber(&d, 0x381, false, (uint8_t[8]){ 0 }, 2, 0));
    CONFERE(!dados_receber(&d, 0x381, true, (uint8_t[8]){ 0 }, 8, 0));
    CONFERE(!dados_receber(&d, 0x123, false, (uint8_t[8]){ 0 }, 8, 0));

    // alertas
    dados_iniciar(&d); demo_alimentar(&d, DEMO_AVISO, 0); painel_montar(&d, &cfg, 0, &p);
    CONFERE(p.alerta == ALERTA_AVISO && p.destaca_tcel && strstr(p.detalhe, "57"));
    dados_receber(&d, 0x19B50007, true, (uint8_t[8]){ 0, 0x08 }, 8, 0); painel_montar(&d, &cfg, 0, &p);
    CONFERE(p.alerta == ALERTA_FALHA && p.bms == LAMP_FALHA && strstr(p.detalhe, "quente"));
    dados_iniciar(&d); demo_alimentar(&d, DEMO_RODANDO, 0);
    dados_receber(&d, 0x19B50007, true, (uint8_t[8]){ 0, 0x04 }, 8, 0); painel_montar(&d, &cfg, 0, &p);
    CONFERE(p.alerta == ALERTA_NENHUM && p.bms == LAMP_OK);          // carregador ligado nao e falha
    dados_receber(&d, 0x081, false, (uint8_t[8]){ 0x30, 0x10 }, 8, 0); painel_montar(&d, &cfg, 0, &p);
    CONFERE(p.alerta == ALERTA_FALHA && strstr(p.detalhe, "0x1030"));
    dados_receber(&d, 0x081, false, (uint8_t[8]){ 0 }, 8, 0); painel_montar(&d, &cfg, 0, &p);
    CONFERE(p.alerta == ALERTA_NENHUM);
    dados_receber(&d, 0x500, false, (uint8_t[8]){ EST_TS, 0, 0, 0, FAL_IMD }, 8, 0); painel_montar(&d, &cfg, 0, &p);
    CONFERE(p.imd == LAMP_FALHA && strstr(p.titulo, "IMD"));
}

int main(void) {
    testa_dados();

    lv_init();
    lv_tick_set_cb(tique);
    lv_display_t *disp = lv_display_create(800, 480);
    lv_display_set_flush_cb(disp, descarrega);
    lv_display_set_buffers(disp, memoria, NULL, sizeof memoria, LV_DISPLAY_RENDER_MODE_PARTIAL);

    static const char *const NOMES[DEMO_TOTAL] = { "pronto", "rodando", "aviso", "falha" };
    painel_cfg_t cfg = DEMO_CFG, sem = { 0, 0 };
    for (int tema = 0; tema < 2; tema++) {
        ui_iniciar(tema, false);
        for (int i = 0; i < DEMO_TOTAL; i++) {
            char nome[32];
            dados_t d;
            painel_t p;
            dados_iniciar(&d);
            demo_alimentar(&d, i, 0);
            painel_montar(&d, &cfg, 0, &p);
            snprintf(nome, sizeof nome, "%s-%s", tema == TEMA_SOL ? "sol" : "noite", NOMES[i]);
            tela(&p, nome);
        }
    }
    dados_t d;                                      // como liga no carro, antes de chegar qualquer quadro
    painel_t p;
    ui_iniciar(TEMA_SOL, false);
    dados_iniciar(&d);
    painel_montar(&d, &sem, 0, &p);
    tela(&p, "sol-sem-can");
    ui_iniciar(TEMA_SOL, true);                     // valores mais largos possiveis
    demo_alimentar(&d, DEMO_RODANDO, 0);
    painel_montar(&d, &cfg, 0, &p);
    p.vel_kmh = 188; p.kw = -48.8f; p.rpm = 7500; p.soc = 100; p.v = 117.6f; p.tcel = -10; p.tmot = 128; p.tinv = 108; p.freio = 60; p.acel = 100;
    p.destaca_tmot = true;
    tela(&p, "sol-extremo");

    lv_mem_monitor_t m;
    lv_mem_monitor(&m);
    printf("memoria do LVGL: pico de %u bytes de %u\n", (unsigned)m.max_used, (unsigned)m.total_size);
    printf("%d verificacoes, %d falhas\n", feitos, falhas);
    return falhas != 0;
}
