/****************************************************************************
 * stm32/g431/stm32g431_memmap.h
 *
 *   Enderecos base dos perifericos usados do STM32G431 (RM0440).
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32G431_MEMMAP_H
#define __STM32_INC_STM32G431_MEMMAP_H

/* APB1 */

#define STM32_USART2_BASE     0x40004400
#define STM32_FDCAN1_BASE     0x40006400
#define STM32_FDCAN1_RAM_BASE 0x4000a400 /* RAM de mensagens do FDCAN1 */

/* APB2 */

#define STM32_SPI1_BASE       0x40013000

/* AHB1 */

#define STM32_RCC_BASE        0x40021000

/* AHB2 (no G4 as portas GPIO ficam aqui; no F411, no AHB1) */

#define STM32_GPIOA_BASE      0x48000000
#define STM32_GPIOB_BASE      0x48000400
#define STM32_GPIOC_BASE      0x48000800
#define STM32_GPIOD_BASE      0x48000c00
#define STM32_GPIOE_BASE      0x48001000
#define STM32_GPIOF_BASE      0x48001400
#define STM32_GPIOG_BASE      0x48001800

/* Interrupcoes (posicao na tabela de vetores = 16 + numero) */

#define STM32_IRQ_FDCAN1_IT0  21

#endif /* __STM32_INC_STM32G431_MEMMAP_H */
