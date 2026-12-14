#include "ui.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "lvgl.h"

LV_FONT_DECLARE(fonte_24)    // rotulos
LV_FONT_DECLARE(fonte_38)    // valores e mensagens
LV_FONT_DECLARE(fonte_76)    // carga e rotacao (so numeros)
LV_FONT_DECLARE(fonte_150)   // velocidade (so numeros)

#define KW_MAX 48            // potencia maxima do motor (datasheet CIRCE MS2223)
#define KW_NOM 22            // potencia nominal
#define RPM_MAX 7500

#define CX 400
#define CY 222
#define RAIO 152             // raio externo do anel
#define ESQ 20               // coluna da bateria
#define DIR 574              // coluna do motor
#define LARG 206

// Sol: fundo branco e tinta preta. O reflexo do sol clareia a tela inteira; so diferencas
// extremas de luminancia sobrevivem, entao nenhum texto usa cinza ou cor media.
typedef struct { uint32_t fundo, tinta, cheio, vazio, ok, na_ok, aviso, falha; } paleta_t;
static const paleta_t PALETAS[] = {
    [TEMA_SOL]   = { 0xFFFFFF, 0x000000, 0x0026B3, 0xFFFFFF, 0x005C2B, 0xFFFFFF, 0xFFC400, 0xB80000 },
    [TEMA_NOITE] = { 0x000000, 0xFFFFFF, 0x6FD6FF, 0x000000, 0x4FE3A1, 0x000000, 0xFFB52E, 0xC81E14 },
};
static const paleta_t *C;
#define COR(x) lv_color_hex(C->x)
#define PRETO lv_color_black()
#define BRANCO lv_color_white()

static lv_obj_t *chip, *lamp[4];
static lv_obj_t *soc, *soc_un, *soc_barra, *lin_v, *lin_tc, *rpm, *rpm_barra, *lin_tm, *lin_ti;
static lv_obj_t *cx_tc, *cx_tm, *rot_tc, *rot_tm;
static lv_obj_t *g_rodando, *anel, *vel, *kw;
static lv_obj_t *g_pronto, *terco[3], *passo1, *passo2, *passo3;
static lv_obj_t *g_pedais, *freio, *freio_barra, *acel, *acel_barra;
static lv_obj_t *g_cond, *cond[3];
static lv_obj_t *faixa, *faixa_tit, *faixa_det;

// ---------- pecas ----------

static lv_obj_t *caixa(lv_obj_t *pai, int x, int y, int w, int h) {
    lv_obj_t *o = lv_obj_create(pai);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
    return o;
}

// base = linha de base do texto; x e a ancora conforme o alinhamento
static lv_obj_t *texto(lv_obj_t *pai, const lv_font_t *f, int x, int base, int w, lv_text_align_t al, const char *s) {
    lv_obj_t *o = lv_label_create(pai);
    lv_label_set_long_mode(o, LV_LABEL_LONG_CLIP);
    lv_obj_set_style_text_font(o, f, 0);
    lv_obj_set_style_text_color(o, COR(tinta), 0);
    lv_obj_set_style_text_align(o, al, 0);
    lv_obj_set_size(o, w, f->line_height);
    int px = al == LV_TEXT_ALIGN_RIGHT ? x - w : al == LV_TEXT_ALIGN_CENTER ? x - w / 2 : x;
    lv_obj_set_pos(o, px, base - (f->line_height - f->base_line));
    lv_label_set_text(o, s);
    return o;
}
#define ESQUERDA LV_TEXT_ALIGN_LEFT
#define DIREITA LV_TEXT_ALIGN_RIGHT
#define CENTRO LV_TEXT_ALIGN_CENTER

