/****************************************************************************
 * armv7m/inc/armv7m_nvic.h
 *
 *   Registradores do nucleo: SysTick e NVIC (PM0214).
 *
 ****************************************************************************/

#ifndef __ARMV7M_INC_ARMV7M_NVIC_H
#define __ARMV7M_INC_ARMV7M_NVIC_H

#define ARMV7M_SYSTICK_BASE         0xe000e010

#define ARMV7M_SYSTICK_CTRL_OFFSET  0x0000 /* Controle e estado */
#define ARMV7M_SYSTICK_LOAD_OFFSET  0x0004 /* Valor de recarga (24 bits) */
#define ARMV7M_SYSTICK_VAL_OFFSET   0x0008 /* Valor atual; escrever zera */
#define ARMV7M_SYSTICK_CALIB_OFFSET 0x000c /* Calibracao (so leitura) */

#define ARMV7M_SYSTICK_CTRL  (ARMV7M_SYSTICK_BASE + ARMV7M_SYSTICK_CTRL_OFFSET)
#define ARMV7M_SYSTICK_LOAD  (ARMV7M_SYSTICK_BASE + ARMV7M_SYSTICK_LOAD_OFFSET)
#define ARMV7M_SYSTICK_VAL   (ARMV7M_SYSTICK_BASE + ARMV7M_SYSTICK_VAL_OFFSET)
#define ARMV7M_SYSTICK_CALIB (ARMV7M_SYSTICK_BASE + ARMV7M_SYSTICK_CALIB_OFFSET)

#define SYSTICK_CTRL_ENABLE    (1 << 0)  /* Liga o contador */
#define SYSTICK_CTRL_TICKINT   (1 << 1)  /* Gera a excecao ao chegar a zero */
#define SYSTICK_CTRL_CLKSOURCE (1 << 2)  /* 1 = clock do processador */
#define SYSTICK_CTRL_COUNTFLAG (1 << 16) /* Chegou a zero; ler limpa */

#define SYSTICK_LOAD_MASK      0x00ffffff

/* NVIC: um bit por interrupcao, 32 por registrador. Escrever 1 habilita. */

#define ARMV7M_NVIC_ISER(n)      (0xe000e100 + 4 * ((n) / 32))
#define ARMV7M_NVIC_ISER_BIT(n)  (1u << ((n) % 32))

#endif /* __ARMV7M_INC_ARMV7M_NVIC_H */
