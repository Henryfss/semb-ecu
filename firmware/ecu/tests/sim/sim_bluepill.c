/****************************************************************************
 * tests/sim/sim_bluepill.c
 *
 *   Roda o firmware inteiro da Blue Pill no PC, contra um STM32F103, um cartao
 *   SD e um Sevcon falsos. Confere o que o compilador nao ve: clock dos
 *   perifericos, pinos, velocidade do CAN e da serial, e o CSV no cartao.
 *
 *   Limite: o chip falso foi escrito a partir do mesmo manual que os drivers.
 *   Um engano de leitura do manual passaria nos dois. So a placa confirma.
 *
 ****************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "armv7m.h"
#include "arduino.h"
#include "hal_init.h"
#include "stm32f103_can.h"
#include "stm32f103_gpio.h"
#include "stm32f103_rcc.h"
#include "stm32f103_spi.h"
#include "stm32f103_usart.h"

void systick_handler(void);
void can1_rx0_handler(void);

#define FALHA(...) do { printf("SIM FALHOU: " __VA_ARGS__); \
                        printf("\n"); exit(1); } while (0)
#define CONFERE(c) do { if (!(c)) FALHA("%s (linha %d)", #c, __LINE__); } \
                   while (0)

static double   g_us;             /* relogio do mundo simulado */
static uint32_t g_mem[0x100000];  /* registradores 0x40000000-0x403fffff */
static bool     g_irq;            /* dentro de uma interrupcao */

/* O que o teste liga e desliga */

static bool     g_crystal = true;
static bool     g_card;
static bool     g_sevcon;

static char     g_serial[4000000];
static uint32_t g_serial_len;

#define REG(a) g_mem[((a) - 0x40000000) / 4]

/* ---- Clock ---- */

static uint32_t sysclk(void)
{
  uint32_t cfgr = REG(STM32_RCC_CFGR);
  uint32_t mul = ((cfgr >> 18) & 15) + 2;

  if ((cfgr & 3) == 0)
    {
      return 8000000;
    }

  return ((cfgr & RCC_CFGR_PLLSRC_HSE) ? 8000000 : 4000000) * mul;
}

/* Acesso a periferico sem clock nao funciona no chip; aqui derruba o teste */

static void check_clock(uint32_t a)
{
  uint32_t apb2 = REG(STM32_RCC_APB2ENR);
  uint32_t apb1 = REG(STM32_RCC_APB1ENR);
  bool ok = true;

  if (a >= STM32_GPIOA_BASE && a < STM32_GPIOE_BASE + 0x400)
    ok = apb2 & RCC_APB2ENR_IOPEN((a - STM32_GPIOA_BASE) / 0x400);
  else if ((a & ~0x3ffu) == STM32_AFIO_BASE)
    ok = apb2 & RCC_APB2ENR_AFIOEN;
  else if ((a & ~0x3ffu) == STM32_SPI1_BASE)
    ok = apb2 & RCC_APB2ENR_SPI1EN;
  else if ((a & ~0x3ffu) == STM32_USART2_BASE)
    ok = apb1 & RCC_APB1ENR_USART2EN;
  else if ((a & ~0x3ffu) == STM32_CAN1_BASE)
    ok = apb1 & RCC_APB1ENR_CAN1EN;
  else if ((a & ~0x3ffu) != STM32_RCC_BASE)
    FALHA("endereco sem periferico: 0x%08x", a);

  if (!ok)
    FALHA("periferico sem clock: 0x%08x", a);
}

/* 4 bits de configuracao de um pino (port: 0 = A) */

static uint32_t pin_cfg(int port, int pin)
{
  return (REG(STM32_GPIOA_BASE + port * 0x400 + (pin < 8 ? 0 : 4))
          >> (4 * (pin & 7))) & 15;
}

static bool pin_out(int port, int pin)
{
  return (REG(STM32_GPIOA_BASE + port * 0x400 + STM32_GPIO_ODR_OFFSET)
          >> pin) & 1;
}

/* ---- Cartao SD (SDHC, 32 MB, FAT16) ---- */

#define SECTORS  65536u
#define CLUSTER  4u
#define FATSZ    64u
#define ROOT     (1 + 2 * FATSZ)
#define DATA     (ROOT + 32)

