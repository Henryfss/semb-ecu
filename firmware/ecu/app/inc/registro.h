// Parte do firmware que nao depende do STM32: decodifica o CAN, e
// monta a linha do CSV e o quadro 0x500. Compila tambem no PC (tests/).
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef enum {
    S_RPM,          // Sevcon 0x444, rpm
    S_TORQUE,       // Sevcon 0x381, Nm x10
    S_TMOTOR,       // Sevcon 0x381, C
    S_VCAP,         // Sevcon 0x481, V x10 (tensao do barramento DC no inversor)
    S_TINV,         // Sevcon 0x481, C (dissipador)
    S_NMT,          // Sevcon 0x701, estado NMT (0x05 operacional, 0x7F pre-operacional)
    S_EMCY,         // Sevcon 0x081, ultimo codigo de falha
    S_PEDAL,        // Sevcon SDO 2620h, acelerador ja calibrado por ele, %
    S_ACEL_MV,      // Sevcon SDO 2220h, tensao na entrada do acelerador, mV
    S_SOC,          // EMUS, %
    S_VCEL_MIN,     // EMUS, mV
    S_TCEL_MAX,     // EMUS, C
    S_TOTAL
} sinal_t;

typedef struct {
    int32_t valor[S_TOTAL];
    uint32_t quando[S_TOTAL];   // ms da ultima recepcao
    bool visto[S_TOTAL];
    uint32_t quadros;           // quadros CAN recebidos desde o boot
} registro_t;

void registro_iniciar(registro_t *r);

// Retorna true se o quadro e um dos conhecidos.
bool registro_can(registro_t *r, uint32_t id, bool estendido, uint8_t dlc,
                  const uint8_t *d, uint32_t agora_ms);

// Valor ainda valido? (recebido ha menos de VALIDADE_MS)
bool registro_valido(const registro_t *r, sinal_t s, uint32_t agora_ms);

// Cabecalho e linhas do CSV. Retornam o tamanho escrito (sem o '\0').
size_t registro_cabecalho(char *buf, size_t tam);
size_t registro_linha(const registro_t *r, uint32_t agora_ms, char *buf, size_t tam);

// Quadro 0x500 lido pelo painel (layout PROPOSTO, ver README). Sem leitura valida do
// acelerador, manda 0 % e liga o bit de falha do pedal.
void registro_quadro_500(const registro_t *r, uint32_t agora_ms, uint8_t d[8]);

// Pedido SDO de leitura (upload expedito) de um objeto do Sevcon.
void sdo_pedido_leitura(uint16_t indice, uint8_t sub, uint8_t d[8]);
