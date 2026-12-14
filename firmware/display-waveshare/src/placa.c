// Pinos e tempos: wiki e exemplos da Waveshare para a ESP32-S3-Touch-LCD-7.
#include "placa.h"

#include "driver/i2c_master.h"
#include "esp_heap_caps.h"
#include "esp_lcd_panel_ops.h"
#include "esp_lcd_panel_rgb.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define LARGURA 800
#define ALTURA 480

#define I2C_SDA 8
#define I2C_SCL 9
#define CAN_TX 20       // mesmos pinos do USB nativo: com o CAN ligado, grave e leia pela porta UART
#define CAN_RX 19

// CH422G: cada "endereco" I2C e um registrador
#define CH422G_MODO 0x24
#define CH422G_SAIDA 0x38
#define EX_TP_RST (1 << 1)
#define EX_LUZ (1 << 2)
#define EX_LCD_RST (1 << 3)
#define EX_SD_CS (1 << 4)
#define EX_CAN (1 << 5)     // alto = GPIO19/20 no transceptor CAN; baixo = USB

static const char *TAG = "placa";
static i2c_master_dev_handle_t ex_modo, ex_saida;
static uint8_t saidas = EX_TP_RST | EX_LCD_RST | EX_SD_CS | EX_CAN;
static esp_lcd_panel_handle_t lcd;

static void expansor(i2c_master_dev_handle_t dev, uint8_t v) {
    esp_err_t e = i2c_master_transmit(dev, &v, 1, 50);
    if (e != ESP_OK) ESP_LOGE(TAG, "CH422G nao respondeu: %s", esp_err_to_name(e));
}

static void iniciar_expansor(void) {
    i2c_master_bus_handle_t bus;
    i2c_master_bus_config_t cb = {
        .i2c_port = I2C_NUM_0, .sda_io_num = I2C_SDA, .scl_io_num = I2C_SCL,
        .clk_source = I2C_CLK_SRC_DEFAULT, .glitch_ignore_cnt = 7, .flags.enable_internal_pullup = true,
    };
    ESP_ERROR_CHECK(i2c_new_master_bus(&cb, &bus));
    i2c_device_config_t cd = { .dev_addr_length = I2C_ADDR_BIT_LEN_7, .device_address = CH422G_MODO, .scl_speed_hz = 100000 };
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &cd, &ex_modo));
    cd.device_address = CH422G_SAIDA;
    ESP_ERROR_CHECK(i2c_master_bus_add_device(bus, &cd, &ex_saida));

    expansor(ex_modo, 0x01);                        // EXIO como saida
    expansor(ex_saida, saidas & ~EX_LCD_RST);       // reset da tela
    vTaskDelay(pdMS_TO_TICKS(20));
    expansor(ex_saida, saidas);
    vTaskDelay(pdMS_TO_TICKS(120));
}

void placa_luz(bool acesa) {
    saidas = acesa ? saidas | EX_LUZ : saidas & ~EX_LUZ;
    expansor(ex_saida, saidas);
}

static void descarregar(lv_display_t *d, const lv_area_t *a, uint8_t *px) {
    esp_lcd_panel_draw_bitmap(lcd, a->x1, a->y1, a->x2 + 1, a->y2 + 1, px);   // copia para a PSRAM
    lv_display_flush_ready(d);
}

static uint32_t milis(void) { return (uint32_t)(esp_timer_get_time() / 1000); }

lv_display_t *placa_iniciar_tela(void) {
    iniciar_expansor();

    esp_lcd_rgb_panel_config_t c = {
        .clk_src = LCD_CLK_SRC_DEFAULT,
        .timings = {
            .pclk_hz = 16 * 1000 * 1000, .h_res = LARGURA, .v_res = ALTURA,
            .hsync_pulse_width = 4, .hsync_back_porch = 8, .hsync_front_porch = 8,
            .vsync_pulse_width = 4, .vsync_back_porch = 8, .vsync_front_porch = 8,
            .flags.pclk_active_neg = true,
        },
        .data_width = 16,
        .in_color_format = LCD_COLOR_FMT_RGB565,
        .num_fbs = 1,
        .bounce_buffer_size_px = LARGURA * 10,
        .hsync_gpio_num = 46, .vsync_gpio_num = 3, .de_gpio_num = 5, .pclk_gpio_num = 7, .disp_gpio_num = -1,
        .data_gpio_nums = {
            14, 38, 18, 17, 10,         // B3..B7
            39, 0, 45, 48, 47, 21,      // G2..G7
            1, 2, 42, 41, 40,           // R3..R7
        },
        .flags.fb_in_psram = true,
    };
    ESP_ERROR_CHECK(esp_lcd_new_rgb_panel(&c, &lcd));
    ESP_ERROR_CHECK(esp_lcd_panel_reset(lcd));
    ESP_ERROR_CHECK(esp_lcd_panel_init(lcd));

    lv_init();
    lv_tick_set_cb(milis);
    lv_display_t *d = lv_display_create(LARGURA, ALTURA);
    size_t tam = LARGURA * 40 * 2;                  // um doze avos da tela, em RAM interna
    void *buf = heap_caps_malloc(tam, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
    assert(buf);
    lv_display_set_buffers(d, buf, NULL, tam, LV_DISPLAY_RENDER_MODE_PARTIAL);
    lv_display_set_flush_cb(d, descarregar);
    return d;
}

void placa_iniciar_can(int kbps, bool somente_escuta) {
    twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX, CAN_RX, somente_escuta ? TWAI_MODE_LISTEN_ONLY : TWAI_MODE_NORMAL);
    g.tx_queue_len = 0;                             // o painel nunca transmite dados
    g.rx_queue_len = 64;
    twai_timing_config_t t = TWAI_TIMING_CONFIG_500KBITS();
    if (kbps == 250) t = (twai_timing_config_t)TWAI_TIMING_CONFIG_250KBITS();
    else if (kbps == 1000) t = (twai_timing_config_t)TWAI_TIMING_CONFIG_1MBITS();
    else if (kbps != 500) ESP_LOGE(TAG, "CAN_KBPS %d nao previsto: usando 500", kbps);
    twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
    ESP_ERROR_CHECK(twai_driver_install(&g, &t, &f));
    ESP_ERROR_CHECK(twai_start());
}

bool placa_can_ler(twai_message_t *m, uint32_t espera_ms) {
    if (twai_receive(m, pdMS_TO_TICKS(espera_ms)) == ESP_OK) return !m->rtr;
    twai_status_info_t s;
    if (twai_get_status_info(&s) == ESP_OK) {
        if (s.state == TWAI_STATE_BUS_OFF) twai_initiate_recovery();
        else if (s.state == TWAI_STATE_STOPPED) twai_start();
    }
    vTaskDelay(1);                                  // se receive falhar na hora, nao monopoliza a CPU
    return false;
}
