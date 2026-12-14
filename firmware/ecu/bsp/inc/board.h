/****************************************************************************
 * bsp/inc/board.h
 *
 *   Placa da ECU: Blue Pill (STM32F103C8) ou NUCLEO-G431KB. Cada uma tem seu
 *   mapa de pinos em bsp/bluepill e bsp/nucleo; o Makefile escolhe (PLACA).
 *   Baseado no board.h do lab-13 (Daniel P. Carvalho, UFU).
 *
 ****************************************************************************/

#ifndef __BSP_INC_BOARD_H
#define __BSP_INC_BOARD_H

#include <stdint.h>

/* Clock do sistema, igual nas duas placas. O G431 ja acorda em 16 MHz; o F103
 * acorda em 8 MHz e boardInit() o leva a 16. E a UNICA fonte desse valor:
 * SysTick, USART e CAN dependem dele. */

#define BOARD_SYSCLK_HZ  16000000UL

/* Pinos usados pela aplicacao (indices da tabela em bsp_gpio.c) */

enum board_pin_e
{
  PIN_LED = 0, /* PB8 na Nucleo, PC13 na Blue Pill */
  PIN_SD_CS,
  BOARD_NPINS
};

/* Traduz o numero do pino para porta + pino. Devolve -1 se nao existir. */

int pinMap(int pin, uint32_t *pinset);

/* Ajusta o clock e entrega os pinos de USART2, CAN e SPI1 aos perifericos. */

void boardInit(void);

#endif /* __BSP_INC_BOARD_H */
