# Mapa de pinagem da bancada

Placa: **Blue Pill (STM32F103C8)**. Os pinos da Blue Pill vêm do firmware (`firmware/ecu/bsp/bluepill/bsp_gpio.c`): mudou lá, mude aqui.

```
      LADO DA ECU (seguro)          BARREIRA          LADO DO SEVCON (isolado)

 SD ----- PA4 a PA7
 ST-Link- DIO, CLK    Blue Pill
 LED ---- PC13        PB9 (TX) ----> ADuM1201 ----> TX   TJA1050 ------ CANH
                      PB8 (RX) <----          <---- RX              --- CANL
                                                     |
 GND da ECU                         nunca unir      GND isolado
```

**GND da ECU e GND isolado nunca se encostam.** O GND isolado pode estar ligado ao B− do pack: trate tudo desse lado como alta tensão.

## Blue Pill

| Pino | Função | Liga em |
|---|---|---|
| PA4 | SD CS | CS do módulo SD |
| PA5 | SPI1 SCK | SCK do módulo SD |
| PA6 | SPI1 MISO | MISO do módulo SD |
| PA7 | SPI1 MOSI | MOSI do módulo SD |
| PB8 | CAN RX | ADuM1201 pino 2 (VOA) |
| PB9 | CAN TX | ADuM1201 pino 3 (VIB) |
| PA2 | Serial TX, 115200 (opcional) | RX de um conversor USB-serial de 3,3 V |
| PA13 (DIO) | SWDIO | SWDIO do ST-Link |
| PA14 (CLK) | SWCLK | SWCLK do ST-Link |
| PC13 | LED da placa | |
| PA11, PA12 | **Não usar** | São os dados da USB |

## Alimentação do lado da ECU

Use **uma fonte por vez**:

| Situação | Fonte | Onde há 5 V para o módulo SD |
|---|---|---|
| Gravar e depurar | 3.3V do ST-Link, USB da Blue Pill solta | Pino 5V do ST-Link |
| Rodar sozinha | USB da Blue Pill num powerbank, ST-Link desligado | Pino 5V da Blue Pill |

Módulo SD sem regulador (só 3,3 V) vai no 3.3V, nunca em 5 V.

## ADuM1201

| Pino | Nome | Liga em | Lado |
|---|---|---|---|
| 1 | VDD1 | 3.3V da Blue Pill | ECU |
| 2 | VOA (saída) | PB8 | ECU |
| 3 | VIB (entrada) | PB9 | ECU |
| 4 | GND1 | GND da Blue Pill | ECU |
| 5 | GND2 | GND isolado | Sevcon |
| 6 | VOB (saída) | TX do módulo CAN | Sevcon |
| 7 | VIA (entrada) | RX do módulo CAN | Sevcon |
| 8 | VDD2 | **5 V isolado** (o mesmo do módulo CAN) | Sevcon |

100 nF entre os pinos 1 e 4, e entre 8 e 5. Vale para o ADuM12**01**: no ADuM12**00** os sentidos são outros.

No adaptador roxo: V1, AO, BI, G1 são os pinos 1 a 4, e G2, BO, AI, V2 são os pinos 5 a 8 (O = saída, I = entrada).

## Alimentação do lado isolado

O módulo CAN usado é de **5 V (TJA1050)**: ele e o V2 do ADuM1201 usam os 5 V isolados direto, sem regulador. Com 3,3 V ele não funciona (testado). O módulo AMS1117 foi retirado: sem ele, medimos 5,05 V no VCC do TJA1050. Um SN65HVD230 precisaria dos 3,3 V do AMS1117, no módulo e no V2.

Há duas formas de obter os 5 V isolados:

- **A, pilhas próprias:** 4 pilhas AA em série dão cerca de 6 V, acima do limite do TJA1050 e do ADuM1201: só servem com um regulador de 5 V ou com o conjunto AMS1117 + SN65HVD230. Nada além do ADuM1201 atravessa a barreira. As pilhas ficam no potencial do Sevcon: dentro da caixa, sem tocar.
- **B, B0505S (montagem atual):**

| B0505S, 4 pinos (**conferir no datasheet da peça**) | Liga em | Lado |
|---|---|---|
| 1 (GND) | GND da ECU | ECU |
| 2 (VIN) | 5 V do lado da ECU | ECU |
| 3 (0V) | GND isolado | Isolado |
| 4 (+VO) | 5 V isolado | Isolado |

A barreira passa **entre os pinos 2 e 3**, a 2,54 mm um do outro.

## Barramento CAN

| Módulo TJA1050 | Liga em |
|---|---|
| VCC | 5 V isolado (4,75 a 5,25 V) |
| GND | GND isolado |
| TX | ADuM1201 pino 6 (BO) |
| RX | ADuM1201 pino 7 (AI) |
| CANH / CANL | CANH / CANL do outro nó |

120 Ω em cada ponta: com tudo desligado, cerca de 60 Ω entre CANH e CANL. Muitos módulos já trazem um resistor de 120 Ω.

## Sniffer ESP32 (só na bancada, nunca junto com o Sevcon)

| ESP32 | MCP2551 (5 V) |
|---|---|
| GPIO25 (TX) | TXD |
| GPIO35 (RX) | RXD, **por divisor**: 1 kΩ do RXD ao GPIO35 e 2 kΩ do GPIO35 ao GND |
| 5V | VDD |
| GND | VSS e RS |

CANH com CANH, CANL com CANL e GND do ESP32 no GND isolado. O ESP32 não é isolado: alimente-o por carregador ou powerbank, e retire-o antes de ligar o Sevcon.

## Testado na bancada em 14/12/2026

- A ECU ouve o próprio sinal a 500 kbit/s, passando pelo ADuM1201 e pelo TJA1050.
- O ESP32 leu os três quadros da ECU (0x500, 0x601 e 0x710), cerca de 71 por segundo, a 25 kbit/s e com a ECU em autoteste, sem ACK (ver firmware/demo-bancada). O módulo MCP2551 (HW-913) usado nele demora cerca de 20 µs para voltar ao repouso e não serviu para 500 kbit/s, nem conseguiu responder à ECU.
- **Ainda não testado:** a ECU receber quadros de outro aparelho, e a ligação com o Sevcon.

## Antes de ligar

1. GND da ECU contra GND isolado: **circuito aberto**.
2. TXD do módulo CAN contra GND isolado: não pode ser baixo (o módulo defeituoso deu 12 Ω).
3. 5 V isolado contra GND isolado: sem curto.

Sevcon (conector de 35 vias, pinos anotados no README do sniffer a partir do manual do Gen4): CANH no 13, CANL no 24 e GND isolado no B−. Confira no conector e no chicote antes de ligar.
