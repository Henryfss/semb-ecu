/****************************************************************************
 * stm32/g431/stm32_usart.c
 *
 *   Driver da USART2 (so transmissao, 8N1).
 *
 ****************************************************************************/

#include "armv7m.h"
#include "stm32_rcc.h"
#include "stm32g431_rcc.h"
#include "stm32_usart.h"
#include "stm32g431_usart.h"

void stm32_usart2_init(uint32_t clock_hz, uint32_t baud)
{
  stm32_rcc_enable(STM32_RCC_APB1ENR1, RCC_APB1ENR1_USART2EN);
  putreg32(0, STM32_USART2_CR1);
  putreg32((clock_hz + baud / 2) / baud, STM32_USART2_BRR);
  putreg32(USART_CR1_TE | USART_CR1_UE, STM32_USART2_CR1);
}

void stm32_usart2_putc(uint8_t c)
{
  while ((getreg32(STM32_USART2_ISR) & USART_ISR_TXE) == 0)
    {
    }

  putreg32(c, STM32_USART2_TDR);
}
