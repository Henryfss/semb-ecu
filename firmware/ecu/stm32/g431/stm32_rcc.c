/****************************************************************************
 * stm32/g431/stm32_rcc.c
 *
 *   Driver do RCC (Reset and Clock Control) do STM32G431.
 *
 ****************************************************************************/

#include "armv7m.h"
#include "stm32_rcc.h"
#include "stm32g431_rcc.h"

void stm32_rcc_enable(uint32_t enr, uint32_t bits)
{
  modifyreg32(enr, 0, bits);

  /* Ler de volta garante que o clock ja esta ativo no primeiro acesso. */

  (void)getreg32(enr);
}

int stm32_rcc_enable_gpio(uint32_t port)
{
  if (port > 6)
    {
      return -1;
    }

  stm32_rcc_enable(STM32_RCC_AHB2ENR, RCC_AHB2ENR_GPIOEN(port));
  return 0;
}
