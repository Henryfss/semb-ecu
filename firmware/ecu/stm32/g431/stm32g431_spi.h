/****************************************************************************
 * stm32/g431/stm32g431_spi.h
 *
 *   Registradores do SPI1 do STM32G431.
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32G431_SPI_H
#define __STM32_INC_STM32G431_SPI_H

#include "stm32g431_memmap.h"

#define STM32_SPI1_CR1    (STM32_SPI1_BASE + 0x0000)
#define STM32_SPI1_CR2    (STM32_SPI1_BASE + 0x0004)
#define STM32_SPI1_SR     (STM32_SPI1_BASE + 0x0008)
#define STM32_SPI1_DR     (STM32_SPI1_BASE + 0x000c)

#define SPI_CR1_MSTR      (1u << 2)  /* Mestre */
#define SPI_CR1_BR_SHIFT  3          /* Clock / 2^(BR+1) */
#define SPI_CR1_SPE       (1u << 6)  /* Liga o SPI */
#define SPI_CR1_SSI       (1u << 8)  /* Nivel do NSS por software */
#define SPI_CR1_SSM       (1u << 9)  /* NSS por software (CS e um GPIO) */
#define SPI_CR2_DS_8BIT   (7u << 8)  /* Quadros de 8 bits */
#define SPI_CR2_FRXTH     (1u << 12) /* RXNE com 1 byte recebido */
#define SPI_SR_RXNE       (1u << 0)
#define SPI_SR_TXE        (1u << 1)

#endif /* __STM32_INC_STM32G431_SPI_H */
