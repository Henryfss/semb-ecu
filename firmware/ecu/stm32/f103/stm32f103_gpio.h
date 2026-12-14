/****************************************************************************
 * stm32/f103/stm32f103_gpio.h
 *
 *   Registradores das portas GPIO do STM32F103 (RM0008).
 *
 *   Diferente do G431: cada pino tem 4 bits (CNF e MODE) num so registrador,
 *   CRL para os pinos 0 a 7 e CRH para os pinos 8 a 15.
 *
 ****************************************************************************/

#ifndef __STM32_F103_STM32F103_GPIO_H
#define __STM32_F103_STM32F103_GPIO_H

#include "stm32f103_memmap.h"

#define STM32_GPIO_CRL_OFFSET     0x0000
#define STM32_GPIO_CRH_OFFSET     0x0004
#define STM32_GPIO_IDR_OFFSET     0x0008
#define STM32_GPIO_ODR_OFFSET     0x000c
#define STM32_GPIO_BSRR_OFFSET    0x0010

#define GPIO_CR_SHIFT(n)          (((n) & 7) << 2)
#define GPIO_CR_MASK(n)           (15u << GPIO_CR_SHIFT(n))

/* Valores dos 4 bits. Entrada: */

#define GPIO_CR_ANALOG            0x0
#define GPIO_CR_FLOAT             0x4
#define GPIO_CR_PULL              0x8 /* O ODR escolhe: 1 = pull-up */

/* Saida: velocidade (MODE) somada ao tipo (CNF) */

#define GPIO_CR_MODE_MASK         0x3 /* 0 = entrada */
#define GPIO_CR_10MHZ             0x1
#define GPIO_CR_2MHZ              0x2
#define GPIO_CR_50MHZ             0x3
#define GPIO_CR_OPENDRAIN         0x4
#define GPIO_CR_ALT               0x8 /* Quem comanda o pino e o periferico */

#define GPIO_BSRR_SET(n)          (1u << (n))
#define GPIO_BSRR_RESET(n)        (1u << ((n) + 16))

#endif /* __STM32_F103_STM32F103_GPIO_H */
