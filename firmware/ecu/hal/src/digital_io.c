/****************************************************************************
 * hal/src/digital_io.c
 *
 *   Authors: Daniel Pereira de Carvalho <daniel.carvalho@ufu.br>
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "board.h"
#include "stm32_gpio.h"

#include "digital_io.h"

/****************************************************************************
 * Private Function Prototypes
 ****************************************************************************/

/****************************************************************************
 * Public Functions
 ****************************************************************************/

/****************************************************************************
 * Name: digitalRead   
 ****************************************************************************/

int digitalRead(int pin)
{
  uint32_t pinset;
  bool value;

  if (pinMap(pin, &pinset) != 0)
    {
      return LOW;
    }

  value = stm32_gpio_read(pinset);
  return value == true ? HIGH : LOW;
}

/****************************************************************************
 * Name: digitalWrite   
 ****************************************************************************/

void digitalWrite(int pin, int value)
{
  uint32_t pinset;

  if (pinMap(pin, &pinset) != 0)
    {
      return;
    }
  
  stm32_gpio_write(pinset, (bool)value);  
}

/****************************************************************************
 * Name: pinMode   
 ****************************************************************************/

void pinMode(int pin, int mode)
{
  uint32_t configset = 0;

  if (pinMap(pin, &configset) != 0)
    {
      return;
    }
  
  switch (mode)
    {
      case INPUT_PULLUP:
        configset |= GPIO_PULLUP;
      case INPUT:
        configset |= GPIO_INPUT;
        break;
      case OUTPUT:
        configset |= (GPIO_OUTPUT | GPIO_PUSHPULL) ;
        break;
      default:
        return;
    }

  stm32_gpio_config(configset);
}