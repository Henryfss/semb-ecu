/****************************************************************************
 * stm32/inc/stm32_can.h
 *
 *   Interface do CAN, igual para os dois chips. O driver de cada um fica em
 *   stm32/g431 (FDCAN) e stm32/f103 (bxCAN).
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32_CAN_H
#define __STM32_INC_STM32_CAN_H

#include <stdbool.h>
#include <stdint.h>

struct stm32_canframe_s
{
  uint32_t id;
  bool     ext;    /* true = 29 bits */
  uint8_t  dlc;    /* 0 a 8 */
  uint8_t  data[8];
};

/* Calcula o registrador de tempo de bit (NBTP no G431, BTR no F103) com amostragem em 87,5 % do bit. Devolve -1 se o
 * clock nao permitir a velocidade exata. Nao toca no hardware: e testada no
 * PC (tests/test_can_timing.c). */

int stm32_can_timing(uint32_t clock_hz, uint32_t kbps, uint32_t *reg);

/* listen_only: nao transmite nada, nem o ACK. */

int  stm32_can_init(uint32_t clock_hz, uint32_t kbps, bool listen_only);
bool stm32_can_receive(struct stm32_canframe_s *frame);
bool stm32_can_send(const struct stm32_canframe_s *frame);

/* Se o controlador entrou em bus-off, pede a volta e devolve true. */

bool     stm32_can_recover(void);
uint32_t stm32_can_lost(void); /* quadros perdidos por buffer cheio */

#endif /* __STM32_INC_STM32_CAN_H */
