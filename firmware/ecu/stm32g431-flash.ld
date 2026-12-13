/*****************************************************************************
 * stm32g431-flash.ld - linker script do firmware (STM32G431, Cortex-M4)
 *
 * O linker script diz ao linker ONDE cada pedaco do programa vai ficar na
 * memoria do microcontrolador. Sem ele, o linker nao sabe que a FLASH esta
 * em 0x08000000 e a SRAM em 0x20000000.
 *
 * Mapa de memoria resultante:
 *
 *   FLASH (nao volatil, 128K)            SRAM (volatil, 22K)
 *   0x08000000 +----------------+       0x20000000 +----------------+
 *              | .isr_vectors   |                  | .data          |
 *              | .text (codigo) |                  | .bss           |
 *              | .rodata        |                  |       |        |
 *   _la_data ->| copia de .data |                  |       v        |
 *              +----------------+                  |  (pilha cresce |
 *   0x08020000   (fim da FLASH)                    |   para baixo)  |
 *                                                  |       ^        |
 *                                       0x20005800 +----------------+
 *                                                    _estack (topo da pilha)
 *
 * Duas ideias centrais:
 *
 *   VMA (Virtual Memory Address): onde a secao ESTA quando o programa roda.
 *   LMA (Load Memory Address):    onde a secao e GRAVADA no arquivo/FLASH.
 *
 *   Para .text e .rodata, VMA = LMA (rodam direto da FLASH).
 *   Para .data, VMA esta na SRAM mas LMA esta na FLASH: variaveis
 *   inicializadas precisam sobreviver ao desligamento (FLASH), mas so podem
 *   ser alteradas em tempo de execucao na SRAM. Por isso o reset_handler
 *   (startup.c) COPIA .data da FLASH para a SRAM antes de chamar main().
 *
 * Decisoes de projeto deste script (e o porque de cada uma):
 *
 *   - Nomes de secao com wildcard (*(.text*), *(.data*)...). Com
 *     -ffunction-sections/-fdata-sections o compilador cria uma secao por
 *     funcao e por variavel (.text.loop, .data.g_x). Sem o wildcard elas
 *     viram "secoes orfas", posicionadas por heuristica e FORA dos limites
 *     _sdata.._edata: o link passa, mas o .data nao e copiado.
 *   - _la_data = LOADADDR(.data): o linker informa o endereco de carga real
 *     do .data, em vez de supor que ele vem logo apos o .text.
 *   - _estack calculado a partir de MEMORY: o startup.c usa este simbolo
 *     e nao repete o tamanho da SRAM.
 *   - ASSERT de pilha minima: o linker NAO protege a pilha. Sem a
 *     verificacao, variaveis globais grandes poderiam deixar quase nada
 *     para a pilha, e o estouro seria silencioso.
 *   - .isr_vectors, .text e .rodata em secoes de saida separadas, cada uma
 *     com suas permissoes (a tabela de vetores e so de leitura).
 *****************************************************************************/

/* Primeira instrucao do programa, segundo o arquivo ELF. O hardware NAO usa
 * este valor: a CPU le o endereco de reset da tabela de vetores (segunda
 * palavra da FLASH). ENTRY serve ao depurador/gdb e a outras ferramentas.
 * (O valor gravado no ELF tem o bit 0 = 1, que indica modo Thumb.) */

ENTRY(reset_handler)

/*****************************************************************************
 * MEMORY - regioes fisicas de memoria do chip
 *
 * Atributos entre parenteses: r = leitura, w = escrita, x = execucao.
 *
 * Valores do STM32G431KB (NUCLEO-G431KB). SRAM: 16K (SRAM1) + 6K (SRAM2),
 * contiguas. Os 10K de CCM SRAM nao sao usados.
 *****************************************************************************/

MEMORY
{
  FLASH(rx): ORIGIN = 0x08000000, LENGTH = 128K
  SRAM(rwx): ORIGIN = 0x20000000, LENGTH = 22K
}

/*****************************************************************************
 * Simbolos globais
 *
 * Atribuir a um simbolo fora de qualquer secao cria um valor ABSOLUTO que o
 * codigo C enxerga como "extern uint32_t _estack" (so o ENDERECO do simbolo
 * importa, nunca o seu conteudo).
 *****************************************************************************/

/* Topo da pilha: o primeiro endereco DEPOIS do fim da SRAM. A pilha do
 * Cortex-M cresce para baixo, e o primeiro push grava em _estack - 4. O
 * startup.c grava este valor na primeira palavra da tabela de vetores. */

_estack = ORIGIN(SRAM) + LENGTH(SRAM);

/* Espaco minimo reservado para a pilha, verificado no fim do script. */

_Min_Stack_Size = 0x1000;

/*****************************************************************************
 * SECTIONS - em qual regiao cada secao de entrada vai parar
 *
 * Cada .c vira um .o com secoes de entrada (.text, .data, .bss...). O
 * linker junta as de mesmo tipo em UMA secao de saida e a posiciona.
 *
 * O ponto "." e o contador de posicao: o endereco corrente dentro da
 * regiao. Atribuir a um simbolo dentro da secao (_sdata = .;) exporta esse
 * endereco para o codigo C.
 *****************************************************************************/

SECTIONS
{
  /* Tabela de vetores. PRECISA estar no inicio da FLASH: ao ligar, a CPU le
   * o valor inicial do SP em 0x08000000 e o endereco do reset em
   * 0x08000004. KEEP impede que o linker a descarte numa limpeza de
   * secoes nao referenciadas (--gc-sections), pois ninguem a chama. */

  .isr_vectors :
  {
    KEEP(*(.isr_vectors))
  }> FLASH

  /* Codigo. */

  .text :
  {
    *(.text*)
    . = ALIGN(4);
  }> FLASH

  /* Dados somente-leitura (const, strings). Ficam na FLASH. */

  .rodata :
  {
    *(.rodata*)
    . = ALIGN(4);
  }> FLASH

  /* Endereco, na FLASH, onde fica a copia inicial de .data (LMA). O
   * reset_handler le dos bytes a partir daqui. */

  _la_data = LOADADDR(.data);

  /* .data: variaveis globais/estaticas com valor inicial (int x = 5;).
   *   > SRAM      VMA na SRAM: e la que o programa as le e escreve.
   *   AT> FLASH   LMA na FLASH: e la que o valor inicial e gravado.
   * _sdata e _edata delimitam a regiao NA SRAM; o reset_handler copia
   * (_edata - _sdata) bytes de _la_data para _sdata. */

  .data :
  {
    . = ALIGN(4);
    _sdata = .;

    *(.data*)
    . = ALIGN(4);

    _edata = .;
  }> SRAM AT> FLASH

  /* .bss: variaveis globais/estaticas sem valor inicial (ou = 0). Nao
   * ocupam espaco na FLASH (a secao e NOBITS): o reset_handler apenas zera
   * a regiao _sbss .. _ebss na SRAM. *(COMMON) recolhe globais sem
   * inicializador que compiladores mais antigos (-fcommon) emitem. */

  .bss :
  {
    . = ALIGN(4);
    _sbss = .;

    *(.bss*)
    *(COMMON)
    . = ALIGN(4);

    _ebss = .;
  }>SRAM

  /* O link FALHA se .data + .bss deixarem menos que _Min_Stack_Size entre
   * _ebss e o topo da SRAM. */

  ASSERT((_ebss + _Min_Stack_Size) <= _estack,
         "Sem espaco para a pilha na SRAM (minimo 4 KB)")
}
