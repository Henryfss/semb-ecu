/*
 * can_esp32.cpp - driver TWAI do ESP-IDF (driver/twai.h), usado de dentro
 * do Arduino.
 *
 * Caminho de um quadro:
 *
 *   barramento -> transceiver -> controlador TWAI (FIFO de 64 bytes)
 *     -> interrupção do driver -> fila do driver (FILA_DRIVER)
 *     -> tarefa_rx: carimba o tempo e copia para g_fila (FILA_QUADROS)
 *     -> loop() no main.cpp: decodifica e imprime na serial
 *
 * Por que uma tarefa só para receber? A serial é lenta (115200 baud ~ 11 KB/s).
 * Se o loop() lesse direto do driver, o carimbo de tempo atrasaria junto com a
 * impressão. A tarefa_rx tem prioridade alta e roda no núcleo 0 (o loop() roda
 * no núcleo 1): ela pega o quadro logo que chega e anota o tempo certo.
 *
 * Todas as chamadas ao driver (instalar, ligar, desligar, recuperar de bus-off)
 * são feitas só pela tarefa_rx, para nunca desinstalar o driver enquanto
 * alguém está esperando um quadro dele.
 */
#include "can_esp32.h"

#include <Arduino.h>
#include <string.h>

#include "config.h"
#include "driver/twai.h"
#include "esp_timer.h"

static QueueHandle_t g_fila;
static portMUX_TYPE  g_trava = portMUX_INITIALIZER_UNLOCKED;
static int           g_pino_tx, g_pino_rx;

/* Pedido de reconfiguração (escrito pelo loop, lido pela tarefa) */
static volatile bool g_pedido;
static uint32_t      g_pedido_kbps;
static bool          g_pedido_escuta;
static volatile bool g_pedido_zerar;

/* Estado atual (escrito pela tarefa, lido pelo loop; protegido por g_trava) */
static can_estado_t     g_est;
static twai_status_info_t g_base;      /* contadores do driver no último "zerar" */
static volatile uint32_t g_recebidos, g_perdidos_fila;

/* ---------------------------------------------------------------------- */

/* Bit timing para clock de 80 MHz (APB do ESP32).
 * bitrate = 80 MHz / brp / (1 + tseg_1 + tseg_2)
 * ponto de amostragem = (1 + tseg_1) / (1 + tseg_1 + tseg_2) = 87,5 %,
 * o valor recomendado pelo CiA 301 para CANopen e o mesmo usado no sniffer da
 * Nucleo. (As macros prontas do ESP-IDF usam 80 %.) No ESP32 o brp tem de ser
 * par, por isso 1 Mbit/s usa 8 quanta em vez de 16. */
static bool timing_para(uint32_t kbps, twai_timing_config_t *t)
{
    memset(t, 0, sizeof *t);
    t->triple_sampling = false;
    switch (kbps) {
    case 1000: t->brp = 10; t->tseg_1 = 6;  t->tseg_2 = 1; t->sjw = 1; return true; /* 8 tq  */
    case 500:  t->brp = 10; t->tseg_1 = 13; t->tseg_2 = 2; t->sjw = 2; return true; /* 16 tq */
    case 250:  t->brp = 20; t->tseg_1 = 13; t->tseg_2 = 2; t->sjw = 2; return true;
    case 125:  t->brp = 40; t->tseg_1 = 13; t->tseg_2 = 2; t->sjw = 2; return true;
    default:   return false;
    }
}

static const char *ligar_driver(uint32_t kbps, bool escuta)
{
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(
        (gpio_num_t)g_pino_tx, (gpio_num_t)g_pino_rx,
        escuta ? TWAI_MODE_LISTEN_ONLY : TWAI_MODE_NORMAL);
    g.tx_queue_len = 0;              /* sem fila de transmissão; e twai_transmit() não é
                                        chamado em lugar nenhum deste projeto */
    g.rx_queue_len = FILA_DRIVER;
    g.alerts_enabled = TWAI_ALERT_NONE;

    twai_timing_config_t t;
    if (!timing_para(kbps, &t)) return "bitrate nao suportado";

    /* Sem filtro: aceita todos os IDs, de 11 e de 29 bits */
    twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();

    esp_err_t err = twai_driver_install(&g, &t, &f);
    if (err != ESP_OK) return esp_err_to_name(err);
    err = twai_start();
    if (err != ESP_OK) { twai_driver_uninstall(); return esp_err_to_name(err); }
    return "";
}

static const char *nome_estado(const twai_status_info_t *s)
{
    switch (s->state) {
    case TWAI_STATE_STOPPED:    return "PARADO";
    case TWAI_STATE_BUS_OFF:    return "BUS-OFF";
    case TWAI_STATE_RECOVERING: return "RECUPERANDO";
    case TWAI_STATE_RUNNING:
        return (s->tx_error_counter >= 128 || s->rx_error_counter >= 128) ? "ERRO-PASSIVO" : "RODANDO";
    default:                    return "?";
    }
}

