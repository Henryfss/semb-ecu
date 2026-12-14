/*
 * can_esp32.h - camada de hardware: controlador TWAI (CAN) do ESP32.
 *
 * É a ÚNICA parte que muda ao portar para o STM32G431: lá, estas mesmas
 * funções serão escritas com os registradores do FDCAN1
 * (ver firmware/sniffer/src/main.c). O decode.c fica igual.
 */
#ifndef CAN_ESP32_H
#define CAN_ESP32_H

#include <stdbool.h>
#include <stdint.h>

#include "decode.h"   /* can_quadro_t */

typedef struct {
    uint32_t    kbps;
    bool        somente_escuta;
    const char *estado;           /* "RODANDO", "ERRO-PASSIVO", "BUS-OFF"... */
    const char *erro_driver;      /* último erro de instalação ("" se ok) */
    uint32_t    recebidos;        /* quadros válidos recebidos */
    uint32_t    perdidos_fila;    /* nossa fila cheia (serial não deu conta) */
    uint32_t    perdidos_driver;  /* fila do driver cheia (rx_missed_count) */
    uint32_t    perdidos_fifo;    /* FIFO do hardware estourou (rx_overrun_count) */
    uint32_t    erros_barramento; /* bit/stuff/form/CRC/ACK (bus_error_count) */
    uint32_t    tec, rec;         /* contadores de erro de transmissão/recepção */
} can_estado_t;

/* Cria a fila e a tarefa de recepção e liga o TWAI. */
bool can_iniciar(int pino_tx, int pino_rx, uint32_t kbps, bool somente_escuta);

/* Pede para religar com outro bitrate/modo (feito pela tarefa de recepção). */
void can_reconfigurar(uint32_t kbps, bool somente_escuta);

/* Tira um quadro da fila; espera até 'espera_ms'. Devolve false se não havia. */
bool can_ler(can_quadro_t *q, uint32_t espera_ms);

void can_estado(can_estado_t *e);
void can_zerar_contadores(void);

#endif
