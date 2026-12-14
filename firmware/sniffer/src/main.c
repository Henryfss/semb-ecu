/*
 * Sniffer CAN bare-metal para NUCLEO-G431KB
 *
 * - FDCAN1 em modo CAN clássico, PA11 = RX, PA12 = TX (AF9)
 * - Saída pela USART2 (PA2/PA3), que aparece como porta serial virtual do ST-Link
 *   a 460800 baud, 8N1
 * - Clock: HSI16 (16 MHz) para CPU, PCLK1 e FDCAN
 *
 * Comandos pela serial (uma tecla):
 *   1 = 1 Mbit/s   5 = 500 kbit/s   2 = 250 kbit/s   8 = 125 kbit/s
 *   m = liga/desliga modo monitor (não envia ACK; ver docs/sniffer-sevcon.md)
 *   f = liga/desliga impressão dos quadros
 *   r = zera contadores
 *
 * Formato de cada quadro:
 *   t=<ms> <ID> [<DLC>] B0 B1 ... B7   <dica CANopen>
 */

#include <stdint.h>
#include "stm32g4xx.h"

/* ------------------------------------------------------------------ */
/* Configuração                                                        */
/* ------------------------------------------------------------------ */

#define CPU_HZ          16000000UL
#define UART_BAUD       460800UL
#define RX_RING_SIZE    256U            /* potência de 2 */

/* Layout fixo da RAM de mensagens do FDCAN1 no STM32G4 (RM0440) */
#define MSGRAM_BASE     (SRAMCAN_BASE)
#define MSGRAM_SIZE     0x350U
#define MSGRAM_RF0SA    0x0B0U          /* Rx FIFO 0 */
#define RX_ELEM_SIZE    72U             /* 18 palavras por elemento */

/* ------------------------------------------------------------------ */
/* Tipos e estado global                                               */
/* ------------------------------------------------------------------ */

typedef struct {
    uint32_t t_ms;
    uint32_t id;
    uint8_t  ext;
    uint8_t  rtr;
    uint8_t  dlc;
    uint8_t  data[8];
} can_frame_t;

typedef struct {
    uint32_t    kbps;
    uint16_t    brp;                    /* prescaler; 16 tq por bit */
} bitrate_t;

static const bitrate_t BITRATES[] = {
    { 1000, 1 }, { 500, 2 }, { 250, 4 }, { 125, 8 },
};

static volatile uint32_t   g_ms;
static volatile can_frame_t g_ring[RX_RING_SIZE];
static volatile uint32_t   g_head, g_tail;
static volatile uint32_t   g_lost_sw;     /* perdido por ring cheio */
static volatile uint32_t   g_lost_hw;     /* perdido no FIFO do FDCAN */
static volatile uint32_t   g_rx_total;

static uint32_t g_kbps    = 500;
static uint8_t  g_monitor = 0;
static uint8_t  g_print   = 1;

/* ------------------------------------------------------------------ */
/* SysTick                                                             */
/* ------------------------------------------------------------------ */

void SysTick_Handler(void) { g_ms++; }

/* ------------------------------------------------------------------ */
/* UART2                                                               */
/* ------------------------------------------------------------------ */