static uint8_t  g_disk[SECTORS * 512];
static uint8_t  g_out[600];
static int      g_out_n, g_out_i;
static uint8_t  g_cmd[6];
static int      g_cmd_n;
static bool     g_ready, g_app;
static int      g_wr; /* 0 nao; 1 espera token; 2 dados */
static bool     g_wr_multi, g_rd_multi;
static uint32_t g_lba;
static int      g_wr_n;
static uint32_t g_writes;

static void format_card(void)
{
  uint8_t *b = g_disk;

  memset(g_disk, 0, sizeof(g_disk));
  memcpy(b, "\xeb\x3c\x90MSDOS5.0", 11);
  b[12] = 2; b[13] = CLUSTER; b[14] = 1; b[16] = 2; b[18] = 2;
  b[21] = 0xf8; b[22] = FATSZ;
  b[32] = SECTORS & 0xff; b[33] = SECTORS >> 8 & 0xff; b[34] = SECTORS >> 16;
  b[38] = 0x29;
  memcpy(b + 54, "FAT16   ", 8);
  b[510] = 0x55; b[511] = 0xaa;
  memcpy(g_disk + 512, "\xf8\xff\xff\xff", 4);
  memcpy(g_disk + (1 + FATSZ) * 512, "\xf8\xff\xff\xff", 4);
}

static void sd_reset(void)
{
  g_out_n = g_out_i = g_cmd_n = g_wr = 0;
  g_rd_multi = g_ready = g_app = false;
}

static void sd_push(const void *p, int n)
{
  memcpy(g_out + g_out_n, p, n);
  g_out_n += n;
}

static void sd_push_block(void)
{
  CONFERE(g_lba < SECTORS);
  sd_push("\xff\xfe", 2);
  sd_push(g_disk + g_lba * 512, 512);
  sd_push("\x12\x34", 2);
  g_lba++;
}

static void sd_command(void)
{
  uint8_t cmd = g_cmd[0] & 0x3f;
  uint32_t arg = (uint32_t)g_cmd[1] << 24 | g_cmd[2] << 16 |
                 g_cmd[3] << 8 | g_cmd[4];
  bool app = g_app;
  uint8_t r1 = g_ready ? 0 : 1;

  g_app = false;
  g_out_n = g_out_i = 0;
  sd_push("\xff", 1);

  if (cmd == 0)
    {
      CONFERE(g_cmd[5] == 0x95);
      g_ready = false;
      sd_push("\x01", 1);
    }
  else if (cmd == 8)
    {
      CONFERE(g_cmd[5] == 0x87 && arg == 0x1aa);
      sd_push("\x01\x00\x00\x01\xaa", 5);
    }
  else if (cmd == 55)
    {
      g_app = true;
      sd_push(&r1, 1);
    }
  else if (cmd == 41 && app)
    {
      static int tries;
      g_ready = ++tries % 3 == 0; /* demora algumas tentativas */
      r1 = g_ready ? 0 : 1;
      sd_push(&r1, 1);
    }
  else if (cmd == 58)
    {
      sd_push(&r1, 1);
      sd_push("\xc0\xff\x80\x00", 4);
    }
  else if (cmd == 12)
    {
      g_rd_multi = false;
      sd_push("\x00", 1);
    }
  else if (g_ready && (cmd == 17 || cmd == 18))
    {
      g_lba = arg;
      g_rd_multi = cmd == 18;
      sd_push("\x00", 1);
      sd_push_block();
    }
  else if (g_ready && (cmd == 24 || cmd == 25))
    {
      g_lba = arg;
      g_wr = 1;
      g_wr_multi = cmd == 25;
      sd_push("\x00", 1);
    }
  else
    {
      r1 |= 4; /* comando desconhecido */
      sd_push(&r1, 1);
    }
}

static double g_sd_busy; /* cartao ocupado gravando, ate este instante */

