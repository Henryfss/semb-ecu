/****************************************************************************
 * stm32/inc/stm32_rcc.h
 *
 *   Interface do RCC (Reset and Clock Control).
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32_RCC_H
#define __STM32_INC_STM32_RCC_H

#include <stdint.h>

/* Habilita o clock de uma porta GPIO (0 = A, 1 = B...). Devolve -1 se o chip
 * nao tiver a porta. */

int stm32_rcc_enable_gpio(uint32_t port);

/* Liga bits de um registrador xxxENR do RCC e espera o clock valer. */

void stm32_rcc_enable(uint32_t enr, uint32_t bits);

/* So no STM32F103: passa o chip para 16 MHz e leva o CAN para PB8/PB9. */

void stm32_rcc_clock_16mhz(void);
void stm32_rcc_can_pb8_pb9(void);

#endif /* __STM32_INC_STM32_RCC_H */
