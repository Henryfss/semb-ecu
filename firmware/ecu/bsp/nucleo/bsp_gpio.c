/****************************************************************************
 * bsp/nucleo/bsp_gpio.c
 *
 *   Mapa de pinos da NUCLEO-G431KB.
 *   Baseado no bsp_gpio.c do lab-13 (Daniel P. Carvalho, UFU).
 *
 ****************************************************************************/

#include "board.h"
#include "stm32_gpio.h"

static const uint32_t g_pins[BOARD_NPINS] =
{
  [PIN_LED]   = GPIO_PORTB | GPIO_PIN8,
  [PIN_SD_CS] = GPIO_PORTA | GPIO_PIN4
};

/* Pinos de periferico: porta, pino e funcao alternativa (datasheet do G431) */

static const uint32_t g_altpins[] =
{
  GPIO_PORTA | GPIO_PIN2  | GPIO_ALT | GPIO_AF7,                /* USART2_TX */
  GPIO_PORTA | GPIO_PIN3  | GPIO_ALT | GPIO_AF7,                /* USART2_RX */
  GPIO_PORTA | GPIO_PIN11 | GPIO_ALT | GPIO_AF9 | GPIO_PULLUP,  /* FDCAN1_RX */
  GPIO_PORTA | GPIO_PIN12 | GPIO_ALT | GPIO_AF9 | GPIO_SPEED_FAST, /* _TX */
  GPIO_PORTA | GPIO_PIN5  | GPIO_ALT | GPIO_AF5 | GPIO_SPEED_FAST, /* SCK */
  GPIO_PORTA | GPIO_PIN6  | GPIO_ALT | GPIO_AF5 | GPIO_PULLUP,  /* SPI1_MISO */
  GPIO_PORTA | GPIO_PIN7  | GPIO_ALT | GPIO_AF5 | GPIO_SPEED_FAST /* MOSI */
};

int pinMap(int pin, uint32_t *pinset)
{
  if (pin < 0 || pin >= BOARD_NPINS)
    {
      return -1;
    }

  *pinset = g_pins[pin];
  return 0;
}

void boardInit(void)
{
  unsigned i;

  for (i = 0; i < sizeof(g_altpins) / sizeof(g_altpins[0]); i++)
    {
      stm32_gpio_config(g_altpins[i]);
    }
}