static uint8_t sd_transfer(uint8_t in)
{
  uint8_t out = 0xff;

  if (!g_card || pin_out(0, 4))
    {
      g_cmd_n = 0;
      return 0xff;
    }

  if (g_out_i < g_out_n)
    {
      out = g_out[g_out_i++];
      if (g_out_i == g_out_n)
        {
          g_out_i = g_out_n = 0;
          if (g_rd_multi)
            sd_push_block();
        }
    }
  else if (g_us < g_sd_busy)
    {
      return 0x00;
    }

  if (g_wr == 2)
    {
      if (g_wr_n < 512)
        g_disk[g_lba * 512 + g_wr_n] = in;

      if (++g_wr_n == 514)
        {
          g_lba++;
          g_writes++;
          g_wr = g_wr_multi ? 1 : 0;
          sd_push("\xe5", 1);
          g_sd_busy = g_us + (g_writes % 8 == 0 ? 60000 : 1000);
        }
    }
  else if (g_wr == 1 && (in == 0xfe || in == 0xfc))
    {
      CONFERE(g_lba < SECTORS);
      g_wr = 2;
      g_wr_n = 0;
    }
  else if (g_wr == 1 && in == 0xfd)
    {
      g_wr = 0;
    }
  else if (g_wr == 0 && (g_cmd_n > 0 || (in & 0xc0) == 0x40))
    {
      g_cmd[g_cmd_n++] = in;
      if (g_cmd_n == 6)
        {
          g_cmd_n = 0;
          sd_command();
        }
    }

  return out;
}

/* Le um arquivo do cartao sem usar o FatFs. Devolve o tamanho, ou -1. */

static char g_file[2000000];

static int read_file(const char *name83)
{
  uint32_t i, n = 0, size, c;

  for (i = 0; i < 512; i++)
    {
      uint8_t *d = g_disk + ROOT * 512 + i * 32;
      if (memcmp(d, name83, 11) == 0)
        {
          size = d[28] | d[29] << 8 | d[30] << 16;
          c = d[26] | d[27] << 8;
          while (n < size)
            {
              uint32_t k = CLUSTER * 512;
              CONFERE(c >= 2 && c < 0xfff0);
              memcpy(g_file + n, g_disk + (DATA + (c - 2) * CLUSTER) * 512, k);
              n += k;
              c = g_disk[512 + c * 2] | g_disk[513 + c * 2] << 8;
            }

          g_file[size] = 0;
          return size;
        }
    }

  return -1;
}

/* ---- CAN ---- */

struct frame_s { uint32_t id; uint8_t dlc, d[8]; double at; };

static struct frame_s g_fifo[3];
static int      g_fifo_n;
static struct frame_s g_wire[64]; /* o que o Sevcon ainda vai mandar */
static int      g_wire_n;
static uint32_t g_tx_count[0x800];
static uint8_t  g_last500[8];
static uint32_t g_overrun, g_delivered;
static bool     g_boff;
static double   g_bus_free; /* o barramento leva um quadro por vez */
static double   g_tx_done[3];

static bool can_online(void)
{
  uint32_t btr = REG(STM32_CAN1_BTR);
  uint32_t tq = 3 + ((btr >> 16) & 15) + ((btr >> 20) & 7);

  if ((REG(STM32_CAN1_MCR) & 3) != 0 || REG(STM32_CAN1_MCR) == 0 || g_boff)
    return false;

  /* Velocidade exata e os pinos certos, senao nada se entende */

  CONFERE(sysclk() / (((btr & 0x3ff) + 1) * tq) == 500000);
  CONFERE((REG(STM32_AFIO_MAPR) >> 13 & 3) == 2);
  CONFERE(pin_cfg(1, 8) == GPIO_CR_PULL && pin_out(1, 8));
  CONFERE(pin_cfg(1, 9) == (GPIO_CR_ALT | GPIO_CR_50MHZ));
  CONFERE((REG(STM32_CAN1_FMR) & 1) == 0 && (REG(STM32_CAN1_FA1R) & 1) &&
          (REG(STM32_CAN1_FS1R) & 1) && REG(STM32_CAN1_F0R2) == 0);
  return true;
}

static void sevcon_send(uint32_t id, int dlc, const uint8_t *d)
{
  CONFERE(g_wire_n < 64);
  g_wire[g_wire_n].id = id;
  g_wire[g_wire_n].dlc = dlc;
  memset(g_wire[g_wire_n].d, 0, 8);
  memcpy(g_wire[g_wire_n].d, d, dlc);
  g_bus_free = (g_bus_free > g_us ? g_bus_free : g_us) + 230;
  g_wire[g_wire_n++].at = g_bus_free;
}

/* SYNC e 5 TPDOs a cada 20 ms, heartbeat a cada 500 ms, como no .dcf */

