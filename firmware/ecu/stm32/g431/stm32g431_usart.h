/****************************************************************************
 * stm32/g431/stm32g431_usart.h
 *
 *   Registradores da USART2 do STM32G431.
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32G431_USART_H
#define __STM32_INC_STM32G431_USART_H

#include "stm32g431_memmap.h"

#define STM32_USART2_CR1  (STM32_USART2_BASE + 0x0000)
#define STM32_USART2_BRR  (STM32_USART2_BASE + 0x000c)
#define STM32_USART2_ISR  (STM32_USART2_BASE + 0x001c)
#define STM32_USART2_TDR  (STM32_USART2_BASE + 0x0028)

#define USART_CR1_UE      (1u << 0) /* Liga a USART */
#define USART_CR1_TE      (1u << 3) /* Liga o transmissor */
#define USART_ISR_TXE     (1u << 7) /* Pode escrever o proximo byte */

#endif /* __STM32_INC_STM32G431_USART_H */
