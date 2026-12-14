/****************************************************************************
 * stm32/f103/stm32_gpio.c
 *
 *   GPIO do STM32F103, com a mesma interface do G431 (stm32_gpio.h).
 *
 ****************************************************************************/

#include "armv7m.h"
#include "stm32_gpio.h"
#include "stm32_rcc.h"
#include "stm32f103_gpio.h"

static const uint32_t g_gpiobase[5] =
{
  STM32_GPIOA_BASE, STM32_GPIOB_BASE, STM32_GPIOC_BASE, STM32_GPIOD_BASE,
  STM32_GPIOE_BASE
};

#define PIN(pinset)   (((pinset) & GPIO_PIN_MASK) >> GPIO_PIN_SHIFT)
#define PORT(pinset)  (((pinset) & GPIO_PORT_MASK) >> GPIO_PORT_SHIFT)

/* Registrador de configuracao do pino: CRL ou CRH */

static uint32_t cr_address(uint32_t pinset)
{
  return g_gpiobase[PORT(pinset)] +
         (PIN(pinset) < 8 ? STM32_GPIO_CRL_OFFSET : STM32_GPIO_CRH_OFFSET);
}

/* Os 4 bits atuais do pino */

static uint32_t cr_bits(uint32_t pinset)
{
  return (getreg32(cr_address(pinset)) >> GPIO_CR_SHIFT(PIN(pinset))) & 15;
}

bool stm32_gpio_read(uint32_t pinset)
{
  uint32_t offset = (cr_bits(pinset) & GPIO_CR_MODE_MASK) == 0 ?
                    STM32_GPIO_IDR_OFFSET : STM32_GPIO_ODR_OFFSET;

  return (getreg32(g_gpiobase[PORT(pinset)] + offset) >> PIN(pinset)) & 1;
}

void stm32_gpio_write(uint32_t pinset, bool value)
{
  /* So em pino de saida: numa entrada, o ODR escolhe o pull-up/pull-down */

  if ((cr_bits(pinset) & GPIO_CR_MODE_MASK) != 0)
    {
      putreg32(value ? GPIO_BSRR_SET(PIN(pinset)) : GPIO_BSRR_RESET(PIN(pinset)),
               g_gpiobase[PORT(pinset)] + STM32_GPIO_BSRR_OFFSET);
    }
}

/* O campo GPIO_AF do pinset e ignorado: no F103 a funcao alternativa vem do
 * AFIO. E GPIO_ALT vale so para SAIDAS; pino de entrada de periferico (RX,
 * MISO) e configurado como GPIO_INPUT. */

int stm32_gpio_config(uint32_t configset)
{
  static const uint8_t speed[4] =
  {
    GPIO_CR_2MHZ, GPIO_CR_10MHZ, GPIO_CR_50MHZ, GPIO_CR_50MHZ
  };

  uint32_t pin = PIN(configset);
  uint32_t bits;

  if (stm32_rcc_enable_gpio(PORT(configset)) < 0)
    {
      return -1;
    }

  switch (configset & GPIO_MODE_MASK)
    {
      case GPIO_OUTPUT:
      case GPIO_ALT:
        bits = speed[(configset & GPIO_SPEED_MASK) >> GPIO_SPEED_SHIFT];
        if ((configset & GPIO_OPENDRAIN) != 0)
          {
            bits |= GPIO_CR_OPENDRAIN;
          }

        if ((configset & GPIO_MODE_MASK) == GPIO_ALT)
          {
            bits |= GPIO_CR_ALT;
          }
        break;

      case GPIO_INPUT:
        bits = GPIO_CR_FLOAT;
        if ((configset & GPIO_PUPD_MASK) != GPIO_FLOAT)
          {
            bits = GPIO_CR_PULL;
            putreg32((configset & GPIO_PUPD_MASK) == GPIO_PULLUP ?
                     GPIO_BSRR_SET(pin) : GPIO_BSRR_RESET(pin),
                     g_gpiobase[PORT(configset)] + STM32_GPIO_BSRR_OFFSET);
          }
        break;

      default:
        bits = GPIO_CR_ANALOG;
        break;
    }

  modifyreg32(cr_address(configset), GPIO_CR_MASK(pin),
              bits << GPIO_CR_SHIFT(pin));
  return 0;
}