static void sevcon_run(void)
{
  static double sync, hb;
  int16_t temp = 45, torque = 12 * 16;
  uint16_t vcap = 110 * 16;
  int32_t rpm = 1500;
  uint8_t d[8];

  if (!g_sevcon)
    {
      sync = hb = g_us;
      return;
    }

  if (g_us - sync >= 20000)
    {
      sync += 20000;
      memset(d, 0, 8);
      sevcon_send(0x080, 0, d);
      sevcon_send(0x181, 8, d);
      sevcon_send(0x281, 8, d);
      memcpy(d, &temp, 2); memcpy(d + 2, &torque, 2);
      sevcon_send(0x381, 8, d);
      memset(d, 0, 8);
      memcpy(d, &vcap, 2); d[2] = 38;
      sevcon_send(0x481, 8, d);
      memset(d, 0, 8);
      memcpy(d, &rpm, 4);
      sevcon_send(0x444, 8, d);
    }

  if (g_us - hb >= 500000)
    {
      hb += 500000;
      d[0] = 5;
      sevcon_send(0x701, 1, d);
    }
}

static void can_run(void)
{
  int i;

  sevcon_run();
  while (g_wire_n > 0 && g_wire[0].at <= g_us)
    {
      if (can_online())
        {
          if (g_fifo_n < 3)
            {
              g_fifo[g_fifo_n++] = g_wire[0];
              g_delivered++;
            }
          else
            {
              g_overrun++;
              REG(STM32_CAN1_RF0R) |= CAN_RF0R_FOVR;
            }
        }

      memmove(g_wire, g_wire + 1, --g_wire_n * sizeof(g_wire[0]));
    }

  /* Envio da ECU: so termina se alguem der ACK (Sevcon ligado) */

  for (i = 0; i < 3; i++)
    {
      uint32_t ir = REG(STM32_CAN1_TX(i));
      uint32_t id = ir >> CAN_IR_STD_SHIFT;

      if ((ir & CAN_IR_TXRQ) == 0)
        continue;
      if (!g_sevcon || !can_online())
        {
          g_tx_done[i] = g_us + 230;
          continue;
        }

      if (g_us < g_tx_done[i])
        continue;

      REG(STM32_CAN1_TX(i)) &= ~CAN_IR_TXRQ;
      CONFERE((ir & CAN_IR_IDE) == 0);
      g_tx_count[id]++;
      if (id == 0x500)
        memcpy(g_last500, &REG(STM32_CAN1_TX(i) + 8), 8);

      if (id == 0x601) /* responde ao pedido SDO do acelerador */
        {
          uint8_t q[8], r[8] = { 0x4b, 0, 0, 0, 0, 0, 0, 0 };
          uint16_t v;
          memcpy(q, &REG(STM32_CAN1_TX(i) + 8), 8);
          CONFERE(q[0] == 0x40 && (REG(STM32_CAN1_TX(i) + 4) & 15) == 8);
          v = (q[1] | q[2] << 8) == 0x2620 ? 16384 : 2 * 256;
          memcpy(r + 1, q + 1, 3);
          memcpy(r + 4, &v, 2);
          sevcon_send(0x581, 8, r);
        }
    }
}

/* ---- Tempo e interrupcoes ---- */

static uint32_t g_systick[4];
static uint32_t g_nvic;

static void run(double us)
{
  static double tick;

  g_us += us;
  if (g_irq)
    return;

  can_run();
  g_irq = true;
  if ((g_systick[0] & 7) == 7)
    {
      double period = (g_systick[1] + 1) * 1e6 / sysclk();
      if (tick == 0)
        tick = g_us;
      while (g_us - tick >= period)
        {
          tick += period;
          systick_handler();
        }
    }

  if (g_fifo_n > 0 && (REG(STM32_CAN1_IER) & CAN_IER_FMPIE0) &&
      (g_nvic >> STM32_IRQ_CAN1_RX0 & 1))
    can1_rx0_handler();

  g_irq = false;
}

/* ---- Registradores ---- */

static double  g_usart_free;
static double  g_spi_done;
static bool    g_spi_rx;
static uint8_t g_spi_in;

