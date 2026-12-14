// Quadros CAN de exemplo. Servem ao modo demonstracao da placa e aos testes no PC.
#pragma once
#include "dados.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { DEMO_PRONTO, DEMO_RODANDO, DEMO_AVISO, DEMO_FALHA, DEMO_TOTAL } demo_t;

// Relacao de uma simulacao da equipe (nao decidida) e raio SUPOSTO: so para o exemplo.
#define DEMO_CFG ((painel_cfg_t){ .relacao = 4.5f, .raio_pneu_m = 0.229f })

// Entrega ao decodificador os mesmos quadros que viriam do barramento.
void demo_alimentar(dados_t *d, demo_t qual, uint32_t agora_ms);

#ifdef __cplusplus
}
#endif
