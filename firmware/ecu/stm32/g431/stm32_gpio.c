/****************************************************************************
 * stm32/g431/stm32_gpio.c
 *
 *   Authors: Daniel P. Carvalho <daniel.carvalho@ufu.br>
 *   Copyright (C) 2021 Daniel P. Carvalho. All rights reserved.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "armv7m.h"
#include "stm32_rcc.h"
#include "stm32_gpio.h"
#include "stm32g431_gpio.h"

/****************************************************************************
 * Private Data
 ****************************************************************************/

/* Endereco base de cada porta (indice = campo GPIO_PORT do pinset). O G431
 * nao tem GPIOH; essa posicao vale zero. */

static const uint32_t g_gpiobase[8] =
{
  STM32_GPIOA_BASE, STM32_GPIOB_BASE, STM32_GPIOC_BASE, STM32_GPIOD_BASE,
  STM32_GPIOE_BASE, STM32_GPIOF_BASE, STM32_GPIOG_BASE, 0
};

/****************************************************************************
 * Public Functions
 ****************************************************************************/

bool stm32_gpio_read(uint32_t pinset)
{
  uint32_t pin;
  uint32_t port;
  uint32_t regval;
  uint32_t base_address;

  int pin_mode;
  int pin_value;

  pin = (pinset & GPIO_PIN_MASK) >> GPIO_PIN_SHIFT;
  port = (pinset & GPIO_PORT_MASK) >> GPIO_PORT_SHIFT;

  base_address = g_gpiobase[port];

  regval = getreg32(base_address + STM32_GPIO_MODER_OFFSET);

  pin_mode = (regval & GPIO_MODER_MASK(pin)) >> GPIO_MODER_SHIFT(pin);
  if (pin_mode == GPIO_MODER_INPUT)
    {
      regval = getreg32(base_address + STM32_GPIO_IDR_OFFSET);
      pin_value = regval & (1 << pin);

    }
  else if (pin_mode == GPIO_MODER_OUTPUT)
    {
      regval = getreg32(base_address + STM32_GPIO_ODR_OFFSET);
      pin_value = regval & (1 << pin);
    }
  else
    {
      return false;
    }

  return pin_value != 0 ? true : false;
}

void stm32_gpio_write(uint32_t pinset, bool value)
{
  uint32_t pin;
  uint32_t port;
  uint32_t regval;
  uint32_t base_address;

  int pin_mode;

  pin = (pinset & GPIO_PIN_MASK) >> GPIO_PIN_SHIFT;
  port = (pinset & GPIO_PORT_MASK) >> GPIO_PORT_SHIFT;

  base_address = g_gpiobase[port];

  regval = getreg32(base_address + STM32_GPIO_MODER_OFFSET);

  pin_mode = (regval & GPIO_MODER_MASK(pin)) >> GPIO_MODER_SHIFT(pin);
  if (pin_mode == GPIO_MODER_OUTPUT)
    {
      /* Escreve no BSRR (bit set/reset register): um 1 no bit n liga o pino
       * n e um 1 no bit n+16 o desliga; bits em 0 nao fazem nada. E uma
       * unica escrita, sem ler antes, entao nao existe a janela da
       * leitura-modificacao-escrita do ODR: uma interrupcao que mude outro
       * pino da mesma porta nao e perdida. */

      putreg32(value ? GPIO_BSRR_SET(pin) : GPIO_BSRR_RESET(pin),
               base_address + STM32_GPIO_BSRR_OFFSET);
    }
}

int stm32_gpio_config(uint32_t configset)
{
  uint32_t pin;
  uint32_t port;

  uint32_t pin_mode;
  uint32_t pin_setting;
  uint32_t base_address;

  pin = (configset & GPIO_PIN_MASK) >> GPIO_PIN_SHIFT;
  port = (configset & GPIO_PORT_MASK) >> GPIO_PORT_SHIFT;

  /* Habilita o clock da porta: sem isso o periferico nao responde. Devolve
   * erro se o chip nao tem a porta pedida. */

  if (stm32_rcc_enable_gpio(port) < 0)
    {
      return -1;
    }

  base_address = g_gpiobase[port];

  /* Configurar pin mode */

  switch (configset & GPIO_MODE_MASK)
    {
      case GPIO_INPUT:
        pin_mode = GPIO_MODER_INPUT;
        break;

      case GPIO_OUTPUT:
        pin_mode = GPIO_MODER_OUTPUT;
        break;
      
      case GPIO_ALT:
        pin_mode = GPIO_MODER_ALT;

        /* Escolhe o periferico ANTES de passar o pino para ele, para nao
         * ligar por um instante o periferico errado. */

        modifyreg32(base_address + (pin < 8 ? STM32_GPIO_AFRL_OFFSET :
                                              STM32_GPIO_AFRH_OFFSET),
                    GPIO_AFR_MASK(pin),
                    ((configset & GPIO_AF_MASK) >> GPIO_AF_SHIFT)
                    << GPIO_AFR_SHIFT(pin));
        break;

      case GPIO_ANALOG:
        pin_mode = GPIO_MODER_ANALOG;
        break;

      default:
        return -1;
        break;
    }

  modifyreg32(base_address + STM32_GPIO_MODER_OFFSET,
              GPIO_MODER_MASK(pin),
              (uint32_t)pin_mode << GPIO_MODER_SHIFT(pin));

  /* Configura tipo da saida PP/OD */

  pin_setting = 0;
  if ((pin_mode == GPIO_MODER_OUTPUT || pin_mode == GPIO_MODER_ALT) &&
      (configset & GPIO_OPENDRAIN) != 0)
    {
      pin_setting = GPIO_OTYPER_OD << GPIO_OT_SHIFT(pin);
    }

  modifyreg32(base_address + STM32_GPIO_OTYPER_OFFSET,
              GPIO_OT_MASK(pin), pin_setting);

  /* Configura a velocidade da saida */

  modifyreg32(base_address + STM32_GPIO_OSPEEDR_OFFSET,
              GPIO_OSPEED_MASK(pin),
              ((configset & GPIO_SPEED_MASK) >> GPIO_SPEED_SHIFT)
              << GPIO_OSPEED_SHIFT(pin));

  /* Configura resistores de Pull-up/Pull-down (nenhum no modo analogico) */

  pin_setting = GPIO_PUPDR_NONE;
  if (pin_mode != GPIO_MODER_ANALOG)
    {
      switch (configset & GPIO_PUPD_MASK)
        {
      
          default:
          case GPIO_FLOAT:    /* No pull-up, pull-down */
            pin_setting = GPIO_PUPDR_NONE;
            break;
      
          case GPIO_PULLUP:
            pin_setting = GPIO_PUPDR_PULLUP;
            break;
      
          case GPIO_PULLDOWN:
            pin_setting = GPIO_PUPDR_PULLDOWN;
            break;
      
      }
    }
  modifyreg32(base_address + STM32_GPIO_PUPDR_OFFSET,
              GPIO_PUPDR_MASK(pin),
              (uint32_t)pin_setting << GPIO_PUPDR_SHIFT(pin));

  return 0;
}
