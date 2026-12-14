/****************************************************************************
 * stm32/f103/stm32_rcc.c
 *
 *   Driver do RCC (Reset and Clock Control) do STM32F103.
 *
 ****************************************************************************/

#include "armv7m.h"
#include "stm32_rcc.h"
#include "stm32f103_rcc.h"

void stm32_rcc_enable(uint32_t enr, uint32_t bits)
{
  modifyreg32(enr, 0, bits);

  /* Ler de volta garante que o clock ja esta ativo no primeiro acesso. */

  (void)getreg32(enr);
}

int stm32_rcc_enable_gpio(uint32_t port)
{
  if (port > 4)
    {
      return -1;
    }

  stm32_rcc_enable(STM32_RCC_APB2ENR, RCC_APB2ENR_IOPEN(port));
  return 0;
}

/* O F103 acorda no HSI de 8 MHz. Aqui ele passa para 16 MHz, o mesmo clock da
 * Nucleo, a partir do cristal de 8 MHz da placa (x2). O cristal e mais preciso
 * que o HSI, o que o CAN agradece. Se ele nao partir, usa o HSI (8 / 2 x 4).
 * Ate 24 MHz a FLASH nao precisa de espera. */

void stm32_rcc_clock_16mhz(void)
{
  uint32_t pll = RCC_CFGR_PLLMUL_4;
  uint32_t i;

  modifyreg32(STM32_RCC_CR, 0, RCC_CR_HSEON);
  for (i = 0; i < 20000; i++)
    {
      if ((getreg32(STM32_RCC_CR) & RCC_CR_HSERDY) != 0)
        {
          pll = RCC_CFGR_PLLSRC_HSE | RCC_CFGR_PLLMUL_2;
          break;
        }
    }

  modifyreg32(STM32_RCC_CFGR, RCC_CFGR_PLL_MASK, pll);
  modifyreg32(STM32_RCC_CR, 0, RCC_CR_PLLON);
  while ((getreg32(STM32_RCC_CR) & RCC_CR_PLLRDY) == 0)
    {
    }

  modifyreg32(STM32_RCC_CFGR, RCC_CFGR_SW_MASK, RCC_CFGR_SW_PLL);
  while ((getreg32(STM32_RCC_CFGR) & RCC_CFGR_SWS_MASK) != RCC_CFGR_SWS_PLL)
    {
    }
}

void stm32_rcc_can_pb8_pb9(void)
{
  stm32_rcc_enable(STM32_RCC_APB2ENR, RCC_APB2ENR_AFIOEN);

  /* Escreve o registrador inteiro: os bits do SWD neste registrador nao podem
   * ser lidos, e zero neles mantem a gravacao pelo ST-Link funcionando. */

  putreg32(AFIO_MAPR_CAN_PB8_PB9, STM32_AFIO_MAPR);
}
