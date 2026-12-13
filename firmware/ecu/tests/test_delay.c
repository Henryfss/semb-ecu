/****************************************************************************
 * tests/test_delay.c
 *
 *   Teste no PC (gcc nativo) de delay() e millis(), de hal/src/delay.c.
 *
 *   Na placa, o tempo vem do SysTick (armv7m_systick_gettick). No PC nao ha
 *   SysTick, entao este arquivo DEFINE uma versao falsa dessa funcao: cada
 *   leitura do "relogio" avanca 1 tick, como se cada consulta custasse 1 ms.
 *   Assim o delay() pode ser testado rapidamente, e em situacoes que na
 *   placa levariam semanas (como o contador de 32 bits dar a volta).
 *
 *   Isso so e possivel porque delay.c nao conhece o hardware: depende apenas
 *   de uma funcao que devolve ticks. E a vantagem de codigo em camadas.
 *
 *   Rode com:  make test
 *
 ****************************************************************************/

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include "arduino.h"

/****************************************************************************
 * Relogio falso
 ****************************************************************************/

static uint32_t g_fake_ticks;   /* "tempo" atual, em ticks */
static uint32_t g_polls;        /* quantas vezes o relogio foi consultado */

uint32_t armv7m_systick_gettick(void)
{
  /* Protecao contra um delay() que nunca termina */

  if (++g_polls > 1000000)
    {
      fprintf(stderr, "FALHA: delay() nao terminou (laco infinito)\n");
      exit(2);
    }

  return g_fake_ticks++;
}

/****************************************************************************
 * Auxiliares
 ****************************************************************************/

/* Executa delay(ms) partindo do instante "start" e devolve quantos ticks
 * se passaram entre a primeira e a ultima consulta ao relogio. */

static uint32_t run_delay(uint32_t start, uint32_t ms)
{
  g_fake_ticks = start;
  g_polls = 0;

  delay(ms);

  return g_polls - 1;
}

static int g_failures;

static void check(const char *nome, uint32_t decorrido, uint32_t ms)
{
  /* delay(ms) deve esperar PELO MENOS ms ticks e nao muito mais (aceita-se
   * 1 tick a mais: o tick atual pode estar quase terminando). */

  int ok = (decorrido >= ms) && (decorrido <= ms + 1);

  printf("%-34s esperou %u ticks (pedido: %u)  %s\n", nome,
         (unsigned)decorrido, (unsigned)ms, ok ? "OK" : "FALHA");

  if (!ok)
    {
      g_failures++;
    }
}

static void check_min(const char *nome, uint32_t decorrido, uint32_t minimo)
{
  /* O tick em andamento pode estar quase terminando quando delay() le o
   * relogio pela primeira vez. Para esperar pelo menos ms milissegundos
   * INTEIROS, delay(ms) tem de deixar passar ms + 1 ticks. */

  int ok = (decorrido >= minimo);

  printf("%-34s esperou %u ticks (minimo: %u)  %s\n", nome,
         (unsigned)decorrido, (unsigned)minimo, ok ? "OK" : "FALHA");

  if (!ok)
    {
      g_failures++;
    }
}

/****************************************************************************
 * Testes
 ****************************************************************************/

int main(void)
{
  /* millis() devolve o relogio */

  g_fake_ticks = 1234;
  g_polls = 0;
  if (millis() != 1234)
    {
      printf("%-34s FALHA\n", "millis() devolve o relogio");
      g_failures++;
    }
  else
    {
      printf("%-34s OK\n", "millis() devolve o relogio");
    }

  check("delay(10) a partir de 0", run_delay(0, 10), 10);
  check("delay(1000) a partir de 5000", run_delay(5000, 1000), 1000);
  check("delay(0) nao trava", run_delay(77, 0), 0);

  /* O caso que a versao "ingenua" erra: o contador de 32 bits da a volta
   * durante a espera. Comecando 16 ticks antes do estouro, um delay(100)
   * atravessa o 0xFFFFFFFF -> 0x00000000. */

  check("delay(100) atravessando o estouro", run_delay(0xfffffff0u, 100), 100);

  /* O tick inteiro: delay(1) tem de esperar pelo menos 2 ticks. Sem isso, se
   * o delay() comecar quando o tick esta quase acabando, ele dura quase 0 ms. */

  check_min("delay(1) espera um tick inteiro", run_delay(0, 1), 2);

  if (g_failures == 0)
    {
      printf("test_delay: OK\n");
      return 0;
    }

  printf("test_delay: %d falha(s)\n", g_failures);
  return 1;
}
