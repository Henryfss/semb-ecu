// Hardware da Waveshare ESP32-S3-Touch-LCD-7: tela RGB, expansor CH422G e CAN.
#pragma once
#include <stdbool.h>
#include <stdint.h>

#include "driver/twai.h"
#include "lvgl.h"

lv_display_t *placa_iniciar_tela(void);     // tela pronta para o LVGL, luz de fundo apagada
void placa_luz(bool acesa);
void placa_iniciar_can(int kbps, bool somente_escuta);
bool placa_can_ler(twai_message_t *m, uint32_t espera_ms);   // recupera sozinho de bus-off
