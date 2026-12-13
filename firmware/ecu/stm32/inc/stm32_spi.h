/****************************************************************************
 * stm32/inc/stm32_spi.h
 *
 *   Driver do SPI1: mestre, modo 0, 8 bits.
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32_SPI_H
#define __STM32_INC_STM32_SPI_H

#include <stdint.h>

#define SPI_DIV4   1 /* valores de divisor: clock / 2^(n+1) */
#define SPI_DIV64  5

void    stm32_spi1_init(uint32_t div);
uint8_t stm32_spi1_transfer(uint8_t out); /* envia um byte e devolve o recebido */

#endif /* __STM32_INC_STM32_SPI_H */
