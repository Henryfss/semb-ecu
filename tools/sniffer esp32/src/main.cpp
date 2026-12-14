/*
 * main.cpp - sniffer CAN para ESP32 (devkit comum) + transceiver 3,3 V.
 *
 * Só escuta: imprime cada quadro em CSV pela serial e, a cada RESUMO_MS,
 * um resumo decodificado pelo .dcf do Sevcon (linhas que começam com '#').
 *
 * Divisão do código:
 *   main.cpp       serial, teclado, LED (Arduino)          -> só ESP32
 *   can_esp32.cpp  controlador TWAI e fila de recepção     -> só ESP32
 *   lib/decode/    decodificação CANopen pelo .dcf          -> C puro, vai para o STM32
 */
#include <Arduino.h>

#include "can_esp32.h"
#include "config.h"
#include "decode.h"
#include "od.h"

static uint32_t g_kbps        = CAN_KBPS;
static bool     g_escuta      = CAN_SOMENTE_ESCUTA;
static bool     g_imprimir    = true;
static bool     g_decodificar = DECODIFICAR_CADA_QUADRO;

static uint32_t g_led_desliga;
static uint32_t g_resumo_ms, g_resumo_rx, g_resumo_erros;

/* ---------------------------------------------------------------------- */

static const char *nome_modo(bool escuta)
{
    return escuta ? "LISTEN-ONLY (sem ACK)" : "NORMAL (so ACK, sem transmitir)";
}

static void ajuda()
{
    char l[160];
    Serial.println();
    Serial.println("# === Sniffer CAN ESP32 - ECU FSAE / Sevcon Gen4 ===");
    snprintf(l, sizeof l, "# .dcf: %s | Sevcon no=%u | bitrate do .dcf: %u kbit/s",
             OD_DISP.arquivo, OD_DISP.node_id, OD_DISP.kbps);
    Serial.println(l);
    snprintf(l, sizeof l, "# pinos: TX=GPIO%d RX=GPIO%d | agora: %lu kbit/s, %s",
             PINO_CAN_TX, PINO_CAN_RX, (unsigned long)g_kbps, nome_modo(g_escuta));
    Serial.println(l);
    Serial.println("# teclas: 1=1M 5=500k 2=250k 8=125k | m=listen-only/normal | f=linhas on/off");
    Serial.println("#         d=decodificar cada quadro on/off | s=resumo agora | r=zera | h=ajuda");
    Serial.println("# CSV: t_us,id,dlc,dados (id em hex: 3 digitos = 11 bits, 8 = 29 bits)");
}

static void religar()
{
    can_reconfigurar(g_kbps, g_escuta);
    can_zerar_contadores();
    dec_zerar();
    g_resumo_rx = g_resumo_erros = 0;
    char l[120];
    snprintf(l, sizeof l, "# religando: %lu kbit/s, %s", (unsigned long)g_kbps, nome_modo(g_escuta));
    Serial.println(l);
    if (!g_escuta) {
        Serial.println("# ATENCAO: no modo NORMAL o ESP32 responde ACK e, se o bitrate estiver");
        Serial.println("# errado, gera quadros de erro no barramento. Use so na bancada.");
    }
    Serial.println(dec_csv_cabecalho());
}

static void imprimir_resumo()
{
    can_estado_t e;
    can_estado(&e);
    uint32_t agora = millis();
    uint32_t dt = agora - g_resumo_ms;
    uint32_t novos = e.recebidos - g_resumo_rx;
    uint32_t novos_erros = e.erros_barramento - g_resumo_erros;
    uint32_t taxa = dt ? (uint32_t)((uint64_t)novos * 1000u / dt) : 0;
    g_resumo_ms = agora;
    g_resumo_rx = e.recebidos;
    g_resumo_erros = e.erros_barramento;

    char l[512];
    snprintf(l, sizeof l,
             "# t=%lu s | %lu kbit/s %s | %s | quadros=%lu (%lu/s) | perdidos fila=%lu driver=%lu fifo=%lu"
             " | erros_barramento=%lu TEC=%lu REC=%lu",
             (unsigned long)(agora / 1000u), (unsigned long)e.kbps,
             e.somente_escuta ? "LISTEN-ONLY" : "NORMAL", e.estado ? e.estado : "?",
             (unsigned long)e.recebidos, (unsigned long)taxa, (unsigned long)e.perdidos_fila,
             (unsigned long)e.perdidos_driver, (unsigned long)e.perdidos_fifo,
             (unsigned long)e.erros_barramento, (unsigned long)e.tec, (unsigned long)e.rec);
    Serial.println(l);

    /* Dicas automáticas para a bancada */
    if (e.erro_driver && e.erro_driver[0]) {
        snprintf(l, sizeof l, "# ERRO ao ligar o TWAI: %s (confira PINO_CAN_TX/RX em config.h)", e.erro_driver);
        Serial.println(l);
    } else if (novos == 0 && novos_erros > 0) {
        Serial.println("# DICA: erros e nenhum quadro valido -> bitrate errado, CANH/CANL trocados,");
        Serial.println("#       ou ninguem dando ACK (Sevcon sozinho no barramento: tecla m)");
    } else if (novos == 0) {
        Serial.println("# DICA: barramento em silencio -> Sevcon sem alimentacao na chave (key switch),");
        Serial.println("#       fio solto, transceiver sem 3V3 ou RX/TX trocados no ESP32");
    }
    if (e.perdidos_fila || e.perdidos_driver || e.perdidos_fifo) {
        Serial.println("# DICA: houve perda -> a serial nao deu conta: tecla d (desliga decodificacao),");
        Serial.println("#       tecla f (so resumo) ou aumente SERIAL_BAUD em config.h");
    }

    for (unsigned i = 0; dec_resumo(i, l + 2, sizeof l - 2); i++) {
        l[0] = '#';
        l[1] = ' ';
        Serial.println(l);
    }
}

