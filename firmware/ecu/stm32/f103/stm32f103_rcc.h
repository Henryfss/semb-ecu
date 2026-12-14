/****************************************************************************
 * stm32/f103/stm32f103_rcc.h
 *
 *   Registradores do RCC e do AFIO (RM0008).
 *
 ****************************************************************************/

#ifndef __STM32_F103_STM32F103_RCC_H
#define __STM32_F103_STM32F103_RCC_H

#include "stm32f103_memmap.h"

#define STM32_RCC_CR        (STM32_RCC_BASE + 0x0000) /* Osciladores e PLL */
#define STM32_RCC_CFGR      (STM32_RCC_BASE + 0x0004) /* Escolha do clock */
#define STM32_RCC_APB2ENR   (STM32_RCC_BASE + 0x0018)
#define STM32_RCC_APB1ENR   (STM32_RCC_BASE + 0x001c)

#define RCC_CR_HSEON              (1u << 16) /* Liga o cristal */
#define RCC_CR_HSERDY             (1u << 17)
#define RCC_CR_PLLON              (1u << 24)
#define RCC_CR_PLLRDY             (1u << 25)

#define RCC_CFGR_SW_MASK          (3u << 0)
#define RCC_CFGR_SW_PLL           (2u << 0)
#define RCC_CFGR_SWS_MASK         (3u << 2)  /* Clock em uso */
#define RCC_CFGR_SWS_PLL          (2u << 2)
#define RCC_CFGR_PLLSRC_HSE       (1u << 16) /* 0 = HSI / 2 */
#define RCC_CFGR_PLL_MASK         (0x3fu << 16)
#define RCC_CFGR_PLLMUL_2         (0u << 18)
#define RCC_CFGR_PLLMUL_4         (2u << 18)

#define RCC_APB2ENR_AFIOEN        (1u << 0)
#define RCC_APB2ENR_IOPEN(port)   (1u << ((port) + 2)) /* 0 = A ... 4 = E */
#define RCC_APB2ENR_SPI1EN        (1u << 12)
#define RCC_APB1ENR_USART2EN      (1u << 17)
#define RCC_APB1ENR_CAN1EN        (1u << 25)

/* AFIO: no F103 a troca de pinos e feita por periferico, e nao pino a pino */

#define STM32_AFIO_MAPR           (STM32_AFIO_BASE + 0x0004)
#define AFIO_MAPR_CAN_PB8_PB9     (2u << 13)

#endif /* __STM32_F103_STM32F103_RCC_H */
