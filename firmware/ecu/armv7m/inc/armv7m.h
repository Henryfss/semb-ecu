/****************************************************************************
 * armv7m/inc/armv7m.h
 *
 *   Header "guarda-chuva" da camada armv7m: codigo comum a todo Cortex-M3,
 *   M4 e M7. E a interface publica desta camada para as camadas de cima
 *   (stm32/, hal/).
 *
 ****************************************************************************/

#ifndef __ARMV7M_INC_ARMV7M_H
#define __ARMV7M_INC_ARMV7M_H

/* Regras deste header (para ele nao virar um deposito):
 *
 *   1. Contem apenas as primitivas de acesso a registradores e (nos labs
 *      seguintes) os includes dos headers de registradores do nucleo.
 *      Nenhuma API de driver: quem precisar do SysTick inclui
 *      armv7m_systick.h explicitamente.
 *   2. NUNCA inclui nada das camadas de cima (stm32, bsp, hal, app). A
 *      dependencia vai sempre de cima para baixo. Para conferir:
 *
 *        grep -rnE '#include "(stm32|bsp|hal|app)' armv7m/
 *
 *      O comando deve imprimir nada.
 *   3. So macros e funcoes "static inline". Funcoes com corpo ficam em .c.
 *   4. Precisa compilar no PC (gcc nativo), para poder testar a logica sem
 *      a placa. Trechos com assembly ARM devem ficar sob "#ifdef __arm__".
 */

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

#include "armv7m_nvic.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Acesso a registradores mapeados em memoria.
 *
 * Um registrador de periferico e um endereco fixo. Para le-lo ou escreve-lo
 * em C, converte-se o endereco em um ponteiro e usa-se o operador *.
 *
 *   volatile   obrigatorio. Diz ao compilador que o valor pode mudar "por
 *              fora" do programa (o hardware escreve nele) e que ler ou
 *              escrever tem efeito colateral. Sem volatile, com -O2 o
 *              compilador pode apagar a escrita ou reaproveitar uma leitura
 *              antiga, e o acesso ao registrador simplesmente some.
 *   (a)        o endereco entre parenteses, para a macro funcionar com
 *              qualquer expressao (por exemplo BASE + OFFSET).
 *   (v)        idem para o valor escrito.
 *   (...)      toda a expressao entre parenteses, para a macro poder ser
 *              usada dentro de outras expressoes sem erro de precedencia.
 */

#define getreg32(a)      (*(volatile uint32_t *)(a))
#define putreg32(v,a)    (*(volatile uint32_t *)(a) = (v))

/* Acesso de 8 bits: o registrador de dados do SPI do STM32G4 transmite UM
 * byte se o acesso for de 8 bits e DOIS se for de 16 ou 32. */

#define getreg8(a)       (*(volatile uint8_t *)(a))
#define putreg8(v,a)     (*(volatile uint8_t *)(a) = (v))

/****************************************************************************
 * Inline Functions
 ****************************************************************************/

/****************************************************************************
 * Name: modifyreg32
 *
 * Description:
 *   Le o registrador, zera os bits em "clearbits", liga os bits em
 *   "setbits" e escreve de volta (leitura-modificacao-escrita).
 *
 *   E uma funcao e nao uma macro para que os argumentos sejam avaliados UMA
 *   so vez. Como macro, um argumento como &regs[i++] seria avaliado duas
 *   vezes (na leitura e na escrita) e acessaria registradores diferentes.
 *
 * Atencao:
 *   A leitura-modificacao-escrita NAO e atomica. Se uma interrupcao
 *   modificar o MESMO registrador entre a leitura e a escrita, a alteracao
 *   da interrupcao e perdida. Para registradores compartilhados com
 *   interrupcoes, prefira registradores de "set/reset" (como o BSRR do
 *   GPIO) ou proteja a sequencia desabilitando interrupcoes.
 *
 ****************************************************************************/

static inline void modifyreg32(uintptr_t addr, uint32_t clearbits,
                               uint32_t setbits)
{
  uint32_t regval;

  regval  = getreg32(addr);
  regval &= ~clearbits;
  regval |= setbits;
  putreg32(regval, addr);
}

#endif /* __ARMV7M_INC_ARMV7M_H */
