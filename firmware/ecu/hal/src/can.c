/****************************************************************************
 * hal/src/can.c
 *
 *   Barramento CAN, sem expor o driver a aplicacao.
 *
 ****************************************************************************/

#include "board.h"
#include "can.h"
#include "stm32_fdcan.h"

int canBegin(uint32_t kbps, bool listen_only)
{
  return stm32_fdcan1_init(BOARD_SYSCLK_HZ, kbps, listen_only);
}

bool canRead(struct can_msg_s *msg)
{
  struct stm32_canframe_s f;
  int i;

  if (!stm32_fdcan1_receive(&f))
    {
      return false;
    }

  msg->id = f.id;
  msg->ext = f.ext;
  msg->dlc = f.dlc;
  for (i = 0; i < 8; i++)
    {
      msg->data[i] = f.data[i];
    }

  return true;
}

bool canWrite(uint32_t id, uint8_t dlc, const uint8_t *data)
{
  struct stm32_canframe_s f;
  int i;

  if (dlc > 8)
    {
      return false;
    }

  f.id = id;
  f.ext = false;
  f.dlc = dlc;
  for (i = 0; i < dlc; i++)
    {
      f.data[i] = data[i];
    }

  return stm32_fdcan1_send(&f);
}

bool canRecover(void)
{
  return stm32_fdcan1_recover();
}

uint32_t canLost(void)
{
  return stm32_fdcan1_lost();
}
