/*****************************************************************************
 * startup.c - codigo de inicializacao do firmware
 *
 * Este e o PRIMEIRO codigo que executa depois do reset, antes de main().
 * Ele so existe porque o linker script (<chip>-flash.ld) organizou a
 * memoria de um jeito especifico, e este arquivo e quem "desfaz" essa
 * organizacao para o programa em C poder funcionar. Os dois arquivos formam
 * um contrato: mudar um sem o outro quebra o firmware, e o compilador nao
 * avisa. Leia os dois juntos.
 *
 * O que acontece ao ligar a placa:
 *
 *   1. A CPU le a palavra em 0x08000000 e a carrega em SP (pilha). Nao e
 *      codigo: e o valor inicial do ponteiro de pilha.
 *   2. A CPU le a palavra em 0x08000004 e a carrega em PC. E o endereco de
 *      reset_handler. Nenhuma instrucao de C foi executada ate aqui.
 *   3. reset_handler copia .data da FLASH para a SRAM, zera .bss e so entao
 *      chama main().
 *
 * (No boot, a FLASH tambem aparece em 0x00000000 por espelhamento; por isso
 * a CPU, que le a tabela de vetores a partir de 0, a encontra em 0x08000000.)
 *
 * Contrato entre startup.c e o linker script:
 *
 *   startup.c                          <chip>-flash.ld
 *   ---------------------------------  ----------------------------------
 *   vectors[] na secao ".isr_vectors"  KEEP(*(.isr_vectors)) e a primeira
 *                                      secao => fica em 0x08000000
 *   &_estack (topo da pilha)           _estack = ORIGIN(SRAM) + LENGTH(SRAM)
 *   reset_handler                      ENTRY(reset_handler)
 *   _sdata, _edata                     simbolos que delimitam .data na SRAM
 *   _la_data                           LOADADDR(.data): onde .data esta na
 *                                      FLASH
 *   _sbss, _ebss                       simbolos que delimitam .bss na SRAM
 *   main                               vem de main.o, ligado pelo linker
 *
 * Pontos de atencao:
 *   - depois das excecoes do nucleo (ate 0x3c) vem as interrupcoes dos
 *     perifericos, numeradas de um jeito em cada chip. Este firmware usa so a
 *     do CAN: numero 21 no STM32G431 e 20 no STM32F103.
 *   - o clock nao e configurado aqui, e sim em boardInit(): ate la o G431
 *     roda a 16 MHz e o F103 a 8 MHz, nos osciladores internos.
 *   - com otimizacao (-O2) o GCC pode trocar os lacos do reset_handler por
 *     chamadas a memcpy/memset, que nao existem sem libc. O Makefile compila
 *     com -ffreestanding para evitar isso.
 *****************************************************************************/

#include <stdint.h>

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/* Topo da pilha. O valor vem do linker script (_estack), que o calcula a
 * partir do tamanho da SRAM em MEMORY: assim o tamanho da RAM fica escrito
 * em um unico lugar. A pilha do Cortex-M cresce para BAIXO; o primeiro push
 * grava em STACK_START - 4, por isso o valor inicial e o primeiro endereco
 * DEPOIS do fim da SRAM. Vai na primeira palavra de vectors[]. */

extern uint32_t _estack;
#define STACK_START ((uint32_t)&_estack)

/* Funcao do usuario (main.c). */

int main(void);

/* Handlers de excecao. Todos, exceto reset_handler, sao declarados como
 * "weak alias" de default_handler:
 *
 *   weak   o simbolo pode ser SUBSTITUIDO: se outro arquivo definir uma
 *          funcao com o mesmo nome (por exemplo void systick_handler(void)),
 *          o linker usa a dele e ignora esta.
 *   alias  o simbolo e apenas outro nome para default_handler (mesmo
 *          endereco).
 *
 * Resultado: uma excecao que ninguem tratou cai em default_handler, e o
 * programa que quiser tratar uma delas basta definir a funcao com o nome
 * certo. Os nomes aqui precisam ser os mesmos usados em vectors[]. */

