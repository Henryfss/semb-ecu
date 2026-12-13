/****************************************************************************
 * stm32/inc/stm32_rcc.h
 *
 *   Driver do RCC (Reset and Clock Control) do STM32G431.
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32_RCC_H
#define __STM32_INC_STM32_RCC_H

#include <stdint.h>

#include "stm32g431_rcc.h"

/* Habilita o clock de uma porta GPIO (0 = A ... 6 = G). Devolve -1 se o chip
 * nao tiver a porta. */

int stm32_rcc_enable_gpio(uint32_t port);

/* Liga bits de um registrador xxxENR do RCC e espera o clock valer. */

void stm32_rcc_enable(uint32_t enr, uint32_t bits);

#endif /* __STM32_INC_STM32_RCC_H */