static lv_obj_t *barra(lv_obj_t *pai, int x, int y, int w, int h, int max, lv_color_t cor) {
    lv_obj_t *o = lv_bar_create(pai);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, x, y);
    lv_obj_set_size(o, w, h);
    lv_bar_set_range(o, 0, max);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, 0);
    lv_obj_set_style_bg_color(o, COR(vazio), 0);
    lv_obj_set_style_border_width(o, 3, 0);
    lv_obj_set_style_border_color(o, COR(tinta), 0);
    lv_obj_set_style_pad_all(o, 3, 0);
    lv_obj_set_style_bg_opa(o, LV_OPA_COVER, LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(o, cor, LV_PART_INDICATOR);
    return o;
}

static lv_obj_t *arco(lv_obj_t *pai, int raio, int larg, int g0, int g1, lv_color_t cor) {
    lv_obj_t *o = lv_arc_create(pai);
    lv_obj_remove_style_all(o);
    lv_obj_set_pos(o, CX - raio, CY - raio);
    lv_obj_set_size(o, 2 * raio, 2 * raio);
    lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
    lv_arc_set_bg_angles(o, g0, g1);
    lv_obj_set_style_arc_width(o, larg, 0);
    lv_obj_set_style_arc_color(o, cor, 0);
    lv_obj_set_style_arc_rounded(o, false, 0);
    return o;
}

// Orelhas do morcego (Tadarida): dois triangulos cheios em cima do anel
static void desenha_orelhas(lv_event_t *ev) {
    static const int16_t T[2][6] = { { 350, 84, 366, 40, 390, 74 }, { 410, 74, 434, 40, 450, 84 } };
    lv_layer_t *camada = lv_event_get_layer(ev);
    lv_draw_triangle_dsc_t d;
    lv_draw_triangle_dsc_init(&d);
    d.bg_color = COR(tinta);
    d.bg_opa = LV_OPA_COVER;
    for (int i = 0; i < 2; i++) {
        for (int k = 0; k < 3; k++) {
            d.p[k].x = T[i][2 * k];
            d.p[k].y = T[i][2 * k + 1];
        }
        lv_draw_triangle(camada, &d);
    }
}

static lv_obj_t *linha(lv_obj_t *pai, int x, int base, const char *rot, lv_obj_t **fundo, lv_obj_t **rotulo) {
    lv_obj_t *f = caixa(pai, x - 8, base - 38, LARG + 16, 50);
    lv_obj_set_style_bg_color(f, COR(aviso), 0);
    lv_obj_t *r = texto(pai, &fonte_24, x, base, 110, ESQUERDA, rot);
    if (fundo) { *fundo = f; *rotulo = r; }
    return texto(pai, &fonte_38, x + LARG, base, 150, DIREITA, "--");
}

// ---------- montagem ----------

