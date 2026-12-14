/****************************************************************************
 * stm32/f103/stm32_can_timing.c
 *
 *   Calculo do tempo de bit do CAN (registrador BTR).
 *
 ****************************************************************************/

#include "stm32_can.h"
#include "stm32f103_can.h"

int stm32_can_timing(uint32_t clock_hz, uint32_t kbps, uint32_t *btr)
{
  uint32_t tq; /* pedacos (time quanta) em que cada bit e dividido */

  if (kbps == 0)
    {
      return -1;
    }

  for (tq = 16; tq >= 8; tq -= 8)
    {
      uint32_t div = kbps * 1000 * tq;
      uint32_t brp = clock_hz / div;

      if (clock_hz % div == 0 && brp >= 1 && brp <= 1024)
        {
          /* 1 tq de sincronismo + seg1 | amostra | seg2 (1/8 do bit). Os
           * campos guardam o valor menos 1. */

          uint32_t seg2 = tq / 8;
          uint32_t seg1 = tq - 1 - seg2;

          *btr = (seg2 - 1) << CAN_BTR_SJW_SHIFT |
                 (seg2 - 1) << CAN_BTR_TS2_SHIFT |
                 (seg1 - 1) << CAN_BTR_TS1_SHIFT |
                 (brp - 1) << CAN_BTR_BRP_SHIFT;
          return 0;
        }
    }

  return -1;
}
