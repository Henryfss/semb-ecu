/****************************************************************************
 * tests/test_can_timing.c
 *
 *   Teste no PC do calculo do tempo de bit do CAN.
 *
 ****************************************************************************/

#include <assert.h>
#include <stdio.h>

#include "stm32_can.h"

/* Refaz a conta a partir do registrador: bitrate e ponto de amostragem */

static void check(uint32_t kbps)
{
  uint32_t r;
  uint32_t seg1;
  uint32_t seg2;
  uint32_t brp;

  assert(stm32_can_timing(16000000, kbps, &r) == 0);
#ifdef STM32F103 /* BTR */
  seg2 = ((r >> 20) & 0x7) + 1;
  seg1 = ((r >> 16) & 0xf) + 1;
  brp = (r & 0x3ff) + 1;
#else /* NBTP */
  seg2 = (r & 0x7f) + 1;
  seg1 = ((r >> 8) & 0xff) + 1;
  brp = ((r >> 16) & 0x1ff) + 1;
#endif
  assert(16000000 / (brp * (1 + seg1 + seg2)) == kbps * 1000);
  assert((1 + seg1) * 1000 / (1 + seg1 + seg2) == 875);
}

int main(void)
{
  uint32_t r;

  check(125);
  check(250);
  check(500);
  check(1000);
  assert(stm32_can_timing(16000000, 0, &r) == -1);
  assert(stm32_can_timing(16000000, 300, &r) == -1);

  printf("test_can_timing: OK\n");
  return 0;
}
