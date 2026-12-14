/****************************************************************************
 * stm32g431_gpio.h
 *
 *   Authors: Daniel P. Carvalho <daniel.carvalho@ufu.br>
 *   Copyright (C) 2021 Daniel P. Carvalho. All rights reserved.
 *
 ****************************************************************************/

#ifndef __STM32G431_GPIO_H
#define __STM32G431_GPIO_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "stm32g431_memmap.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Register Offsets *********************************************************/

#define STM32_GPIO_MODER_OFFSET   0x0000  /* GPIO port mode register */
#define STM32_GPIO_OTYPER_OFFSET  0x0004  /* GPIO port output type register */
#define STM32_GPIO_OSPEEDR_OFFSET 0x0008
#define STM32_GPIO_PUPDR_OFFSET   0x000c
#define STM32_GPIO_IDR_OFFSET     0x0010
#define STM32_GPIO_ODR_OFFSET     0x0014
#define STM32_GPIO_BSRR_OFFSET    0x0018
#define STM32_GPIO_AFRL_OFFSET    0x0020  /* Funcao alternativa, pinos 0-7 */
#define STM32_GPIO_AFRH_OFFSET    0x0024  /* Funcao alternativa, pinos 8-15 */

/* Register Addresses *******************************************************/

#define STM32_GPIOC_MODER        (STM32_GPIOC_BASE+STM32_GPIO_MODER_OFFSET)
#define STM32_GPIOC_OTYPER       (STM32_GPIOC_BASE+STM32_GPIO_OTYPER_OFFSET)
#define STM32_GPIOC_OSPEEDR      (STM32_GPIOC_BASE+STM32_GPIO_OSPEEDR_OFFSET)
#define STM32_GPIOC_PUPDR        (STM32_GPIOC_BASE+STM32_GPIO_PUPDR_OFFSET)
#define STM32_GPIOC_BSRR         (STM32_GPIOC_BASE+STM32_GPIO_BSRR_OFFSET)

/* GPIO port mode register */

#define GPIO_MODER_INPUT           (0) /* Input */
#define GPIO_MODER_OUTPUT          (1) /* General purpose output mode */
#define GPIO_MODER_ALT             (2) /* Alternate mode */
#define GPIO_MODER_ANALOG          (3) /* Analog mode */

#define GPIO_MODER_SHIFT(n)        (n << 1)
#define GPIO_MODER_MASK(n)         (3u << GPIO_MODER_SHIFT(n))

/* GPIO port output type register */

#define GPIO_OTYPER_PP             (0) /* 0=Output push-pull */
#define GPIO_OTYPER_OD             (1) /* 1=Output open-drain */

#define GPIO_OT_SHIFT(n)           (n)
#define GPIO_OT_MASK(n)            (1 << GPIO_OT_SHIFT(n))

/* GPIO port output speed register */

#define GPIO_OSPEEDR_LOW           (0)
#define GPIO_OSPEEDR_MEDIUM        (1)
#define GPIO_OSPEEDR_FAST          (2)
#define GPIO_OSPEEDR_HIGH          (3)

#define GPIO_OSPEED_SHIFT(n)       (n << 1)
#define GPIO_OSPEED_MASK(n)        (3u << GPIO_OSPEED_SHIFT(n))

/* GPIO port pull-up/pull-down register */

#define GPIO_PUPDR_NONE            (0)
#define GPIO_PUPDR_PULLUP          (1)
#define GPIO_PUPDR_PULLDOWN        (2)

#define GPIO_PUPDR_SHIFT(n)       (n << 1)
#define GPIO_PUPDR_MASK(n)        (3u << GPIO_PUPDR_SHIFT(n))

/* GPIO port bit set/reset register */

#define GPIO_AFR_SHIFT(n)         (((n) & 7) << 2)
#define GPIO_AFR_MASK(n)          (15u << GPIO_AFR_SHIFT(n))

#define GPIO_BSRR_SET(n)          (1u << (n))
#define GPIO_BSRR_RESET(n)        (1u << ((n) + 16))

#endif /* __STM32G431_GPIO_H */