void ui_iniciar(tema_t tema, bool demo) {
    C = &PALETAS[tema];
    lv_obj_t *t = lv_screen_active();
    lv_obj_clean(t);
    lv_obj_set_style_bg_color(t, COR(fundo), 0);
    lv_obj_set_style_bg_opa(t, LV_OPA_COVER, 0);
    lv_obj_remove_flag(t, LV_OBJ_FLAG_SCROLLABLE);

    // topo
    chip = texto(t, &fonte_24, ESQ, 39, 160, CENTRO, "RTD --");
    lv_obj_set_pos(chip, ESQ, 12);
    lv_obj_set_size(chip, 160, 38);
    lv_obj_set_style_pad_top(chip, (38 - fonte_24.line_height) / 2, 0);
    lv_obj_set_style_bg_opa(chip, LV_OPA_COVER, 0);
    if (demo) texto(t, &fonte_24, 192, 39, 90, ESQUERDA, "DEMO");
    static const char *const NOMES[4] = { "BMS", "IMD", "APPS", "CAN" };
    static const int XL[4] = { 500, 570, 636, 716 }, WL[4] = { 64, 60, 74, 64 };
    for (int i = 0; i < 4; i++) {
        lamp[i] = texto(t, &fonte_24, 0, 0, WL[i], CENTRO, NOMES[i]);
        lv_obj_set_pos(lamp[i], XL[i], 12);
        lv_obj_set_size(lamp[i], WL[i], 38);
        lv_obj_set_style_border_color(lamp[i], COR(tinta), 0);
    }

    // bateria
    texto(t, &fonte_24, ESQ, 84, 120, ESQUERDA, "Bateria");
    soc = texto(t, &fonte_76, ESQ - 2, 162, 130, ESQUERDA, "--");
    soc_un = texto(t, &fonte_38, ESQ + 120, 162, 40, ESQUERDA, "%");
    soc_barra = barra(t, ESQ, 176, LARG, 26, 100, COR(cheio));
    lin_v = linha(t, ESQ, 254, "Tensão", NULL, NULL);
    lin_tc = linha(t, ESQ, 312, "Célula", &cx_tc, &rot_tc);

    // motor
    texto(t, &fonte_24, DIR, 84, 120, ESQUERDA, "Motor");
    texto(t, &fonte_24, DIR + LARG, 84, 60, DIREITA, "rpm");
    rpm = texto(t, &fonte_76, DIR + LARG + 2, 162, LARG + 4, DIREITA, "--");
    rpm_barra = barra(t, DIR, 176, LARG, 26, RPM_MAX, COR(cheio));
    lin_tm = linha(t, DIR, 254, "Motor", &cx_tm, &rot_tm);
    lin_ti = linha(t, DIR, 312, "Inversor", NULL, NULL);

    // centro, carro em movimento
    g_rodando = caixa(t, 0, 0, 800, 480);
    lv_obj_add_event_cb(g_rodando, desenha_orelhas, LV_EVENT_DRAW_MAIN, NULL);
    arco(g_rodando, RAIO, 5, 135, 45, COR(tinta));
    anel = arco(g_rodando, RAIO - 8, 26, 135, 45, COR(vazio));
    lv_arc_set_range(anel, 0, KW_MAX * 10);
    lv_obj_set_style_arc_width(anel, 26, LV_PART_INDICATOR);
    lv_obj_set_style_arc_color(anel, COR(cheio), LV_PART_INDICATOR);
    lv_obj_set_style_arc_rounded(anel, false, LV_PART_INDICATOR);
    int g = 135 + 270 * KW_NOM / KW_MAX;            // marca da potencia nominal
    arco(g_rodando, RAIO, 44, g - 1, g + 1, COR(tinta));
    vel = texto(g_rodando, &fonte_150, CX, 258, 236, CENTRO, "--");
    texto(g_rodando, &fonte_24, CX, 292, 100, CENTRO, "km/h");
    kw = texto(g_rodando, &fonte_38, CX, 352, 190, CENTRO, "-- kW");

    // centro, esperando o RTD: um terco do anel para cada condicao (EV.10.6.2)
    g_pronto = caixa(t, 0, 0, 800, 480);
    lv_obj_add_event_cb(g_pronto, desenha_orelhas, LV_EVENT_DRAW_MAIN, NULL);
    arco(g_pronto, RAIO, 5, 0, 360, COR(tinta));
    for (int i = 0; i < 3; i++) terco[i] = arco(g_pronto, RAIO - 8, 26, (153 + i * 120) % 360, (267 + i * 120) % 360, COR(ok));
    passo1 = texto(g_pronto, &fonte_38, CX, 208, 230, CENTRO, "");
    passo2 = texto(g_pronto, &fonte_38, CX, 252, 230, CENTRO, "");
    passo3 = texto(g_pronto, &fonte_24, CX, 290, 200, CENTRO, "");

    // rodape: pedais
    g_pedais = caixa(t, 0, 366, 800, 114);
    texto(g_pedais, &fonte_24, ESQ, 46, 100, ESQUERDA, "Freio");
    freio = texto(g_pedais, &fonte_38, 388, 48, 120, DIREITA, "--");
    freio_barra = barra(g_pedais, ESQ, 60, 368, 38, 100, COR(falha));
    lv_obj_set_style_base_dir(freio_barra, LV_BASE_DIR_RTL, 0);   // cresce do centro para fora
    acel = texto(g_pedais, &fonte_38, 412, 48, 120, ESQUERDA, "--");
    texto(g_pedais, &fonte_24, 780, 46, 130, DIREITA, "Acelerador");
    acel_barra = barra(g_pedais, 412, 60, 368, 38, 100, COR(ok));

    // rodape: condicoes do RTD
    g_cond = caixa(t, 0, 384, 800, 96);
    static const char *const COND[3] = { "Tração ativa", "Freio", "Botão START" };
    for (int i = 0; i < 3; i++) {
        cond[i] = texto(g_cond, &fonte_38, 0, 0, 244, CENTRO, COND[i]);
        lv_obj_set_pos(cond[i], ESQ + i * 258, 14);
        lv_obj_set_size(cond[i], 244, 66);
        lv_obj_set_style_pad_top(cond[i], (66 - fonte_38.line_height) / 2 - 4, 0);
        lv_obj_set_style_border_width(cond[i], 4, 0);
        lv_obj_set_style_bg_opa(cond[i], LV_OPA_COVER, 0);
    }

    // rodape: alerta, por cima de tudo
    faixa = caixa(t, 0, 372, 800, 108);
    lv_obj_set_style_bg_opa(faixa, LV_OPA_COVER, 0);
    faixa_tit = texto(faixa, &fonte_38, ESQ, 50, 760, ESQUERDA, "");
    faixa_det = texto(faixa, &fonte_24, ESQ, 88, 760, ESQUERDA, "");
}

