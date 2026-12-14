/****************************************************************************
 * bsp/bluepill/bsp_gpio.c
 *
 *   Mapa de pinos da Blue Pill (STM32F103C8).
 *   Baseado no bsp_gpio.c do lab-13 (Daniel P. Carvalho, UFU).
 *
 ****************************************************************************/

#include "board.h"
#include "stm32_gpio.h"
#include "stm32_rcc.h"

static const uint32_t g_pins[BOARD_NPINS] =
{
  [PIN_LED]   = GPIO_PORTC | GPIO_PIN13,
  [PIN_SD_CS] = GPIO_PORTA | GPIO_PIN4
};

/* Pinos de periferico. O CAN fica em PB8/PB9, e nao em PA11/PA12, porque estes
 * sao os fios de dados da USB da placa, e muitos carregadores e powerbanks
 * ligam um no outro. No F103, entrada de periferico e GPIO_INPUT. */

static const uint32_t g_altpins[] =
{
  GPIO_PORTA | GPIO_PIN2 | GPIO_ALT,                     /* USART2_TX */
  GPIO_PORTB | GPIO_PIN8 | GPIO_INPUT | GPIO_PULLUP,     /* CAN_RX */
  GPIO_PORTB | GPIO_PIN9 | GPIO_ALT | GPIO_SPEED_FAST,   /* CAN_TX */
  GPIO_PORTA | GPIO_PIN5 | GPIO_ALT | GPIO_SPEED_FAST,   /* SPI1_SCK */
  GPIO_PORTA | GPIO_PIN6 | GPIO_INPUT | GPIO_PULLUP,     /* SPI1_MISO */
  GPIO_PORTA | GPIO_PIN7 | GPIO_ALT | GPIO_SPEED_FAST    /* SPI1_MOSI */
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

  stm32_rcc_clock_16mhz();
  stm32_rcc_can_pb8_pb9();

  for (i = 0; i < sizeof(g_altpins) / sizeof(g_altpins[0]); i++)
    {
      stm32_gpio_config(g_altpins[i]);
    }
}
