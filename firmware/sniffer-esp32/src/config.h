/*
 * config.h - tudo que se ajusta na bancada fica aqui.
 */
#ifndef CONFIG_H
#define CONFIG_H

#include "od_sevcon.h"   /* OD_KBPS e OD_NODE_ID, gerados do .dcf */

/* ---- Pinos do transceiver CAN --------------------------------------------
 * Qualquer GPIO serve (o TWAI passa pela matriz de GPIO do ESP32), exceto:
 *  - TX precisa ser um pino de SAÍDA: não use 34, 35, 36, 39 (só entrada);
 *  - evite 6..11 (flash) e 1/3 (serial USB).
 * Padrão = os mesmos dos sniffers antigos da equipe (docs/ref/rede_canv3_rpm.ino),
 * para reaproveitar a fiação que já existir. */
#define PINO_CAN_TX   25    /* ESP32 -> pino TXD/CTX/D do transceiver */
#define PINO_CAN_RX   35    /* transceiver RXD/CRX/R -> ESP32 (35 é só entrada: ok para RX) */

/* LED que pisca quando chegam quadros. Nos DevKit "V1" o LED azul é o GPIO 2.
 * Use -1 se a sua placa não tiver LED. */
#define PINO_LED      2

/* ---- Barramento ----------------------------------------------------------
 * Bitrate lido do .dcf ([DeviceComissioning] Baudrate=500 e 5900h:2 = 1).
 * Para forçar outro valor, troque por 1000, 250 ou 125 (ou use as teclas). */
#define CAN_KBPS      OD_KBPS

/* 1 = LISTEN-ONLY: o ESP32 nunca coloca um bit no barramento (nem ACK, nem
 *     quadro de erro). É o modo pedido e o mais seguro no carro.
 * 0 = NORMAL: o ESP32 continua SEM transmitir quadros (o código nunca chama
 *     twai_transmit), mas responde o bit de ACK. Necessário quando o Sevcon é
 *     o ÚNICO outro nó no barramento (ver README, "Por que pode não chegar nada").
 * A tecla 'm' alterna entre os dois sem regravar. */
#define CAN_SOMENTE_ESCUTA  1

/* ---- Serial --------------------------------------------------------------- */
#define SERIAL_BAUD   115200

/* 1 = cada quadro sai com a decodificação no fim da linha CSV.
 * 0 = só o CSV cru; a decodificação aparece no resumo periódico.
 * Com o Sevcon em operational (~300 quadros/s) só o CSV cru cabe em
 * 115200 baud; por isso o padrão é 0. A tecla 'd' alterna. */
#define DECODIFICAR_CADA_QUADRO  0

/* Intervalo do resumo (linhas começando com '#'), em ms. */
#define RESUMO_MS     2000

/* ---- Filas -----------------------------------------------------------------
 * FILA_DRIVER: entre a interrupção do TWAI e a nossa tarefa de recepção.
 * FILA_QUADROS: entre a tarefa de recepção e a serial (que é lenta).
 * 1024 quadros * 24 bytes = 24 KB de RAM, ~3 s de folga a 300 quadros/s. */
#define FILA_DRIVER   64
#define FILA_QUADROS  1024

#endif
