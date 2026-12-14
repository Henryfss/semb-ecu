/****************************************************************************
 * stm32/g431/stm32_spi.c
 *
 *   Driver do SPI1: mestre, modo 0, 8 bits.
 *
 ****************************************************************************/

#include "armv7m.h"
#include "stm32_rcc.h"
#include "stm32g431_rcc.h"
#include "stm32_spi.h"
#include "stm32g431_spi.h"

void stm32_spi1_init(uint32_t div)
{
  stm32_rcc_enable(STM32_RCC_APB2ENR, RCC_APB2ENR_SPI1EN);
  putreg32(0, STM32_SPI1_CR1);
  putreg32(SPI_CR2_DS_8BIT | SPI_CR2_FRXTH, STM32_SPI1_CR2);
  putreg32(SPI_CR1_MSTR | SPI_CR1_SSM | SPI_CR1_SSI |
           div << SPI_CR1_BR_SHIFT, STM32_SPI1_CR1);
  modifyreg32(STM32_SPI1_CR1, 0, SPI_CR1_SPE);
}

uint8_t stm32_spi1_transfer(uint8_t out)
{
  while ((getreg32(STM32_SPI1_SR) & SPI_SR_TXE) == 0)
    {
    }

  putreg8(out, STM32_SPI1_DR);
  while ((getreg32(STM32_SPI1_SR) & SPI_SR_RXNE) == 0)
    {
    }

  return getreg8(STM32_SPI1_DR);
}
