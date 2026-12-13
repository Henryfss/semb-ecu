/****************************************************************************
 * hal/src/serial.c
 *
 *   Porta serial do USB do ST-Link (115200 8N1).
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