uint32_t sim_read(uint32_t a)
{
  uint32_t v;

  run(0.25);
  if (a >= 0xe0000000)
    return a - ARMV7M_SYSTICK_BASE < 16 ? g_systick[(a & 15) / 4] : g_nvic;

  check_clock(a);
  v = REG(a);
  switch (a)
    {
      case STM32_RCC_CR:
        if ((v & RCC_CR_HSEON) && g_crystal)
          v |= RCC_CR_HSERDY;
        if (v & RCC_CR_PLLON)
          v |= RCC_CR_PLLRDY;
        return v;
      case STM32_RCC_CFGR:
        return (v & ~0xcu) | (v & 3) << 2;
      case STM32_USART2_SR:
        return g_us >= g_usart_free ? USART_SR_TXE : 0;
      case STM32_SPI1_SR:
        return (g_us >= g_spi_done ? SPI_SR_TXE : 0) |
               (g_spi_rx && g_us >= g_spi_done ? SPI_SR_RXNE : 0);
      case STM32_SPI1_DR:
        g_spi_rx = false;
        return g_spi_in;
      case STM32_CAN1_MSR:
        return REG(STM32_CAN1_MCR) & CAN_MCR_INRQ ? CAN_MSR_INAK : 0;
      case STM32_CAN1_ESR:
        return g_boff ? CAN_ESR_BOFF : 0;
      case STM32_CAN1_RF0R:
        return v | g_fifo_n;
      case STM32_CAN1_RX0:
        CONFERE(g_fifo_n > 0);
        return g_fifo[0].id << CAN_IR_STD_SHIFT;
      case STM32_CAN1_RX0 + 4:
        return g_fifo[0].dlc;
      case STM32_CAN1_RX0 + 8:
        memcpy(&v, g_fifo[0].d, 4);
        return v;
      case STM32_CAN1_RX0 + 12:
        memcpy(&v, g_fifo[0].d + 4, 4);
        return v;
      case STM32_CAN1_TSR:
        {
          int i, code = 0;
          v = 0;
          for (i = 2; i >= 0; i--)
            if ((REG(STM32_CAN1_TX(i)) & CAN_IR_TXRQ) == 0)
              {
                v |= 1u << (26 + i);
                code = i;
              }
          return v | (uint32_t)code << CAN_TSR_CODE_SHIFT;
        }
      default:
        return v;
    }
}

void sim_write(uint32_t a, uint32_t v)
{
  run(0.25);
  if (a >= 0xe0000000)
    {
      if (a - ARMV7M_SYSTICK_BASE < 16)
        g_systick[(a & 15) / 4] = v;
      else
        {
          CONFERE(a == 0xe000e100);
          g_nvic |= v;
        }
      return;
    }

  check_clock(a);
  if (a >= STM32_GPIOA_BASE && a < STM32_GPIOE_BASE + 0x400 &&
      (a & 0x3ff) == STM32_GPIO_BSRR_OFFSET)
    {
      uint32_t *odr = &REG((a & ~0x3ffu) + STM32_GPIO_ODR_OFFSET);
      *odr = (*odr & ~(v >> 16)) | (v & 0xffff);
      return;
    }

  switch (a)
    {
      case STM32_USART2_DR:
        CONFERE(REG(STM32_USART2_CR1) == (USART_CR1_UE | USART_CR1_TE));
        CONFERE(pin_cfg(0, 2) == (GPIO_CR_ALT | GPIO_CR_2MHZ));
        CONFERE(abs((int)(sysclk() / REG(STM32_USART2_BRR)) - 115200) < 2300);
        CONFERE(g_serial_len < sizeof(g_serial) - 1);
        g_serial[g_serial_len++] = v;
        g_usart_free = g_us + 10 * 1e6 / 115200;
        return;
      case STM32_SPI1_DR:
        {
          uint32_t cr1 = REG(STM32_SPI1_CR1);
          double hz = (double)sysclk() / (2u << (cr1 >> 3 & 7));
          CONFERE((cr1 & 0x344) == 0x344 && (cr1 & 3) == 0);
          CONFERE(hz <= (g_ready ? 18e6 : 400e3));
          CONFERE(pin_cfg(0, 5) == 0xb && pin_cfg(0, 7) == 0xb &&
                  pin_cfg(0, 6) == GPIO_CR_PULL && pin_out(0, 6));
          CONFERE((pin_cfg(0, 4) & 3) != 0 && (pin_cfg(0, 4) & 0xc) == 0);
          g_spi_in = sd_transfer(v);
          g_spi_rx = true;
          g_spi_done = g_us + 8e6 / hz;
          return;
        }
      case STM32_CAN1_RF0R:
        if (v & CAN_RF0R_FOVR)
          REG(a) &= ~CAN_RF0R_FOVR;
        if ((v & CAN_RF0R_RFOM) && g_fifo_n > 0)
          memmove(g_fifo, g_fifo + 1, --g_fifo_n * sizeof(g_fifo[0]));
        return;
      case STM32_CAN1_MCR:
        if ((REG(a) & CAN_MCR_INRQ) && !(v & CAN_MCR_INRQ))
          g_boff = false; /* saiu da configuracao: volta ao barramento */
        REG(a) = v;
        return;
      case STM32_CAN1_BTR:
        CONFERE(REG(STM32_CAN1_MCR) & CAN_MCR_INRQ);
        REG(a) = v;
        return;
      default:
        REG(a) = v;
    }
}