static void tarefa_rx(void *)
{
    bool instalado = false;
    uint32_t ultimo_status = 0;

    for (;;) {
        /* 1) Reconfiguração pedida pelo loop (tecla 1/5/2/8/m ou início) */
        if (g_pedido) {
            portENTER_CRITICAL(&g_trava);
            uint32_t kbps = g_pedido_kbps;
            bool escuta = g_pedido_escuta;
            g_pedido = false;
            portEXIT_CRITICAL(&g_trava);

            if (instalado) {
                twai_stop();
                twai_driver_uninstall();
            }
            const char *erro = ligar_driver(kbps, escuta);
            instalado = (erro[0] == '\0');

            portENTER_CRITICAL(&g_trava);
            g_est.kbps = kbps;
            g_est.somente_escuta = escuta;
            g_est.erro_driver = erro;
            g_est.estado = instalado ? "RODANDO" : "ERRO";
            memset(&g_base, 0, sizeof g_base);    /* driver novo começa do zero */
            portEXIT_CRITICAL(&g_trava);
        }

        if (!instalado) {
            vTaskDelay(pdMS_TO_TICKS(50));
            continue;
        }

        /* 2) Recebe: espera no máximo 20 ms para voltar e olhar os pedidos */
        twai_message_t m;
        if (twai_receive(&m, pdMS_TO_TICKS(20)) == ESP_OK) {
            can_quadro_t q;
            q.t_us = (uint64_t)esp_timer_get_time();     /* µs desde o boot */
            q.id   = m.identifier;
            q.ext  = m.extd ? 1 : 0;
            q.rtr  = m.rtr ? 1 : 0;
            q.dlc  = m.data_length_code > 8 ? 8 : m.data_length_code;
            memset(q.dados, 0, sizeof q.dados);
            if (!q.rtr) memcpy(q.dados, m.data, q.dlc);

            g_recebidos++;
            if (xQueueSend(g_fila, &q, 0) != pdTRUE) g_perdidos_fila++;   /* nunca bloqueia */
        }

        /* 3) A cada 200 ms: lê contadores de erro e trata bus-off */
        uint32_t agora = millis();
        if (agora - ultimo_status >= 200) {
            ultimo_status = agora;
            twai_status_info_t s;
            if (twai_get_status_info(&s) == ESP_OK) {
                portENTER_CRITICAL(&g_trava);
                if (g_pedido_zerar) { g_base = s; g_pedido_zerar = false; }
                g_est.estado           = nome_estado(&s);
                g_est.tec              = s.tx_error_counter;
                g_est.rec              = s.rx_error_counter;
                g_est.perdidos_driver  = s.rx_missed_count  - g_base.rx_missed_count;
                g_est.perdidos_fifo    = s.rx_overrun_count - g_base.rx_overrun_count;
                g_est.erros_barramento = s.bus_error_count  - g_base.bus_error_count;
                portEXIT_CRITICAL(&g_trava);

                /* Bus-off só acontece no modo NORMAL (em listen-only o TEC não sobe).
                 * Recupera sozinho: initiate_recovery -> PARADO -> start. */
                if (s.state == TWAI_STATE_BUS_OFF) twai_initiate_recovery();
                else if (s.state == TWAI_STATE_STOPPED) twai_start();
            }
        }
    }
}

/* ---------------------------------------------------------------------- */

bool can_iniciar(int pino_tx, int pino_rx, uint32_t kbps, bool somente_escuta)
{
    g_pino_tx = pino_tx;
    g_pino_rx = pino_rx;
    g_est.estado = "INICIANDO";
    g_est.erro_driver = "";

    g_fila = xQueueCreate(FILA_QUADROS, sizeof(can_quadro_t));
    if (g_fila == NULL) return false;

    can_reconfigurar(kbps, somente_escuta);
    /* núcleo 0, prioridade 10 (o loop() do Arduino roda no núcleo 1, prioridade 1) */
    return xTaskCreatePinnedToCore(tarefa_rx, "can_rx", 4096, NULL, 10, NULL, 0) == pdPASS;
}

void can_reconfigurar(uint32_t kbps, bool somente_escuta)
{
    portENTER_CRITICAL(&g_trava);
    g_pedido_kbps = kbps;
    g_pedido_escuta = somente_escuta;
    g_pedido = true;
    portEXIT_CRITICAL(&g_trava);
}

bool can_ler(can_quadro_t *q, uint32_t espera_ms)
{
    return xQueueReceive(g_fila, q, pdMS_TO_TICKS(espera_ms)) == pdTRUE;
}

void can_estado(can_estado_t *e)
{
    portENTER_CRITICAL(&g_trava);
    *e = g_est;
    portEXIT_CRITICAL(&g_trava);
    e->recebidos = g_recebidos;
    e->perdidos_fila = g_perdidos_fila;
}

void can_zerar_contadores(void)
{
    g_recebidos = 0;
    g_perdidos_fila = 0;
    g_pedido_zerar = true;     /* a tarefa_rx guarda a base dos contadores do driver */
}
