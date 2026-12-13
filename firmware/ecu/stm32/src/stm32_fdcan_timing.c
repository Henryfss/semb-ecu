/****************************************************************************
 * stm32/src/stm32_fdcan_timing.c
 *
 *   Calculo do tempo de bit do CAN.
 *
 ****************************************************************************/

#include "stm32_fdcan.h"
#include "stm32g431_fdcan.h"

int stm32_fdcan_timing(uint32_t clock_hz, uint32_t kbps, uint32_t *nbtp)
{
  uint32_t tq; /* pedacos (time quanta) em que cada bit e dividido */

  if (kbps == 0)
    {
      return -1;
    }

  for (tq = 32; tq >= 8; tq -= 8)
    {
      uint32_t div = kbps * 1000 * tq;
      uint32_t brp = clock_hz / div;

      if (clock_hz % div == 0 && brp >= 1 && brp <= 512)
        {
          /* 1 tq de sincronismo + seg1 | amostra | seg2 (1/8 do bit). Os
           * campos guardam o valor menos 1. */

          uint32_t seg2 = tq / 8;
          uint32_t seg1 = tq - 1 - seg2;

          *nbtp = (seg2 - 1) << FDCAN_NBTP_NSJW_SHIFT |
                  (brp - 1) << FDCAN_NBTP_NBRP_SHIFT |
                  (seg1 - 1) << FDCAN_NBTP_NTSEG1_SHIFT |
                  (seg2 - 1) << FDCAN_NBTP_NTSEG2_SHIFT;
          return 0;
        }
    }

  return -1;
}
