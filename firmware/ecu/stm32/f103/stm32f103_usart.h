/****************************************************************************
 * stm32/f103/stm32f103_usart.h
 *
 *   Registradores da USART2 (RM0008).
 *
 ****************************************************************************/

#ifndef __STM32_F103_STM32F103_USART_H
#define __STM32_F103_STM32F103_USART_H

#include "stm32f103_memmap.h"

#define STM32_USART2_SR   (STM32_USART2_BASE + 0x0000)
#define STM32_USART2_DR   (STM32_USART2_BASE + 0x0004)
#define STM32_USART2_BRR  (STM32_USART2_BASE + 0x0008)
#define STM32_USART2_CR1  (STM32_USART2_BASE + 0x000c)

#define USART_SR_TXE      (1u << 7)  /* Pode escrever o proximo byte */
#define USART_CR1_TE      (1u << 3)  /* Liga o transmissor */
#define USART_CR1_UE      (1u << 13) /* Liga a USART */

#endif /* __STM32_F103_STM32F103_USART_H */
