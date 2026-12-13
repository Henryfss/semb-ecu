/****************************************************************************
 * hal/src/delay.c
 *
 *   millis() e delay(). Nao conhece o hardware: e testado no PC.
 *
 ****************************************************************************/

#include "armv7m_systick.h"
#include "arduino.h"

uint32_t millis(void)
{
  return armv7m_systick_gettick();
}

void delay(uint32_t ms)
{
  uint32_t start = millis();

  if (ms == 0)
    {
      return;
    }

  /* Compara INTERVALOS: a subtracao sem sinal vale mesmo se o contador der a
   * volta. "<=" espera ms + 1 ticks, porque o primeiro pode estar no fim. O
   * maior valor possivel e limitado para a condicao poder ficar falsa. */

  if (ms == UINT32_MAX)
    {
      ms--;
    }

  while (millis() - start <= ms)
    {
    }
}
