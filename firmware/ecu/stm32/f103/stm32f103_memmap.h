/****************************************************************************
 * stm32/f103/stm32f103_memmap.h
 *
 *   Enderecos base dos perifericos do STM32F103 (RM0008).
 *
 ****************************************************************************/

#ifndef __STM32_F103_STM32F103_MEMMAP_H
#define __STM32_F103_STM32F103_MEMMAP_H

/* APB1 */

#define STM32_USART2_BASE     0x40004400
#define STM32_CAN1_BASE       0x40006400

/* APB2 (no F103 as portas GPIO ficam aqui; no G431, no AHB2) */

#define STM32_AFIO_BASE       0x40010000
#define STM32_GPIOA_BASE      0x40010800
#define STM32_GPIOB_BASE      0x40010c00
#define STM32_GPIOC_BASE      0x40011000
#define STM32_GPIOD_BASE      0x40011400
#define STM32_GPIOE_BASE      0x40011800
#define STM32_SPI1_BASE       0x40013000

/* AHB */

#define STM32_RCC_BASE        0x40021000

/* Interrupcoes (posicao na tabela de vetores = 16 + numero) */

#define STM32_IRQ_CAN1_RX0    20

#endif /* __STM32_F103_STM32F103_MEMMAP_H */
