# Painel do piloto (Waveshare ESP32-S3-Touch-LCD-7)

Firmware em ESP-IDF + LVGL 9.2 para a placa de 7", 800 × 480. Lê o barramento CAN e nunca transmite dados.
Não serve para a versão **7B** (1024 × 600).

> **Isolação, antes de ligar no carro:** o CAN do Sevcon é referenciado ao B−. O transceptor da Waveshare **não é isolado**. Ligar a placa direto nesse par une a baixa tensão à alta (EV.7.5.1) e, com o cabo USB, chega ao notebook. O painel só entra no trecho do barramento que já está do lado isolado.

## Gravar

Use a porta USB-C marcada **UART**. A outra (USB) perde a função porque divide os pinos com o CAN.

Nesta pasta, no PowerShell:

```powershell
& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run -e demo -t upload
```

- `demo`: passa quatro telas com valores de exemplo, a cada 5 s. Não precisa de CAN. Mostra a etiqueta "DEMO".
- `carro`: lê o barramento de verdade.

Também há imagens completas em `binarios/`, para gravar no endereço `0x0` sem compilar.

## Antes de usar o modo `carro`

Em `src/config.h`:

| Ajuste | Valor atual | O que fazer |
|---|---|---|
| `RELACAO_TRANSMISSAO` e `RAIO_PNEU_M` | 0 | preencher; enquanto for 0, a velocidade mostra `--` |
| `CAN_SOMENTE_ESCUTA` | 1 | pôr 0 só na bancada, se houver apenas o Sevcon e o painel (sem ACK o Sevcon não completa o envio) |
| `TEMA` | `TEMA_SOL` | `TEMA_NOITE` para fundo preto |

A placa traz um resistor de terminação de 120 Ω ligado por jumper. Deixe-o só se o painel for uma ponta do barramento.

## De onde vem cada informação

| Na tela | Quadro | Origem |
|---|---|---|
| Temp. do motor, torque | `0x381` | .dcf do Sevcon |
| Tensão, temp. do inversor | `0x481` | .dcf do Sevcon |
| Rotação | `0x444` | .dcf do Sevcon |
| Falha do inversor | `0x081` (EMCY) | .dcf do Sevcon |
| Luz CAN | `0x701` (heartbeat) | .dcf do Sevcon |
| Temp. máxima de célula | `0x19B50008`, byte 1, base −100 °C | EMUS G1 CAN Protocol 3.2.3, p. 18 |
| Carga | `0x19B50500`, byte 6, 1 % | idem, p. 39 |
| Proteções e pedidos de redução | `0x19B50007`, bytes 0–4 | idem, p. 11 a 13 |
| RTD, pedais, falhas IMD e APPS | `0x500` | **proposta**, abaixo |
| Potência | torque × rpm ÷ 9549 (mecânica) | calculada |

No EMUS Control Panel, configure: base `0x19B5`, ID de 29 bits, 500 kbit/s e envio periódico das mensagens ("display messages"). O documento 3.2.3 vale para o firmware 2.17 da unidade; confira a versão de vocês.

### Proposta para o quadro `0x500` da ECU

O `docs/mapa-can.md` define o conteúdo, mas não os bytes. O painel espera:

| Byte | Conteúdo |
|---|---|
| 0 | bit 0: tração ativa; bit 1: freio acionado; bit 2: botão START; bit 3: RTD |
| 1 | APPS1, 0 a 100 % |
| 2 | APPS2, 0 a 100 % |
| 3 | freio, 0 a 100 % |
| 4 | falhas: bit 0 BMS; bit 1 IMD; bit 2 APPS |

Enviar a cada 20 ms. Depois de 300 ms sem esse quadro, o painel mostra `RTD --` e risca IMD e APPS.

## Dado velho nunca aparece como atual

Sevcon e ECU vencem em 300 ms, EMUS em 5 s. Depois disso o número vira `--`.
Nas luzes do topo, a **forma** muda junto com a cor: contorno = ok, cheio = falha, riscado = sem dado.

As luzes vermelhas físicas "BMS" e "IMD" continuam obrigatórias (EV.8.3.6 e EV.8.6.6).

## Leitura no sol

A tela tem 345 cd/m². Contraste **estimado** (vidro com 5 % de reflexão, suposto):

| Luz sobre a tela | Preto no branco | Rótulos da versão azul |
|---|---|---|
| 2 000 lux (bem coberta por um capô) | 11,7 : 1 | 5,1 : 1 |
| 20 000 lux (sombra aberta) | 2,1 : 1 | 1,6 : 1 |
| 100 000 lux (sol direto) | 1,2 : 1 | 1,1 : 1 |

O tema branco ajuda, mas **nenhuma cor resolve o sol direto com este brilho**. O que resolve, em ordem:

1. capô (viseira) em volta da tela e tela inclinada para não refletir o céu;
2. película antirreflexo fosca;
3. se ainda falhar no teste ao ar livre, uma tela de 1000 cd/m² ou mais.

Teste simples: grave o `demo`, leve a placa ao sol do meio-dia e leia sentado na posição do piloto.

## Testar sem a placa

O código das telas e da decodificação é C puro. No WSL:

```
make -C teste_pc -j8 teste
```

São 31 verificações, e as telas saem em `teste_pc/telas/`. `tools/telas_png.py` converte para PNG e refaz a conta do sol.

## Arquivos

| Caminho | Função |
|---|---|
| `lib/painel/dados.c` | quadros CAN → sinais com validade → alertas |
| `lib/painel/ui.c` | telas em LVGL |
| `lib/painel/demo.c` | quadros de exemplo |
| `src/placa.c` | tela RGB, expansor CH422G e CAN |
| `src/main.c` | uma tarefa lê o CAN, outra desenha |
| `tools/gera_fonte.py` | gera `fonte_*.c` a partir da Barlow (licença OFL) |

Avisos de 55 °C (célula) e 110 °C (motor) são **propostas**, no começo de `dados.c`.
