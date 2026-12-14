// Ajustes do painel. O resto do codigo nao precisa ser mexido.
#pragma once

#define TEMA TEMA_SOL               // TEMA_SOL (fundo branco) ou TEMA_NOITE (fundo preto)

// Velocidade = rotacao / relacao x perimetro do pneu.
// Com 0 a tela mostra "--": melhor sem numero do que com numero errado.
#define RELACAO_TRANSMISSAO 0.0f    // a definir (a simulacao usou 4,5)
#define RAIO_PNEU_M 0.0f            // a definir: medir o raio com o piloto no carro

#define CAN_KBPS 500                // igual ao .dcf do Sevcon; o EMUS precisa estar igual
// 1 = so escuta: um defeito no painel nao atrapalha o barramento. Precisa de outros dois nos.
// 0 = tambem confirma (ACK) os quadros. Use na bancada, se houver so o Sevcon e o painel.
#define CAN_SOMENTE_ESCUTA 1

#define DEMO_TROCA_MS 5000          // tempo de cada tela no modo demonstracao
