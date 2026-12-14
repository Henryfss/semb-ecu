// Dados do painel: quadros CAN -> sinais com validade -> o que a tela mostra.
// C puro, sem hardware e sem LVGL: compila no ESP32 e no PC.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    S_RPM, S_TORQUE, S_VBUS, S_TMOT, S_TINV,   // Sevcon (.dcf)
    S_HB, S_EMCY,                              // Sevcon: heartbeat e emergencia
    S_VMIN, S_TCEL, S_SOC, S_PROT, S_REDUZ,    // EMUS G1 (CAN Protocol 3.2.3)
    S_ESTADO, S_APPS, S_FREIO, S_FALHAS,       // ECU 0x500 (layout PROPOSTO)
    S_TOTAL
} sinal_id_t;

typedef struct {
    float v;
    uint32_t t_ms;
    bool visto;
} sinal_t;

typedef struct {
    sinal_t s[S_TOTAL];
} dados_t;

// ECU 0x500, byte 0 (estado) e byte 4 (falhas)
enum { EST_TS = 1, EST_FREIO = 2, EST_START = 4, EST_RTD = 8 };
enum { FAL_BMS = 1, FAL_IMD = 2, FAL_APPS = 4 };

typedef struct {
    float relacao;      // rotacoes do motor por volta da roda; 0 = desconhecida
    float raio_pneu_m;  // raio de rolamento; 0 = desconhecido
} painel_cfg_t;

typedef enum { LAMP_SEM_DADO, LAMP_OK, LAMP_FALHA } lampada_t;
typedef enum { ALERTA_NENHUM, ALERTA_AVISO, ALERTA_FALHA } nivel_t;
typedef enum { RTD_SEM_DADO, RTD_DESLIGADO, RTD_ATIVO } rtd_t;

// Pronto para desenhar. Numero ausente ou velho = NAN, que a tela mostra como "--".
typedef struct {
    float vel_kmh, kw, rpm, soc, v, tcel, tmot, tinv, freio, acel;
    rtd_t rtd;
    bool ts_ativa, freio_ok, start_ok;
    lampada_t bms, imd, apps, can;
    bool destaca_tcel, destaca_tmot;
    nivel_t alerta;
    char titulo[40];
    char detalhe[72];
} painel_t;

void dados_iniciar(dados_t *d);
// Devolve true se o quadro era de interesse.
bool dados_receber(dados_t *d, uint32_t id, bool ext, const uint8_t *b, uint8_t dlc, uint32_t agora_ms);
bool dados_ler(const dados_t *d, sinal_id_t s, uint32_t agora_ms, float *v);
void painel_montar(const dados_t *d, const painel_cfg_t *cfg, uint32_t agora_ms, painel_t *p);

#ifdef __cplusplus
}
#endif