void reset_handler     (void);
void nmi_handler       (void) __attribute__ ((weak, alias("default_handler")));
void hardfault_handler (void) __attribute__ ((weak, alias("default_handler")));
void memmanage_handler (void) __attribute__ ((weak, alias("default_handler")));
void busfault_handler  (void) __attribute__ ((weak, alias("default_handler")));
void usagefault_handler(void) __attribute__ ((weak, alias("default_handler")));
void svc_handler       (void) __attribute__ ((weak, alias("default_handler")));
void debugmon_handler  (void) __attribute__ ((weak, alias("default_handler")));
void pendsv_handler    (void) __attribute__ ((weak, alias("default_handler")));
void systick_handler   (void) __attribute__ ((weak, alias("default_handler")));
void fdcan1_it0_handler(void) __attribute__ ((weak, alias("default_handler"))); /* G431 */
void can1_rx0_handler  (void) __attribute__ ((weak, alias("default_handler"))); /* F103 */

/* Tratador padrao: laco infinito (definido no fim do arquivo). */

void default_handler(void);

/* Simbolos criados pelo LINKER SCRIPT (nao existem em nenhum .c). No <chip>-
 * flash.ld eles recebem o valor do contador de posicao ("_sdata = .;").
 *
 * Detalhe que confunde: esses simbolos NAO sao variaveis. Declarar
 * "extern uint32_t _sdata" so diz ao compilador que o nome existe; o que
 * importa e o seu ENDERECO, por isso o codigo usa sempre &_sdata, nunca
 * _sdata. Ler o valor dele seria ler o conteudo da memoria naquele endereco.
 *
 *   _sdata .. _edata   regiao de .data na SRAM (destino da copia)
 *   _la_data           onde o valor inicial de .data esta na FLASH (origem)
 *   _sbss  .. _ebss    regiao de .bss na SRAM (sera zerada)  */

extern uint32_t _sdata;     /* Inicio da secao .data */
extern uint32_t _edata;     /* Fim da secao .data */
extern uint32_t _la_data;   /* Origem da secao .data na FLASH */

extern uint32_t _sbss;      /* Inicio da secao .bss */
extern uint32_t _ebss;      /* Fim da secao .bss */

/*****************************************************************************
 * Tabela de vetores
 *
 * Um vetor e uma palavra de 32 bits, em posicoes fixas definidas pelo
 * Cortex-M. O hardware consulta esta tabela a cada excecao. Posicao 0 e o SP
 * inicial; as demais guardam o endereco do tratador.
 *
 * __attribute__((section(".isr_vectors"))) poe o array numa secao com esse
 * nome, e o linker script a coloca no INICIO da FLASH. Se a secao fosse em
 * outro lugar, a CPU leria lixo como SP e como endereco de reset, e nada
 * executaria.
 *
 * Cada endereco gravado tem o bit 0 igual a 1: no Cortex-M, o endereco de
 * uma funcao em modo Thumb e "endereco | 1". O compilador/linker ja fazem isso
 * ao converter a funcao para uint32_t. Exemplo: reset_handler esta em
 * 0x08000054 e a tabela guarda 0x08000055 (os enderecos mudam a cada build).
 *
 * Entradas "0" sao posicoes reservadas pelo nucleo. As posicoes de 0x00 a
 * 0x3c ocupam 0x40 bytes (16 palavras).
 *
 * O array e "const": a tabela nunca muda em tempo de execucao, entao o
 * compilador a coloca numa secao somente-leitura (flags "A"), compativel com
 * a regiao da FLASH. Sem const, a secao seria gravavel ("WA").
 *****************************************************************************/