/* Uma linha por quadro: CSV e, se ligado, a decodificação entre aspas */
static void imprimir_quadro(const can_quadro_t *q)
{
    char l[512];
    size_t n = dec_csv(q, l, sizeof l);
    if (g_decodificar) {
        l[n++] = ',';
        l[n++] = '"';
        size_t m = dec_texto(q, l + n, sizeof l - n - 1);        /* -1: espaço para a aspa final */
        if (m == 0) {                                             /* fora do .dcf */
            l[n++] = '?';
            m = dec_palpite(q, l + n, sizeof l - n - 1);
        }
        n += m;
        l[n++] = '"';
        l[n] = '\0';
    }
    Serial.write((const uint8_t *)l, n);
    Serial.write("\r\n");
}

static void teclado()
{
    while (Serial.available()) {
        int c = Serial.read();
        switch (c) {
        case '1': g_kbps = 1000; religar(); break;
        case '5': g_kbps = 500;  religar(); break;
        case '2': g_kbps = 250;  religar(); break;
        case '8': g_kbps = 125;  religar(); break;
        case 'm': g_escuta = !g_escuta; religar(); break;
        case 'f':
            g_imprimir = !g_imprimir;
            Serial.println(g_imprimir ? "# linhas por quadro: LIGADAS" : "# linhas por quadro: DESLIGADAS (so resumo)");
            break;
        case 'd':
            g_decodificar = !g_decodificar;
            Serial.println(g_decodificar ? "# decodificacao por quadro: LIGADA (5a coluna)"
                                         : "# decodificacao por quadro: DESLIGADA (so CSV cru)");
            break;
        case 's': imprimir_resumo(); break;
        case 'r':
            can_zerar_contadores();
            dec_zerar();
            g_resumo_rx = g_resumo_erros = 0;
            Serial.println("# contadores zerados");
            break;
        case '\r': case '\n': case ' ': break;
        default: ajuda(); break;
        }
    }
}

/* ---------------------------------------------------------------------- */

void setup()
{
    Serial.begin(SERIAL_BAUD);
#if PINO_LED >= 0
    pinMode(PINO_LED, OUTPUT);
#endif
    delay(200);
    dec_iniciar();
    ajuda();
    if (!can_iniciar(PINO_CAN_TX, PINO_CAN_RX, g_kbps, g_escuta)) {
        Serial.println("# ERRO: sem memoria para criar a fila/tarefa do CAN");
    }
    Serial.println(dec_csv_cabecalho());
    g_resumo_ms = millis();
}

void loop()
{
    /* Até 32 quadros por volta, para o teclado e o resumo não ficarem esperando */
    can_quadro_t q;
    for (int i = 0; i < 32 && can_ler(&q, i == 0 ? 2 : 0); i++) {
        dec_registrar(&q);
#if PINO_LED >= 0
        digitalWrite(PINO_LED, HIGH);
        g_led_desliga = millis() + 30;
#endif
        if (g_imprimir) imprimir_quadro(&q);
    }
#if PINO_LED >= 0
    if ((int32_t)(millis() - g_led_desliga) >= 0) digitalWrite(PINO_LED, LOW);
#endif

    teclado();

    if (millis() - g_resumo_ms >= RESUMO_MS) imprimir_resumo();
}
