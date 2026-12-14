#include "demo.h"

typedef struct {
    int rpm, nm, v, tmot, tinv;     // v em decimos de volt
    int soc, tcel, vmin;            // vmin em centesimos de volt
    unsigned prot;
    int estado, acel, freio;
} exemplo_t;

static const exemplo_t EX[DEMO_TOTAL] = {
    [DEMO_PRONTO]  = { 0, 0, 1131, 31, 29, 92, 27, 402, 0, EST_TS, 0, 0 },
    [DEMO_RODANDO] = { 4180, 56, 1036, 78, 52, 78, 41, 366, 0, EST_TS | EST_RTD, 62, 0 },
    [DEMO_AVISO]   = { 3550, 47, 988, 96, 61, 41, 57, 349, 0, EST_TS | EST_RTD, 48, 0 },
    [DEMO_FALHA]   = { 1240, 0, 846, 88, 58, 6, 49, 298, 1u << 0, 0, 0, 35 },
};

void demo_alimentar(dados_t *d, demo_t qual, uint32_t t) {
    const exemplo_t *e = &EX[qual];
    uint8_t b[8] = { 0 };
#define LIMPA() for (int i = 0; i < 8; i++) b[i] = 0
#define LE16(i, x) (b[i] = (uint8_t)(x), b[(i) + 1] = (uint8_t)((x) >> 8))
    LE16(0, e->rpm);
    dados_receber(d, 0x444, false, b, 8, t);
    LIMPA(); LE16(0, e->tmot); LE16(2, e->nm * 16);
    dados_receber(d, 0x381, false, b, 8, t);
    LIMPA(); LE16(0, e->v * 16 / 10); b[2] = (uint8_t)e->tinv;
    dados_receber(d, 0x481, false, b, 7, t);
    LIMPA(); b[0] = 0x05;
    dados_receber(d, 0x701, false, b, 1, t);
    LIMPA(); b[0] = (uint8_t)(e->vmin - 200);
    dados_receber(d, 0x19B50001, true, b, 8, t);
    LIMPA(); LE16(0, e->prot);
    dados_receber(d, 0x19B50007, true, b, 8, t);
    LIMPA(); b[1] = (uint8_t)(e->tcel + 100);
    dados_receber(d, 0x19B50008, true, b, 8, t);
    LIMPA(); b[6] = (uint8_t)e->soc;
    dados_receber(d, 0x19B50500, true, b, 8, t);
    LIMPA(); b[0] = (uint8_t)e->estado; b[1] = b[2] = (uint8_t)e->acel; b[3] = (uint8_t)e->freio;
    dados_receber(d, 0x500, false, b, 8, t);
}