const uint32_t vectors[] __attribute__((section(".isr_vectors"))) =
{
  STACK_START,                            /* 0x0000 0000 */
  (uint32_t)reset_handler,                /* 0x0000 0004 */
  (uint32_t)nmi_handler,                  /* 0x0000 0008 */
  (uint32_t)hardfault_handler,            /* 0x0000 000c */
  (uint32_t)memmanage_handler,            /* 0x0000 0010 */
  (uint32_t)busfault_handler,             /* 0x0000 0014 */
  (uint32_t)usagefault_handler,           /* 0x0000 0018 */
  0,                                      /* 0x0000 001c */
  0,                                      /* 0x0000 0020 */
  0,                                      /* 0x0000 0024 */
  0,                                      /* 0x0000 0028 */
  (uint32_t)svc_handler,                  /* 0x0000 002c */
  (uint32_t)debugmon_handler,             /* 0x0000 0030 */
  0,                                      /* 0x0000 0034 */
  (uint32_t)pendsv_handler,               /* 0x0000 0038 */
  (uint32_t)systick_handler,              /* 0x0000 003c */

  /* Interrupcoes dos perifericos: posicao = 16 + numero */

#ifdef STM32F103
  [16 ... 35] = (uint32_t)default_handler,
  [36] = (uint32_t)can1_rx0_handler,      /* 0x0000 0090 (IRQ 20) */
  [37 ... 58] = (uint32_t)default_handler,
#else
  [16 ... 36] = (uint32_t)default_handler,
  [37] = (uint32_t)fdcan1_it0_handler,    /* 0x0000 0094 (IRQ 21) */
  [38 ... 117] = (uint32_t)default_handler,
#endif
};

/*****************************************************************************
 * Public Functions
 *****************************************************************************/

/*****************************************************************************
 * Name: reset_handler
 *
 * Description:
 *   Primeira funcao executada (o hardware salta para ela). O C "normal"
 *   assume duas coisas que nao sao verdade logo apos o reset: que variaveis
 *   globais com valor inicial ja o possuem, e que as sem valor valem zero.
 *   A SRAM, porem, acorda com lixo. Esta funcao faz as duas inicializacoes
 *   que o compilador prometeu ao programador, usando os simbolos do linker
 *   script, e so entao chama main().
 *
 *   Por isso ela nao pode usar nada que dependa de variaveis globais: ainda
 *   nao estao inicializadas. Tambem nao existe libc (-nostdlib).
 *****************************************************************************/

void reset_handler(void)
{
  uint32_t i;

  /* Passo 1: variaveis inicializadas (.data).
   *
   * O valor inicial (por exemplo "static uint32_t x = 5;") foi gravado na
   * FLASH, a partir de _la_data (LMA); a variavel vive na SRAM, em
   * _sdata.._edata (VMA). Copiamos byte a byte, sem memcpy.
   *
   * Se esta copia faltar ou apontar para o lugar errado, o programa compila
   * e liga sem nenhum aviso, mas os dados chegam como lixo e a CPU costuma
   * cair em default_handler. */

  /* Copia a secao .data para a RAM */

  uint32_t size = (uint32_t)&_edata - (uint32_t)&_sdata;
  uint8_t *pDst = (uint8_t*)&_sdata;                      /* SRAM */
  uint8_t *pSrc = (uint8_t*)&_la_data;                    /* FLASH */

  for(i = 0; i < size; i++)
  {
    *pDst++ = *pSrc++;
  }

  /* Passo 2: variaveis sem valor inicial (.bss). Nao ocupam FLASH; so
   * precisam valer zero, como o C garante. Regiao _sbss.._ebss do linker. */

  /* Preenche a secao .bss com zero */

  size = (uint32_t)&_ebss - (uint32_t)&_sbss;
  pDst = (uint8_t*)&_sbss;
  for(i = 0 ; i < size; i++)
  {
    *pDst++ = 0;
  }

  /* Passo 3: so agora o ambiente C esta pronto.
   *
   * main() nao deve retornar: nao ha para onde voltar. Se retornar, o
   * reset_handler retorna para um endereco sem sentido. (O main.c deste
   * projeto tem um laco infinito, entao isso nunca acontece.) */

  /* Chama a funcao main() */
  main();
}

/*****************************************************************************
 * Name: default_handler
 *
 * Description:
 *   Destino de toda excecao sem tratador proprio (ver os "weak alias" acima).
 *   O laco infinito congela a CPU em um lugar conhecido: com o depurador,
 *   "halt" e "reg pc" mostram o PC dentro desta funcao.
 *****************************************************************************/

void default_handler(void)
{
  while(1);
}
