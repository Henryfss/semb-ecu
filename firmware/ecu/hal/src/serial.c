/****************************************************************************
 * hal/src/serial.c
 *
 *   Porta serial USART2 (115200 8N1). Na Nucleo ela sai pelo USB do ST-Link;
 *   na Blue Pill, no pino PA2 (precisa de um conversor USB-serial).
 *
 ****************************************************************************/

#include "serial.h"
#include "stm32_usart.h"

void serialPrint(const char *s)
{
  for (; *s != 0; s++)
    {
      if (*s == '\n')
        {
          stm32_usart2_putc('\r');
        }

      stm32_usart2_putc(*s);
    }
}