// ---------- atualizacao ----------

// So mexe no rotulo se o texto mudou: evita redesenhar a toa.
static void poe(lv_obj_t *o, const char *s) {
    if (strcmp(lv_label_get_text(o), s) != 0) lv_label_set_text(o, s);
}

static void numero(lv_obj_t *o, float v, int casas, const char *un) {
    char b[24];
    if (isnan(v)) snprintf(b, sizeof b, "--%s", un);
    else if (!casas) snprintf(b, sizeof b, "%ld%s", lroundf(v), un);
    else {
        long d = lroundf(v * 10.0f), a = d < 0 ? -d : d;
        snprintf(b, sizeof b, "%s%ld,%ld%s", d < 0 ? "-" : "", a / 10, a % 10, un);
    }
    poe(o, b);
}

static int limita(float v, int max) { return isnan(v) || v < 0 ? 0 : v > max ? max : (int)lroundf(v); }
static void mostra(lv_obj_t *o, bool sim) {
    if (sim == lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) {
        if (sim) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
        else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
    }
}
static void barra_em(lv_obj_t *o, int v) { if (lv_bar_get_value(o) != v) lv_bar_set_value(o, v, LV_ANIM_OFF); }

static void destaca(lv_obj_t *cx, lv_obj_t *rot, lv_obj_t *val, bool sim) {
    lv_obj_set_style_bg_opa(cx, sim ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(rot, sim ? PRETO : COR(tinta), 0);
    lv_obj_set_style_text_color(val, sim ? PRETO : COR(tinta), 0);
}

// Cada estado muda a FORMA, nao so a cor: contorno = ok, cheio = falha, riscado = sem dado.
static void lampada(lv_obj_t *o, lampada_t s) {
    int borda = s == LAMP_OK ? 3 : 0;
    lv_obj_set_style_border_width(o, borda, 0);
    lv_obj_set_style_pad_top(o, (38 - fonte_24.line_height) / 2 - borda, 0);
    lv_obj_set_style_bg_color(o, COR(falha), 0);
    lv_obj_set_style_bg_opa(o, s == LAMP_FALHA ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
    lv_obj_set_style_text_color(o, s == LAMP_FALHA ? BRANCO : COR(tinta), 0);
    lv_obj_set_style_text_decor(o, s == LAMP_SEM_DADO ? LV_TEXT_DECOR_STRIKETHROUGH : LV_TEXT_DECOR_NONE, 0);
}

static void condicao(int i, bool ok) {
    lv_obj_set_style_bg_color(cond[i], ok ? COR(ok) : COR(fundo), 0);
    lv_obj_set_style_border_color(cond[i], ok ? COR(ok) : COR(tinta), 0);
    lv_obj_set_style_text_color(cond[i], ok ? COR(na_ok) : COR(tinta), 0);
    lv_obj_set_style_arc_opa(terco[i], ok ? LV_OPA_COVER : LV_OPA_TRANSP, 0);
}

void ui_atualizar(const painel_t *p) {
    static const char *const RTD[] = { "RTD --", "RTD desligado", "RTD ativo" };
    poe(chip, RTD[p->rtd]);
    bool on = p->rtd == RTD_ATIVO;
    lv_obj_set_style_bg_color(chip, on ? COR(ok) : COR(tinta), 0);
    lv_obj_set_style_text_color(chip, on ? COR(na_ok) : COR(fundo), 0);
    lampada(lamp[0], p->bms);
    lampada(lamp[1], p->imd);
    lampada(lamp[2], p->apps);
    lampada(lamp[3], p->can);

    numero(soc, p->soc, 0, "");
    lv_point_t t;
    lv_text_get_size(&t, lv_label_get_text(soc), &fonte_76, 0, 0, LV_COORD_MAX, 0);
    lv_obj_set_x(soc_un, ESQ + t.x + 4);
    barra_em(soc_barra, limita(p->soc, 100));
    numero(lin_v, p->v, 0, " V");
    numero(lin_tc, p->tcel, 0, " °C");
    destaca(cx_tc, rot_tc, lin_tc, p->destaca_tcel);

    numero(rpm, p->rpm, 0, "");
    barra_em(rpm_barra, limita(p->rpm, RPM_MAX));
    numero(lin_tm, p->tmot, 0, " °C");
    numero(lin_ti, p->tinv, 0, " °C");
    destaca(cx_tm, rot_tm, lin_tm, p->destaca_tmot);

    bool pronto = p->rtd == RTD_DESLIGADO && p->alerta != ALERTA_FALHA;
    mostra(g_rodando, !pronto);
    mostra(g_pronto, pronto);
    numero(vel, p->vel_kmh, 0, "");
    numero(kw, p->kw, 1, " kW");
    int w = limita(p->kw * 10.0f, KW_MAX * 10);
    if (lv_arc_get_value(anel) != w) lv_arc_set_value(anel, w);

    condicao(0, p->ts_ativa);
    condicao(1, p->freio_ok);
    condicao(2, p->start_ok);
    if (!p->ts_ativa)      { poe(passo1, "Ligue a"); poe(passo2, "tração");  poe(passo3, "sistema desligado"); }
    else if (!p->freio_ok) { poe(passo1, "Pise no"); poe(passo2, "freio");   poe(passo3, "e aperte START"); }
    else                   { poe(passo1, "Aperte");  poe(passo2, "START");   poe(passo3, "freio acionado"); }

    numero(freio, p->freio, 0, " %");
    numero(acel, p->acel, 0, " %");
    barra_em(freio_barra, limita(p->freio, 100));
    barra_em(acel_barra, limita(p->acel, 100));

    bool al = p->alerta != ALERTA_NENHUM, fal = p->alerta == ALERTA_FALHA;
    mostra(g_pedais, !al && !pronto);
    mostra(g_cond, !al && pronto);
    mostra(faixa, al);
    if (al) {
        lv_obj_set_style_bg_color(faixa, fal ? COR(falha) : COR(aviso), 0);
        lv_obj_set_style_text_color(faixa_tit, fal ? BRANCO : PRETO, 0);
        lv_obj_set_style_text_color(faixa_det, fal ? BRANCO : PRETO, 0);
        poe(faixa_tit, p->titulo);
        poe(faixa_det, p->detalhe);
    }
}
