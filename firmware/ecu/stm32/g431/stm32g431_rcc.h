/****************************************************************************
 * stm32/g431/stm32g431_rcc.h
 *
 *   Registradores do RCC do STM32G431.
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32G431_RCC_H
#define __STM32_INC_STM32G431_RCC_H

#include "stm32g431_memmap.h"

#define STM32_RCC_AHB2ENR_OFFSET   0x004c
#define STM32_RCC_APB1ENR1_OFFSET  0x0058
#define STM32_RCC_APB2ENR_OFFSET   0x0060
#define STM32_RCC_CCIPR_OFFSET     0x0088

#define STM32_RCC_AHB2ENR   (STM32_RCC_BASE + STM32_RCC_AHB2ENR_OFFSET)
#define STM32_RCC_APB1ENR1  (STM32_RCC_BASE + STM32_RCC_APB1ENR1_OFFSET)
#define STM32_RCC_APB2ENR   (STM32_RCC_BASE + STM32_RCC_APB2ENR_OFFSET)
#define STM32_RCC_CCIPR     (STM32_RCC_BASE + STM32_RCC_CCIPR_OFFSET)

#define RCC_AHB2ENR_GPIOEN(port)  (1u << (port)) /* 0 = A ... 6 = G */
#define RCC_APB1ENR1_USART2EN     (1u << 17)
#define RCC_APB1ENR1_FDCANEN      (1u << 25)
#define RCC_APB2ENR_SPI1EN        (1u << 12)

/* CCIPR: de onde vem o clock de cada periferico */

#define RCC_CCIPR_FDCANSEL_MASK   (3u << 24)
#define RCC_CCIPR_FDCANSEL_PCLK1  (2u << 24)

#endif /* __STM32_INC_STM32G431_RCC_H */