static void uart_init(void)
{
    RCC->AHB2ENR  |= RCC_AHB2ENR_GPIOAEN;
    RCC->APB1ENR1 |= RCC_APB1ENR1_USART2EN;
    (void)RCC->APB1ENR1;

    /* PA2, PA3 -> AF7 */
    GPIOA->MODER &= ~((3U << (2 * 2)) | (3U << (3 * 2)));
    GPIOA->MODER |=  ((2U << (2 * 2)) | (2U << (3 * 2)));
    GPIOA->AFR[0] &= ~((0xFU << (2 * 4)) | (0xFU << (3 * 4)));
    GPIOA->AFR[0] |=  ((7U << (2 * 4)) | (7U << (3 * 4)));

    USART2->CR1 = 0;
    USART2->BRR = (CPU_HZ + UART_BAUD / 2) / UART_BAUD;
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

static void uart_putc(char c)
{
    while (!(USART2->ISR & USART_ISR_TXE_TXFNF)) { }
    USART2->TDR = (uint8_t)c;
}

static void uart_puts(const char *s)
{
    while (*s) uart_putc(*s++);
}

static int uart_getc(void)
{
    if (USART2->ISR & USART_ISR_ORE) USART2->ICR = USART_ICR_ORECF;
    if (USART2->ISR & USART_ISR_RXNE_RXFNE) return (int)(USART2->RDR & 0xFF);
    return -1;
}

static void uart_hex(uint32_t v, int digits)
{
    static const char H[] = "0123456789ABCDEF";
    for (int i = digits - 1; i >= 0; i--) uart_putc(H[(v >> (i * 4)) & 0xF]);
}

static void uart_dec(uint32_t v)
{
    char buf[11];
    int i = 0;
    do { buf[i++] = (char)('0' + v % 10); v /= 10; } while (v);
    while (i) uart_putc(buf[--i]);
}

/* ------------------------------------------------------------------ */
/* FDCAN1                                                              */
/* ------------------------------------------------------------------ */

static void can_gpio_init(void)
{
    RCC->AHB2ENR |= RCC_AHB2ENR_GPIOAEN;

    /* PA11 (RX), PA12 (TX) -> AF9, alta velocidade */
    GPIOA->MODER &= ~((3U << (11 * 2)) | (3U << (12 * 2)));
    GPIOA->MODER |=  ((2U << (11 * 2)) | (2U << (12 * 2)));
    GPIOA->OSPEEDR |= (3U << (11 * 2)) | (3U << (12 * 2));
    GPIOA->AFR[1] &= ~((0xFU << ((11 - 8) * 4)) | (0xFU << ((12 - 8) * 4)));
    GPIOA->AFR[1] |=  ((9U << ((11 - 8) * 4)) | (9U << ((12 - 8) * 4)));
}

static void can_init(uint32_t kbps, uint8_t monitor)
{
    uint16_t brp = 2;
    for (unsigned i = 0; i < sizeof(BITRATES) / sizeof(BITRATES[0]); i++) {
        if (BITRATES[i].kbps == kbps) brp = BITRATES[i].brp;
    }

    NVIC_DisableIRQ(FDCAN1_IT0_IRQn);

    /* Clock do FDCAN = PCLK1 (16 MHz) */
    RCC->CCIPR = (RCC->CCIPR & ~RCC_CCIPR_FDCANSEL) | RCC_CCIPR_FDCANSEL_1;
    RCC->APB1ENR1 |= RCC_APB1ENR1_FDCANEN;
    (void)RCC->APB1ENR1;

    /* Entra em modo de configuração */
    FDCAN1->CCCR |= FDCAN_CCCR_INIT;
    while (!(FDCAN1->CCCR & FDCAN_CCCR_INIT)) { }
    FDCAN1->CCCR |= FDCAN_CCCR_CCE;

    /* Zera a RAM de mensagens */
    for (uint32_t a = 0; a < MSGRAM_SIZE; a += 4) {
        *(volatile uint32_t *)(MSGRAM_BASE + a) = 0;
    }

    /* CAN clássico, sem FD e sem BRS; modo monitor opcional */
    FDCAN1->CCCR &= ~(FDCAN_CCCR_FDOE | FDCAN_CCCR_BRSE | FDCAN_CCCR_MON |
                      FDCAN_CCCR_ASM  | FDCAN_CCCR_TEST);
    if (monitor) FDCAN1->CCCR |= FDCAN_CCCR_MON;

    /* 16 tq por bit: SYNC 1 + SEG1 13 + SEG2 2 -> amostragem em 87,5 % */
    const uint32_t seg1 = 13, seg2 = 2, sjw = 2;
    FDCAN1->NBTP = ((sjw - 1)  << FDCAN_NBTP_NSJW_Pos)  |
                   ((uint32_t)(brp - 1) << FDCAN_NBTP_NBRP_Pos) |
                   ((seg1 - 1) << FDCAN_NBTP_NTSEG1_Pos) |
                   ((seg2 - 1) << FDCAN_NBTP_NTSEG2_Pos);

    /* Sem filtros: todo quadro (padrão e estendido) vai para o FIFO 0 */
    FDCAN1->RXGFC = 0;

    /* Interrupção de nova mensagem no FIFO 0, linha 0 */
    FDCAN1->IR  = 0xFFFFFFFFU;
    FDCAN1->IE  = FDCAN_IE_RF0NE | FDCAN_IE_RF0LE;
    FDCAN1->ILS = 0;
    FDCAN1->ILE = FDCAN_ILE_EINT0;

    /* Sai do modo de configuração */
    FDCAN1->CCCR &= ~FDCAN_CCCR_INIT;
    while (FDCAN1->CCCR & FDCAN_CCCR_INIT) { }

    NVIC_SetPriority(FDCAN1_IT0_IRQn, 1);
    NVIC_EnableIRQ(FDCAN1_IT0_IRQn);
}

void FDCAN1_IT0_IRQHandler(void)
{
    uint32_t ir = FDCAN1->IR;
    FDCAN1->IR = ir & (FDCAN_IR_RF0N | FDCAN_IR_RF0L);
    if (ir & FDCAN_IR_RF0L) g_lost_hw++;

    while (FDCAN1->RXF0S & FDCAN_RXF0S_F0FL) {
        uint32_t gi = (FDCAN1->RXF0S & FDCAN_RXF0S_F0GI) >> FDCAN_RXF0S_F0GI_Pos;
        volatile uint32_t *e =
            (volatile uint32_t *)(MSGRAM_BASE + MSGRAM_RF0SA + gi * RX_ELEM_SIZE);

        uint32_t w0 = e[0];
        uint32_t w1 = e[1];
        uint32_t next = (g_head + 1U) & (RX_RING_SIZE - 1U);

        if (next == g_tail) {
            g_lost_sw++;
        } else {
            volatile can_frame_t *f = &g_ring[g_head];
            f->t_ms = g_ms;
            f->ext  = (w0 >> 30) & 1U;
            f->rtr  = (w0 >> 29) & 1U;
            f->id   = f->ext ? (w0 & 0x1FFFFFFFU) : ((w0 >> 18) & 0x7FFU);
            f->dlc  = (w1 >> 16) & 0xFU;
            if (f->dlc > 8) f->dlc = 8;
            uint32_t d0 = e[2], d1 = e[3];
            for (int i = 0; i < 4; i++) {
                f->data[i]     = (uint8_t)(d0 >> (8 * i));
                f->data[i + 4] = (uint8_t)(d1 >> (8 * i));
            }
            g_head = next;
        }
        g_rx_total++;
        FDCAN1->RXF0A = gi;
    }
}

/* ------------------------------------------------------------------ */
/* Impressão                                                           */
/* ------------------------------------------------------------------ */

static void print_canopen_hint(const can_frame_t *f)
{
    if (f->ext) { uart_puts("  (estendido: EMUS?)"); return; }

    uint32_t fc   = f->id & 0x780U;   /* function code */
    uint32_t node = f->id & 0x07FU;

    if (f->id == 0x000) { uart_puts("  NMT"); return; }
    if (f->id == 0x080) { uart_puts("  SYNC"); return; }

    switch (fc) {
    case 0x080: uart_puts("  EMCY no="); uart_dec(node); break;
    case 0x180: uart_puts("  TPDO1 no="); uart_dec(node); break;
    case 0x280: uart_puts("  TPDO2 no="); uart_dec(node); break;
    case 0x380: uart_puts("  TPDO3 no="); uart_dec(node); break;
    case 0x480: uart_puts("  TPDO4 no="); uart_dec(node); break;
    case 0x200: uart_puts("  RPDO1 no="); uart_dec(node); break;
    case 0x580: uart_puts("  SDO resp no="); uart_dec(node); break;
    case 0x600: uart_puts("  SDO req no="); uart_dec(node); break;
    case 0x700:
        uart_puts("  HEARTBEAT no="); uart_dec(node);
        if (f->dlc >= 1) {
            switch (f->data[0] & 0x7F) {
            case 0x00: uart_puts(" boot-up"); break;
            case 0x04: uart_puts(" stopped"); break;
            case 0x05: uart_puts(" operational"); break;
            case 0x7F: uart_puts(" pre-operational"); break;
            default: break;
            }
        }
        break;
    default: break;
    }
}

static void print_frame(const can_frame_t *f)
{
    uart_puts("t="); uart_dec(f->t_ms); uart_putc(' ');
    if (f->ext) uart_hex(f->id, 8); else uart_hex(f->id, 3);
    uart_puts(" ["); uart_dec(f->dlc); uart_puts("]");
    if (f->rtr) {
        uart_puts(" RTR");
    } else {
        for (int i = 0; i < f->dlc; i++) { uart_putc(' '); uart_hex(f->data[i], 2); }
    }
    print_canopen_hint(f);
    uart_puts("\r\n");
}

static void print_status(uint32_t frames_per_s)
{
    static const char *LEC[] = { "ok", "stuff", "form", "ack", "bit1", "bit0", "crc", "-" };
    uint32_t psr = FDCAN1->PSR;   /* leitura zera o LEC */
    uint32_t ecr = FDCAN1->ECR;

    uart_puts("# ");
    uart_dec(g_kbps); uart_puts(" kbit/s ");
    uart_puts(g_monitor ? "MONITOR" : "NORMAL");
    uart_puts(" | quadros/s="); uart_dec(frames_per_s);
    uart_puts(" total="); uart_dec(g_rx_total);
    uart_puts(" | TEC="); uart_dec((ecr & FDCAN_ECR_TEC) >> FDCAN_ECR_TEC_Pos);
    uart_puts(" REC="); uart_dec((ecr & FDCAN_ECR_REC) >> FDCAN_ECR_REC_Pos);
    uart_puts(" ultimo_erro="); uart_puts(LEC[psr & FDCAN_PSR_LEC]);
    if (psr & FDCAN_PSR_EP) uart_puts(" ERRO-PASSIVO");
    if (psr & FDCAN_PSR_BO) uart_puts(" BUS-OFF");
    uart_puts(" | perdidos hw="); uart_dec(g_lost_hw);
    uart_puts(" sw="); uart_dec(g_lost_sw);
    uart_puts("\r\n");

    /* Recupera automaticamente de bus-off */
    if (psr & FDCAN_PSR_BO) FDCAN1->CCCR &= ~FDCAN_CCCR_INIT;
}

static void print_help(void)
{
    uart_puts("\r\n=== Sniffer CAN ECU FSAE (NUCLEO-G431KB) ===\r\n");
    uart_puts("1=1M 5=500k 2=250k 8=125k | m=monitor | f=quadros on/off | r=zera\r\n");
    uart_puts("Bitrate certo: quadros chegando e REC parado em 0.\r\n\r\n");
}

/* ------------------------------------------------------------------ */
/* main                                                                */
/* ------------------------------------------------------------------ */

int main(void)
{
    SysTick_Config(CPU_HZ / 1000U);
    uart_init();
    can_gpio_init();
    can_init(g_kbps, g_monitor);
    print_help();

    uint32_t last_status = 0, last_total = 0;

    for (;;) {
        while (g_tail != g_head) {
            can_frame_t f;
            f.t_ms = g_ring[g_tail].t_ms;
            f.id   = g_ring[g_tail].id;
            f.ext  = g_ring[g_tail].ext;
            f.rtr  = g_ring[g_tail].rtr;
            f.dlc  = g_ring[g_tail].dlc;
            for (int i = 0; i < 8; i++) f.data[i] = g_ring[g_tail].data[i];
            g_tail = (g_tail + 1U) & (RX_RING_SIZE - 1U);
            if (g_print) print_frame(&f);
        }

        int c = uart_getc();
        if (c >= 0) {
            uint32_t k = 0;
            switch (c) {
            case '1': k = 1000; break;
            case '5': k = 500;  break;
            case '2': k = 250;  break;
            case '8': k = 125;  break;
            case 'm': g_monitor ^= 1U; k = g_kbps; break;
            case 'f': g_print ^= 1U; break;
            case 'r': g_rx_total = g_lost_hw = g_lost_sw = 0; last_total = 0; break;
            default:  print_help(); break;
            }
            if (k) {
                g_kbps = k;
                can_init(g_kbps, g_monitor);
                g_rx_total = 0; last_total = 0;
                print_help();
            }
        }

        if (g_ms - last_status >= 1000U) {
            last_status = g_ms;
            uint32_t total = g_rx_total;
            print_status(total - last_total);
            last_total = total;
        }
    }
}
