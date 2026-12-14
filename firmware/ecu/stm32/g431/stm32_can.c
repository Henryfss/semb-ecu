/****************************************************************************
 * stm32/g431/stm32_can.c
 *
 *   Driver do FDCAN1 em CAN classico, com recepcao por interrupcao.
 *
 ****************************************************************************/

#include "armv7m.h"
#include "stm32_can.h"
#include "stm32_rcc.h"
#include "stm32g431_rcc.h"
#include "stm32g431_fdcan.h"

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

void fdcan1_it0_handler(void)
{
  putreg32(FDCAN_IR_RF0N, STM32_FDCAN1_IR); /* escrever 1 limpa o aviso */

  while ((getreg32(STM32_FDCAN1_RXF0S) & FDCAN_RXF0S_F0FL_MASK) != 0)
    {
      uint32_t i = (getreg32(STM32_FDCAN1_RXF0S) & FDCAN_RXF0S_F0GI_MASK)
                   >> FDCAN_RXF0S_F0GI_SHIFT;

      if (g_head - g_tail >= RING_SIZE)
        {
          g_lost++;
        }
      else
        {
          volatile struct stm32_canframe_s *f = &g_ring[g_head % RING_SIZE];
          uint32_t w0 = getreg32(FDCAN_RXF0(i));
          uint32_t w1 = getreg32(FDCAN_RXF0(i) + 4);
          uint32_t lo = getreg32(FDCAN_RXF0(i) + 8);
          uint32_t hi = getreg32(FDCAN_RXF0(i) + 12);
          uint32_t dlc = (w1 >> FDCAN_W1_DLC_SHIFT) & 0xf;
          int k;

          f->ext = (w0 & FDCAN_W0_XTD) != 0;
          f->id = f->ext ? w0 & 0x1fffffff : (w0 >> FDCAN_W0_STD_SHIFT) & 0x7ff;
          f->dlc = dlc > 8 ? 8 : dlc;
          for (k = 0; k < 4; k++)
            {
              f->data[k] = lo >> (8 * k);
              f->data[k + 4] = hi >> (8 * k);
            }

          g_head++; /* por ultimo: so agora o quadro esta completo */
        }

      putreg32(i, STM32_FDCAN1_RXF0A);
    }
}

int stm32_can_init(uint32_t clock_hz, uint32_t kbps, bool listen_only)
{
  uint32_t nbtp;
  uint32_t a;

  if (stm32_can_timing(clock_hz, kbps, &nbtp) < 0)
    {
      return -1;
    }

  modifyreg32(STM32_RCC_CCIPR, RCC_CCIPR_FDCANSEL_MASK,
              RCC_CCIPR_FDCANSEL_PCLK1);
  stm32_rcc_enable(STM32_RCC_APB1ENR1, RCC_APB1ENR1_FDCANEN);

  modifyreg32(STM32_FDCAN1_CCCR, 0, FDCAN_CCCR_INIT);
  while ((getreg32(STM32_FDCAN1_CCCR) & FDCAN_CCCR_INIT) == 0)
    {
    }

  modifyreg32(STM32_FDCAN1_CCCR, 0, FDCAN_CCCR_CCE);
  for (a = 0; a < FDCAN_RAM_SIZE; a += 4)
    {
      putreg32(0, STM32_FDCAN1_RAM_BASE + a);
    }

  putreg32(nbtp, STM32_FDCAN1_NBTP);
  putreg32(0, STM32_FDCAN1_RXGFC); /* sem filtro: tudo vai para a FIFO 0 */
  if (listen_only)
    {
      modifyreg32(STM32_FDCAN1_CCCR, 0, FDCAN_CCCR_MON);
    }

  /* Interrupcao a cada quadro: no FDCAN e depois no NVIC */

  putreg32(FDCAN_IR_RF0N, STM32_FDCAN1_IE);
  putreg32(FDCAN_ILE_EINT0, STM32_FDCAN1_ILE);
  putreg32(ARMV7M_NVIC_ISER_BIT(STM32_IRQ_FDCAN1_IT0),
           ARMV7M_NVIC_ISER(STM32_IRQ_FDCAN1_IT0));

  /* Entra no barramento assim que vir 11 bits recessivos */

  modifyreg32(STM32_FDCAN1_CCCR, FDCAN_CCCR_INIT, 0);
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
  uint32_t status = getreg32(STM32_FDCAN1_TXFQS);
  uint32_t w[2] = { 0, 0 };
  uint32_t i;
  int k;

  if ((getreg32(STM32_FDCAN1_CCCR) & FDCAN_CCCR_MON) != 0 ||
      (status & FDCAN_TXFQS_TFQF) != 0 || frame->dlc > 8)
    {
      return false;
    }

  for (k = 0; k < frame->dlc; k++)
    {
      w[k / 4] |= (uint32_t)frame->data[k] << (8 * (k % 4));
    }

  i = (status & FDCAN_TXFQS_TFQPI_MASK) >> FDCAN_TXFQS_TFQPI_SHIFT;
  putreg32(frame->ext ? FDCAN_W0_XTD | (frame->id & 0x1fffffff)
                      : (frame->id & 0x7ff) << FDCAN_W0_STD_SHIFT,
           FDCAN_TXB(i));
  putreg32((uint32_t)frame->dlc << FDCAN_W1_DLC_SHIFT, FDCAN_TXB(i) + 4);
  putreg32(w[0], FDCAN_TXB(i) + 8);
  putreg32(w[1], FDCAN_TXB(i) + 12);
  putreg32(1u << i, STM32_FDCAN1_TXBAR);
  return true;
}

bool stm32_can_recover(void)
{
  if ((getreg32(STM32_FDCAN1_PSR) & FDCAN_PSR_BO) == 0)
    {
      return false;
    }

  /* Em bus-off o hardware liga INIT sozinho; desligar comeca a volta */

  modifyreg32(STM32_FDCAN1_CCCR, FDCAN_CCCR_INIT, 0);
  return true;
}

uint32_t stm32_can_lost(void)
{
  return g_lost;
}
