/****************************************************************************
 * stm32/g431/stm32g431_fdcan.h
 *
 *   Registradores do FDCAN1 do STM32G431 e layout da RAM de mensagens.
 *
 ****************************************************************************/

#ifndef __STM32_INC_STM32G431_FDCAN_H
#define __STM32_INC_STM32G431_FDCAN_H

#include "stm32g431_memmap.h"

#define STM32_FDCAN1_CCCR   (STM32_FDCAN1_BASE + 0x0018) /* Controle */
#define STM32_FDCAN1_NBTP   (STM32_FDCAN1_BASE + 0x001c) /* Tempo de bit */
#define STM32_FDCAN1_PSR    (STM32_FDCAN1_BASE + 0x0044) /* Estado */
#define STM32_FDCAN1_IR     (STM32_FDCAN1_BASE + 0x0050) /* Interrupcoes */
#define STM32_FDCAN1_IE     (STM32_FDCAN1_BASE + 0x0054) /* ... habilitadas */
#define STM32_FDCAN1_ILE    (STM32_FDCAN1_BASE + 0x005c) /* ... linhas */
#define STM32_FDCAN1_RXGFC  (STM32_FDCAN1_BASE + 0x0080) /* Filtro global */
#define STM32_FDCAN1_RXF0S  (STM32_FDCAN1_BASE + 0x0090) /* FIFO 0: estado */
#define STM32_FDCAN1_RXF0A  (STM32_FDCAN1_BASE + 0x0094) /* FIFO 0: ja li */
#define STM32_FDCAN1_TXFQS  (STM32_FDCAN1_BASE + 0x00c4) /* Fila de envio */
#define STM32_FDCAN1_TXBAR  (STM32_FDCAN1_BASE + 0x00cc) /* Pedir envio */

#define FDCAN_CCCR_INIT     (1u << 0) /* 1 = fora do barramento */
#define FDCAN_CCCR_CCE      (1u << 1) /* Libera a configuracao */
#define FDCAN_CCCR_MON      (1u << 5) /* So escuta, nem ACK da */
#define FDCAN_PSR_BO        (1u << 7) /* Bus-off */
#define FDCAN_IR_RF0N       (1u << 0) /* Chegou quadro na FIFO 0 */
#define FDCAN_ILE_EINT0     (1u << 0)

#define FDCAN_NBTP_NTSEG2_SHIFT 0
#define FDCAN_NBTP_NTSEG1_SHIFT 8
#define FDCAN_NBTP_NBRP_SHIFT   16
#define FDCAN_NBTP_NSJW_SHIFT   25

#define FDCAN_RXF0S_F0FL_MASK   0xfu       /* Quadros na FIFO */
#define FDCAN_RXF0S_F0GI_SHIFT  8          /* Posicao do mais antigo */
#define FDCAN_RXF0S_F0GI_MASK   (3u << 8)
#define FDCAN_TXFQS_TFQPI_SHIFT 16         /* Proxima posicao livre */
#define FDCAN_TXFQS_TFQPI_MASK  (3u << 16)
#define FDCAN_TXFQS_TFQF        (1u << 21) /* Fila cheia */

/* RAM de mensagens: layout fixo no G4. Cada quadro ocupa 18 palavras. */

#define FDCAN_RAM_SIZE      0x350
#define FDCAN_ELEMENT_SIZE  72
#define FDCAN_RXF0(i) (STM32_FDCAN1_RAM_BASE + 0x0b0 + (i) * FDCAN_ELEMENT_SIZE)
#define FDCAN_TXB(i)  (STM32_FDCAN1_RAM_BASE + 0x278 + (i) * FDCAN_ELEMENT_SIZE)

#define FDCAN_W0_XTD        (1u << 30) /* ID de 29 bits */
#define FDCAN_W0_STD_SHIFT  18
#define FDCAN_W1_DLC_SHIFT  16

#endif /* __STM32_INC_STM32G431_FDCAN_H */
