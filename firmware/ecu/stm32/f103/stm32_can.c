/****************************************************************************
 * stm32/f103/stm32_can.c
 *
 *   Driver do bxCAN (CAN1), com recepcao por interrupcao.
 *
 ****************************************************************************/

#include "armv7m.h"
#include "stm32_can.h"
#include "stm32_rcc.h"
#include "stm32f103_can.h"
#include "stm32f103_rcc.h"

/* Buffer circular entre a interrupcao (escreve, avanca g_head) e o programa
 * principal (le, avanca g_tail). A FIFO do hardware guarda so 3 quadros, e uma
 * escrita no cartao SD pode prender o loop por dezenas de ms. Cada indice tem
 * um unico dono, por isso nao e preciso desligar interrupcoes. */

#define RING_SIZE 128 /* potencia de 2 */

static volatile struct stm32_canframe_s g_ring[RING_SIZE];
static volatile uint32_t g_head;
static volatile uint32_t g_tail;
static volatile uint32_t g_lost;

/* Nome usado na tabela de vetores de startup.c */

void can1_rx0_handler(void)
{
  if ((getreg32(STM32_CAN1_RF0R) & CAN_RF0R_FOVR) != 0)
    {
      g_lost++;
      putreg32(CAN_RF0R_FOVR, STM32_CAN1_RF0R); /* escrever 1 limpa */
    }

  while ((getreg32(STM32_CAN1_RF0R) & CAN_RF0R_FMP_MASK) != 0)
    {
      if (g_head - g_tail >= RING_SIZE)
        {
          g_lost++;
        }
      else
        {
          volatile struct stm32_canframe_s *f = &g_ring[g_head % RING_SIZE];
          uint32_t ir = getreg32(STM32_CAN1_RX0);
          uint32_t dlc = getreg32(STM32_CAN1_RX0 + 4) & 0xf;
          uint32_t lo = getreg32(STM32_CAN1_RX0 + 8);
          uint32_t hi = getreg32(STM32_CAN1_RX0 + 12);
          int k;

          f->ext = (ir & CAN_IR_IDE) != 0;
          f->id = f->ext ? ir >> CAN_IR_EXT_SHIFT : ir >> CAN_IR_STD_SHIFT;
          f->dlc = dlc > 8 ? 8 : dlc;
          for (k = 0; k < 4; k++)
            {
              f->data[k] = lo >> (8 * k);
              f->data[k + 4] = hi >> (8 * k);
            }

          g_head++; /* por ultimo: so agora o quadro esta completo */
        }

      /* Libera a posicao e espera a FIFO andar antes de olhar o proximo */

      putreg32(CAN_RF0R_RFOM, STM32_CAN1_RF0R);
      while ((getreg32(STM32_CAN1_RF0R) & CAN_RF0R_RFOM) != 0)
        {
        }
    }
}

/* Entra no modo de configuracao, fora do barramento */

static void enter_init(void)
{
  modifyreg32(STM32_CAN1_MCR, CAN_MCR_SLEEP, CAN_MCR_INRQ);
  while ((getreg32(STM32_CAN1_MSR) & CAN_MSR_INAK) == 0)
    {
    }
}

int stm32_can_init(uint32_t clock_hz, uint32_t kbps, bool listen_only)
{
  uint32_t btr;

  if (stm32_can_timing(clock_hz, kbps, &btr) < 0)
    {
      return -1;
    }

  stm32_rcc_enable(STM32_RCC_APB1ENR, RCC_APB1ENR_CAN1EN);
  enter_init();
  modifyreg32(STM32_CAN1_MCR, 0, CAN_MCR_TXFP);
  putreg32(btr | (listen_only ? CAN_BTR_SILM : 0), STM32_CAN1_BTR);

  /* Filtro 0 com mascara zero: nenhum bit e comparado, entao passa tudo */

  modifyreg32(STM32_CAN1_FMR, 0, CAN_FMR_FINIT);
  modifyreg32(STM32_CAN1_FM1R, 1, 0);
  modifyreg32(STM32_CAN1_FS1R, 0, 1);
  modifyreg32(STM32_CAN1_FFA1R, 1, 0);
  putreg32(0, STM32_CAN1_F0R1);
  putreg32(0, STM32_CAN1_F0R2);
  modifyreg32(STM32_CAN1_FA1R, 0, 1);
  modifyreg32(STM32_CAN1_FMR, CAN_FMR_FINIT, 0);

  /* Interrupcao a cada quadro: no CAN e depois no NVIC */

  putreg32(CAN_IER_FMPIE0, STM32_CAN1_IER);
  putreg32(ARMV7M_NVIC_ISER_BIT(STM32_IRQ_CAN1_RX0),
           ARMV7M_NVIC_ISER(STM32_IRQ_CAN1_RX0));

  /* Entra no barramento assim que vir 11 bits recessivos */

  modifyreg32(STM32_CAN1_MCR, CAN_MCR_INRQ, 0);
  return 0;
}

bool stm32_can_receive(struct stm32_canframe_s *frame)
{
  if (g_head == g_tail)
    {
      return false;
    }

  *frame = g_ring[g_tail % RING_SIZE];
  g_tail++;
  return true;
}

bool stm32_can_send(const struct stm32_canframe_s *frame)
{
  uint32_t status = getreg32(STM32_CAN1_TSR);
  uint32_t w[2] = { 0, 0 };
  uint32_t box;
  int k;

  if ((getreg32(STM32_CAN1_BTR) & CAN_BTR_SILM) != 0 ||
      (status & CAN_TSR_TME_MASK) == 0 || frame->dlc > 8)
    {
      return false;
    }

  for (k = 0; k < frame->dlc; k++)
    {
      w[k / 4] |= (uint32_t)frame->data[k] << (8 * (k % 4));
    }

  box = STM32_CAN1_TX((status & CAN_TSR_CODE_MASK) >> CAN_TSR_CODE_SHIFT);
  putreg32(frame->dlc, box + 4);
  putreg32(w[0], box + 8);
  putreg32(w[1], box + 12);

  /* O identificador vai por ultimo, junto com o pedido de envio */

  putreg32((frame->ext ? (frame->id & 0x1fffffff) << CAN_IR_EXT_SHIFT |
                         CAN_IR_IDE
                       : (frame->id & 0x7ff) << CAN_IR_STD_SHIFT) |
           CAN_IR_TXRQ, box);
  return true;
}

bool stm32_can_recover(void)
{
  if ((getreg32(STM32_CAN1_ESR) & CAN_ESR_BOFF) == 0)
    {
      return false;
    }

  /* Para sair do bus-off, o bxCAN pede para entrar e sair da configuracao */

  enter_init();
  modifyreg32(STM32_CAN1_MCR, CAN_MCR_INRQ, 0);
  return true;
}

uint32_t stm32_can_lost(void)
{
  return g_lost;
}