/* ---- Roteiro ---- */

static uint32_t count(const char *hay, const char *needle)
{
  uint32_t n = 0;
  while ((hay = strstr(hay, needle)) != NULL)
    {
      n++;
      hay++;
    }
  return n;
}

static void play(double ms)
{
  double end = g_us + ms * 1000;
  while (g_us < end)
    {
      loop();
      run(5);
    }
}

int main(int argc, char **argv)
{
  char last[200], *p;
  uint32_t lines, led = 0, i, before;
  int size;

  (void)argv;
  g_crystal = argc < 2; /* com argumento: placa com o cristal quebrado */
  format_card();
  REG(STM32_CAN1_MCR) = 0x00010002; /* valores depois do reset */
  REG(STM32_RCC_CR) = 0x83;
  for (i = 0; i < 5; i++)
    {
      REG(STM32_GPIOA_BASE + i * 0x400) = 0x44444444;
      REG(STM32_GPIOA_BASE + i * 0x400 + 4) = 0x44444444;
    }

  /* 1. Placa sozinha: sem cartao e sem CAN */

  init();
  CONFERE(sysclk() == BOARD_SYSCLK_HZ);
  setup();
  for (i = 0; i < 100; i++)
    {
      play(10);
      led += pin_out(2, 13);
    }
  CONFERE(led > 30 && led < 70); /* pisca */
  CONFERE(strstr(g_serial, "SD: sem cartao"));
  CONFERE(strstr(g_serial, "\r\n1") && strstr(g_serial, ",,,,,,,,,,,,,0\r\n"));

  /* 2. Entra o cartao, depois o Sevcon */

  g_card = true;
  sd_reset();
  play(2500);
  CONFERE(strstr(g_serial, "SD: gravando em ECU000.CSV"));
  g_sevcon = true;
  play(30000);
  size = read_file("ECU000  CSV");
  CONFERE(size > 0);
  lines = count(g_file, "\n");
  CONFERE(strncmp(g_file, "t_ms,pedal_pct,", 15) == 0);
  CONFERE(lines > 290 && lines < 340);
  g_file[size - 1] = 0;
  p = strrchr(g_file, '\n') + 1;
  snprintf(last, sizeof(last), "%s", p);
  printf("ultima linha no cartao: %s\n", last);
  p = strchr(last, ',');
  CONFERE(strncmp(p, ",50,2000,1500,120,45,1100,38,5,,,,,", 35) == 0);
  CONFERE(g_overrun == 0 && canLost() == 0);
  CONFERE(g_tx_count[0x500] > 1200 && g_tx_count[0x601] > 500);
  CONFERE(g_tx_count[0x710] >= 28);
  CONFERE(g_last500[0] == 50 || g_last500[1] == 50);

  /* 3. Bus-off: avisa e volta sozinho */

  g_boff = true;
  before = g_delivered;
  play(1500);
  CONFERE(strstr(g_serial, "CAN: bus-off"));
  CONFERE(!g_boff && g_delivered > before + 50);

  /* 4. Cartao arrancado e posto de volta: abre outro arquivo */

  g_card = false;
  play(4000);
  CONFERE(strstr(g_serial, "SD: erro"));
  g_card = true;
  sd_reset();
  play(5000);
  CONFERE(strstr(g_serial, "SD: gravando em ECU001.CSV"));
  CONFERE(read_file("ECU001  CSV") > 1000 && read_file("ECU000  CSV") >= size);

  printf("sim_bluepill (%s): OK, %.0f s simulados, %u linhas, %u quadros "
         "recebidos, %u perdidos\n", g_crystal ? "cristal" : "sem cristal",
         g_us / 1e6, lines, g_delivered, g_overrun);
  return 0;
}
