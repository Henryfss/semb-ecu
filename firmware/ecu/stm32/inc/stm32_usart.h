/****************************************************************************
 * stm32/inc/stm32_usart.h
 *
 *   Driver da USART2 (so transmissao, 8N1).
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32_USART_H
#define __STM32_INC_STM32_USART_H

#include <stdint.h>

void stm32_usart2_init(uint32_t clock_hz, uint32_t baud);
void stm32_usart2_putc(uint8_t c); /* espera a vez do byte */

#endif /* __STM32_INC_STM32_USART_H */
