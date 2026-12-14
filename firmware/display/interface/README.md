# Interface do painel (Waveshare 7")

> **Substituída.** Este é o primeiro estudo visual, em azul-escuro, que lê mal no sol. As telas e a tabela de sinais que valem estão em [`firmware/display-waveshare`](../../display-waveshare/README.md).

Desenho para a **ESP32-S3-Touch-LCD-7** (800 × 480, CAN na placa). A versão **7B** tem 1024 × 600: se for ela, o layout precisa ser refeito nessa proporção.

| Arquivo | O que é |
|---|---|
| `painel.html` | desenho em vetor; abra com `?estado=rodando`, `pronto` ou `alerta` |
| `exportar.ps1` | gera os PNG com o Chrome |
| `painel-*-800x480.png` | pixel a pixel da tela |
| `painel-*-grande.png` | 2400 × 1440, para apresentação |

**Os valores mostrados são exemplos, não medições.** Eles são coerentes entre si: 4180 rpm × 56 N·m = 24,5 kW.

## De onde vem cada informação

| Na tela | Sinal | Escala | Situação |
|---|---|---|---|
| Tensão | Sevcon `0x481`, bytes 0–1 (5100h:3, tensão do capacitor) | 0,0625 V | no .dcf |
| Temp. do inversor | Sevcon `0x481`, byte 2 (5100h:4, dissipador) | 1 °C | no .dcf |
| Temp. do motor | Sevcon `0x381`, bytes 0–1 (4600h:3) | 1 °C | no .dcf |
| Torque | Sevcon `0x381`, bytes 2–3 (4602h:0Ch) | 0,0625 N·m | no .dcf |
| Rotação | Sevcon `0x444`, bytes 0–3 (606Ch) | 1 rpm | no .dcf |
| Potência | calculada: torque × rpm ÷ 9549 (mecânica, em kW) | | calculada |
| Velocidade | calculada: rpm ÷ relação × perímetro do pneu | | **falta** fixar relação e pneu |
| RTD, freio, acelerador, falha APPS | ECU `0x500` | | **falta** fixar os bytes |
| Carga (%), temp. máx. e tensão mín. de célula, falha BMS | EMUS G1 | | **falta** o mapa CAN do EMUS |
| Falha IMD | sem mensagem CAN definida | | **falta** definir (ECU lê e publica) |
| CAN | o próprio painel: heartbeat `0x701` e `0x710` em dia | | regra do firmware |

Velocidade de exemplo: relação 4,5 (da simulação, não decidida) e raio de 0,229 m (**suposto**).

## Escalas e limites

- **Anel de potência:** 0 a 48 kW; a marca branca é a potência nominal, 22 kW (datasheet CIRCE MS2223).
- **Barra de rotação:** 0 a 7500 rpm (datasheet).
- **Célula:** limite de 60 °C (EV.8.5.2). O aviso em 55 °C é uma proposta.
- **Motor:** máximo de 130 °C (datasheet). O aviso em 110 °C é uma proposta.
- **Inversor:** limite de aviso a definir.

## Regras que o desenho segue

- **EV.10.6.2:** a tela "pronto" mostra as três condições simultâneas do RTD (tração ativa, freio, botão). O display só informa; quem decide é a ECU.
- **EV.8.3.6 e EV.8.6.6:** as luzes vermelhas "BMS" e "IMD" continuam obrigatórias, visíveis sob sol forte. Os pontos no topo da tela são repetição e **não** foram pensados para substituí-las.

## Para o firmware (LVGL)

- O fundo com o morcego é uma imagem fixa, de cores chapadas (sem degradê, que faria faixas em RGB565).
- O anel é um `lv_arc`, as barras são `lv_bar` e os textos são `lv_label`.
- Fonte: Barlow (licença aberta OFL), a converter com o LVGL Font Converter nos tamanhos usados, incluindo `°`, `·`, `%` e acentos.
- Se um sinal parar de chegar, mostrar `--`, nunca o último valor.
