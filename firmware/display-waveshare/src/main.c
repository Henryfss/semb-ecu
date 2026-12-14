// Painel do piloto. Uma tarefa le o CAN; a principal desenha a tela.
#include "config.h"
#include "demo.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "placa.h"
#include "ui.h"

#define ATUALIZA_MS 50

static uint32_t milis(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

#if !MODO_DEMO
static dados_t recebidos;
static SemaphoreHandle_t trava;

static void tarefa_can(void *arg) {
    (void)arg;
    twai_message_t m;
    for (;;) {
        if (!placa_can_ler(&m, 100)) continue;
        uint8_t n = m.data_length_code > 8 ? 8 : m.data_length_code;
        xSemaphoreTake(trava, portMAX_DELAY);
        dados_receber(&recebidos, m.identifier, m.extd, m.data, n, milis());
        xSemaphoreGive(trava);
    }
}
#endif

void app_main(void) {
    static dados_t d;
    static painel_t p;
    dados_iniciar(&d);
    placa_iniciar_tela();
    ui_iniciar(TEMA, MODO_DEMO);

#if MODO_DEMO
    const painel_cfg_t cfg = DEMO_CFG;
    ESP_LOGI("painel", "modo DEMO: valores de exemplo, CAN desligado");
#else
    const painel_cfg_t cfg = { RELACAO_TRANSMISSAO, RAIO_PNEU_M };
    dados_iniciar(&recebidos);
    trava = xSemaphoreCreateMutex();
    placa_iniciar_can(CAN_KBPS, CAN_SOMENTE_ESCUTA);
    xTaskCreatePinnedToCore(tarefa_can, "can", 4096, NULL, 10, NULL, 0);
#endif

    bool luz = false;
    uint32_t ultima = milis() - ATUALIZA_MS;
    for (;;) {
        uint32_t t = milis();
        if (t - ultima >= ATUALIZA_MS) {
            ultima = t;
#if MODO_DEMO
            demo_alimentar(&d, (demo_t)(t / DEMO_TROCA_MS % DEMO_TOTAL), t);
#else
            xSemaphoreTake(trava, portMAX_DELAY);
            d = recebidos;
            xSemaphoreGive(trava);
#endif
            painel_montar(&d, &cfg, milis(), &p);
            ui_atualizar(&p);
        }
        uint32_t espera = lv_timer_handler();
        if (!luz) {                                 // acende so com a primeira imagem pronta
            lv_refr_now(NULL);
            placa_luz(true);
            luz = true;
        }
        vTaskDelay(pdMS_TO_TICKS(espera < 5 ? 5 : espera > 20 ? 20 : espera));
    }
}
