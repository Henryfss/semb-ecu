// Demonstracao de bancada: o ESP32 so escuta (nunca transmite) e mostra cada
// quadro no monitor serial. 25 kbit/s porque o modulo MCP2551 daqui e lento
// demais para 500 kbit/s. Antes, rodar preparar.ps1.
#include <Arduino.h>
#include "driver/twai.h"

static const char *significado(const twai_message_t &m) {
  if (m.identifier == 0x710) return "ECU operacional (heartbeat)";
  if (m.identifier == 0x500) return m.data[4] & 4 ? "estado: pedal sem leitura (sem Sevcon)" : "estado da ECU";
  if (m.identifier == 0x601 && m.data[2] == 0x26) return "pergunta ao Sevcon: acelerador em %";
  if (m.identifier == 0x601 && m.data[2] == 0x22) return "pergunta ao Sevcon: tensao do pedal";
  return "";
}

void setup() {
  Serial.begin(115200);
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(GPIO_NUM_25, GPIO_NUM_35, TWAI_MODE_LISTEN_ONLY);
  g.rx_queue_len = 64;
  twai_timing_config_t t = TWAI_TIMING_CONFIG_25KBITS();
  twai_filter_config_t f = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  twai_driver_install(&g, &t, &f);
  twai_start();
  Serial.println("\nESP32 escutando a ECU pelo CAN isolado, 25 kbit/s");
}

void loop() {
  static uint32_t total, por_s, ts, n500, n601;
  twai_message_t m;
  if (twai_receive(&m, pdMS_TO_TICKS(20)) == ESP_OK) {
    total++; por_s++;
    // 0x500 (50/s) e 0x601 (20/s) sao rapidos demais para ler: mostra 1 a cada 25 e 1 a cada 11
    bool mostra = true;
    if (m.identifier == 0x500) mostra = n500++ % 25 == 0;
    if (m.identifier == 0x601) mostra = n601++ % 11 == 0;
    if (mostra) {
      char b[32] = ""; int k = 0;
      for (int i = 0; i < m.data_length_code && i < 8; i++) k += sprintf(b + k, "%02X ", m.data[i]);
      Serial.printf("0x%03lX  %-24s  %s\n", (unsigned long)m.identifier, b, significado(m));
    }
  }
  if (millis() - ts >= 1000) {
    ts = millis();
    if (por_s) Serial.printf("---- %lu quadros/s, total %lu ----\n", (unsigned long)por_s, (unsigned long)total);
    else {
      twai_status_info_t s;
      twai_get_status_info(&s);
      static uint32_t antes;
      Serial.printf("---- SEM SINAL DA ECU ---- (erros %lu, RX %d)\n", (unsigned long)(s.bus_error_count - antes), digitalRead(35));
      antes = s.bus_error_count;
    }
    por_s = 0;
  }
}