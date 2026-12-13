/****************************************************************************
 * armv7m/inc/armv7m_systick.h
 *
 *   Driver do SysTick, o temporizador do nucleo Cortex-M.
 *
 ****************************************************************************/

#ifndef __ARMV7M_INC_ARMV7M_SYSTICK_H
#define __ARMV7M_INC_ARMV7M_SYSTICK_H

#include <stdint.h>

/* Liga o SysTick com um tick a cada "reload" ciclos de clock (2 a 2^24).
 * Devolve 0, ou -1 se o valor nao couber nos 24 bits do LOAD. */

int armv7m_systick_init(uint32_t reload);

/* Ticks desde a inicializacao. Da a volta em 2^32. */

uint32_t armv7m_systick_gettick(void);

#endif /* __ARMV7M_INC_ARMV7M_SYSTICK_H */
