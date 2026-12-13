/****************************************************************************
 * bsp/inc/board.h
 *
 *   Placa NUCLEO-G431KB (STM32G431KB).
 *   Baseado no board.h do lab-13 (Daniel P. Carvalho, UFU).
 *
 ****************************************************************************/

#ifndef __BSP_INC_BOARD_H
#define __BSP_INC_BOARD_H

#include <stdint.h>

/* Clock do sistema. Depois do reset o G431 roda no HSI de 16 MHz e nenhum
 * codigo reconfigura o clock. E a UNICA fonte desse valor: SysTick, USART e
 * CAN dependem dele. */

#define BOARD_SYSCLK_HZ  16000000UL

/* Pinos usados pela aplicacao (indices da tabela em bsp_gpio.c) */

enum board_pin_e
{
  PIN_LED = 0, /* LD2 da Nucleo */
  PIN_SD_CS,
  BOARD_NPINS
};

/* Traduz o numero do pino para porta + pino. Devolve -1 se nao existir. */

int pinMap(int pin, uint32_t *pinset);

/* Entrega os pinos de USART2, FDCAN1 e SPI1 aos perifericos. */

void boardInit(void);

#endif /* __BSP_INC_BOARD_H */
