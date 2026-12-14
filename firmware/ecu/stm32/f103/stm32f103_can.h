/****************************************************************************
 * stm32/f103/stm32f103_can.h
 *
 *   Registradores do bxCAN, o controlador CAN do STM32F103 (RM0008).
 *
 ****************************************************************************/

#ifndef __STM32_F103_STM32F103_CAN_H
#define __STM32_F103_STM32F103_CAN_H

#include "stm32f103_memmap.h"

#define STM32_CAN1_MCR     (STM32_CAN1_BASE + 0x0000) /* Controle */
#define STM32_CAN1_MSR     (STM32_CAN1_BASE + 0x0004) /* Estado */
#define STM32_CAN1_TSR     (STM32_CAN1_BASE + 0x0008) /* Envio */
#define STM32_CAN1_RF0R    (STM32_CAN1_BASE + 0x000c) /* FIFO 0 */
#define STM32_CAN1_IER     (STM32_CAN1_BASE + 0x0014) /* Interrupcoes */
#define STM32_CAN1_ESR     (STM32_CAN1_BASE + 0x0018) /* Erros */
#define STM32_CAN1_BTR     (STM32_CAN1_BASE + 0x001c) /* Tempo de bit */

/* Caixas: 3 de envio e a saida da FIFO 0. Todas com 4 palavras:
 * identificador, tamanho, bytes 0 a 3 e bytes 4 a 7. */

#define STM32_CAN1_TX(i)   (STM32_CAN1_BASE + 0x0180 + (i) * 0x10)
#define STM32_CAN1_RX0     (STM32_CAN1_BASE + 0x01b0)

/* Filtros: sem nenhum filtro ativo, o bxCAN DESCARTA tudo */

#define STM32_CAN1_FMR     (STM32_CAN1_BASE + 0x0200)
#define STM32_CAN1_FM1R    (STM32_CAN1_BASE + 0x0204) /* 0 = mascara */
#define STM32_CAN1_FS1R    (STM32_CAN1_BASE + 0x020c) /* 1 = 32 bits */
#define STM32_CAN1_FFA1R   (STM32_CAN1_BASE + 0x0214) /* 0 = FIFO 0 */
#define STM32_CAN1_FA1R    (STM32_CAN1_BASE + 0x021c) /* 1 = ativo */
#define STM32_CAN1_F0R1    (STM32_CAN1_BASE + 0x0240) /* Identificador */
#define STM32_CAN1_F0R2    (STM32_CAN1_BASE + 0x0244) /* Mascara */

#define CAN_MCR_INRQ       (1u << 0)  /* Pede o modo de configuracao */
#define CAN_MCR_SLEEP      (1u << 1)  /* Vem ligado do reset */
#define CAN_MCR_TXFP       (1u << 2)  /* Envia na ordem dos pedidos */
#define CAN_MSR_INAK       (1u << 0)  /* Em configuracao */
#define CAN_TSR_CODE_SHIFT 24         /* Proxima caixa livre */
#define CAN_TSR_CODE_MASK  (3u << 24)
#define CAN_TSR_TME_MASK   (7u << 26) /* Caixas vazias */
#define CAN_RF0R_FMP_MASK  (3u << 0)  /* Quadros na FIFO */
#define CAN_RF0R_FOVR      (1u << 4)  /* FIFO transbordou */
#define CAN_RF0R_RFOM      (1u << 5)  /* Ja li: libera a posicao */
#define CAN_IER_FMPIE0     (1u << 1)  /* Avisa quando chega quadro */
#define CAN_ESR_BOFF       (1u << 2)  /* Bus-off */
#define CAN_FMR_FINIT      (1u << 0)  /* Libera a mudanca dos filtros */

#define CAN_BTR_BRP_SHIFT  0
#define CAN_BTR_TS1_SHIFT  16
#define CAN_BTR_TS2_SHIFT  20
#define CAN_BTR_SJW_SHIFT  24
#define CAN_BTR_SILM       (1u << 31) /* So escuta, nem ACK da */

#define CAN_IR_TXRQ        (1u << 0)  /* Pede o envio */
#define CAN_IR_IDE         (1u << 2)  /* ID de 29 bits */
#define CAN_IR_EXT_SHIFT   3
#define CAN_IR_STD_SHIFT   21

#endif /* __STM32_F103_STM32F103_CAN_H */
