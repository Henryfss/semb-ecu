/****************************************************************************
 * hal/src/init.c
 *
 *   Inicializacao do ambiente, antes de setup().
 *
 ****************************************************************************/

#include "armv7m_systick.h"
#include "arduino.h"
#include "hal_init.h"
#include "stm32_usart.h"

void init(void)
{
  boardInit(); /* primeiro: e aqui que o clock chega ao valor final */
  armv7m_systick_init(BOARD_SYSCLK_HZ / 1000);
  stm32_usart2_init(BOARD_SYSCLK_HZ, 115200);
}
