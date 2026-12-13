/****************************************************************************
 * stm32/inc/stm32_fdcan.h
 *
 *   Driver do FDCAN1 em CAN classico, com recepcao por interrupcao.
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32_FDCAN_H
#define __STM32_INC_STM32_FDCAN_H

#include <stdbool.h>
#include <stdint.h>

struct stm32_canframe_s
{
  uint32_t id;
  bool     ext;    /* true = 29 bits */
  uint8_t  dlc;    /* 0 a 8 */
  uint8_t  data[8];
};

/* Calcula o registrador NBTP com amostragem em 87,5 % do bit. Devolve -1 se o
 * clock nao permitir a velocidade exata. Nao toca no hardware: e testada no
 * PC (tests/test_fdcan_timing.c). */

int stm32_fdcan_timing(uint32_t clock_hz, uint32_t kbps, uint32_t *nbtp);

/* listen_only: nao transmite nada, nem o ACK. */

int  stm32_fdcan1_init(uint32_t clock_hz, uint32_t kbps, bool listen_only);
bool stm32_fdcan1_receive(struct stm32_canframe_s *frame);
bool stm32_fdcan1_send(const struct stm32_canframe_s *frame);

/* Se o controlador entrou em bus-off, pede a volta e devolve true. */

bool     stm32_fdcan1_recover(void);
uint32_t stm32_fdcan1_lost(void); /* quadros perdidos por buffer cheio */

#endif /* __STM32_INC_STM32_FDCAN_H */
