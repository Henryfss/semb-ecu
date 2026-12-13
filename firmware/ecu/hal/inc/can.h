/****************************************************************************
 * hal/inc/can.h
 *
 *   Barramento CAN, sem expor o driver a aplicacao.
 *
 ****************************************************************************/

#ifndef __HAL_INC_CAN_H
#define __HAL_INC_CAN_H

#include <stdbool.h>
#include <stdint.h>

struct can_msg_s
{
  uint32_t id;
  bool     ext;    /* true = ID de 29 bits */
  uint8_t  dlc;    /* 0 a 8 */
  uint8_t  data[8];
};

int      canBegin(uint32_t kbps, bool listen_only); /* -1 = velocidade invalida */
bool     canRead(struct can_msg_s *msg);            /* false = nada novo */
bool     canWrite(uint32_t id, uint8_t dlc, const uint8_t *data); /* 11 bits */
bool     canRecover(void); /* true = estava em bus-off; tenta voltar */
uint32_t canLost(void);    /* quadros perdidos por falta de espaco */

#endif /* __HAL_INC_CAN_H */
