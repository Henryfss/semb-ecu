/****************************************************************************
 * armv7m/src/armv7m_systick.c
 *
 *   Driver do SysTick.
 *
 ****************************************************************************/

#include "armv7m.h"
#include "armv7m_systick.h"

/* volatile: quem escreve e a interrupcao, quem le e o programa principal. Sem
 * isso o compilador poderia ler uma vez so e o delay() nunca terminaria. */

static volatile uint32_t g_ticks;

void systick_handler(void)
{
  g_ticks++;
}

int armv7m_systick_init(uint32_t reload)
{
  if (reload < 2 || reload > SYSTICK_LOAD_MASK + 1)
    {
      return -1;
    }

  /* Ordem: desliga, define a recarga, zera o contador e so entao liga. Conta
   * de LOAD ate 0 inclusive, por isso LOAD = reload - 1. */

  putreg32(0, ARMV7M_SYSTICK_CTRL);
  putreg32(reload - 1, ARMV7M_SYSTICK_LOAD);
  putreg32(0, ARMV7M_SYSTICK_VAL);
  g_ticks = 0;
  putreg32(SYSTICK_CTRL_CLKSOURCE | SYSTICK_CTRL_TICKINT | SYSTICK_CTRL_ENABLE,
           ARMV7M_SYSTICK_CTRL);
  return 0;
}

uint32_t armv7m_systick_gettick(void)
{
  return g_ticks;
}
