/****************************************************************************
 * tests/test_regops.c
 *
 *   Teste no PC (gcc nativo) das primitivas de acesso a registradores de
 *   armv7m.h. No PC nao existe periferico: o "registrador" e uma variavel
 *   comum, e o que se testa e a LOGICA (mascara, deslocamento, avaliacao
 *   unica de argumentos).
 *
 *   Rode com:  make test
 *
 ****************************************************************************/

#include <assert.h>
#include <stdint.h>
#include <stdio.h>

#include "armv7m.h"

int main(void)
{
  volatile uint32_t reg = 0;
  uintptr_t addr = (uintptr_t)&reg;

  /* putreg32 e getreg32 */

  putreg32(0x12345678, addr);
  assert(getreg32(addr) == 0x12345678);

  /* modifyreg32 zera os bits de "clearbits" e liga os de "setbits" */

  modifyreg32(addr, 0x000000ff, 0x00000055);
  assert(reg == 0x12345655);

  /* bits em setbits que tambem estao em clearbits: o set vence */

  modifyreg32(addr, 0x0000ff00, 0x00000100);
  assert(reg == 0x12340155);

  /* clearbits = 0 so liga; setbits = 0 so desliga */

  modifyreg32(addr, 0, 0x80000000);
  assert(reg == 0x92340155);
  modifyreg32(addr, 0xf0000000, 0);
  assert(reg == 0x02340155);

  /* O argumento de endereco deve ser avaliado UMA vez. Se modifyreg32 fosse
   * uma macro que usasse "addr" na leitura e na escrita, o i++ rodaria duas
   * vezes e a escrita iria para o registrador errado. */

  volatile uint32_t regs[2] = { 0xff, 0xff };
  uint32_t i = 0;

  modifyreg32((uintptr_t)&regs[i++], 0x0f, 0x01);
  assert(i == 1);
  assert(regs[0] == 0xf1);
  assert(regs[1] == 0xff);

  printf("test_regops: OK\n");
  return 0;
}
