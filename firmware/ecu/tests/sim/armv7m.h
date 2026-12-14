/****************************************************************************
 * tests/sim/armv7m.h
 *
 *   Substitui armv7m/inc/armv7m.h no simulador: cada acesso a registrador vira
 *   uma chamada ao chip falso de sim_bluepill.c. Os drivers nao percebem.
 *
 ****************************************************************************/

#ifndef __TESTS_SIM_ARMV7M_H
#define __TESTS_SIM_ARMV7M_H

#include <stdint.h>

#include "armv7m_nvic.h"

uint32_t sim_read(uint32_t addr);
void     sim_write(uint32_t addr, uint32_t value);

#define getreg32(a)    sim_read(a)
#define putreg32(v,a)  sim_write((a), (v))

static inline void modifyreg32(uint32_t addr, uint32_t clearbits,
                               uint32_t setbits)
{
  putreg32((getreg32(addr) & ~clearbits) | setbits, addr);
}

#endif /* __TESTS_SIM_ARMV7M_H */
