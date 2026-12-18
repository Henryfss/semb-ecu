# TCU: mapa de ligações e lista de peças

Placa com STM32G431KB, CAN isolado, microSD, IMU e ligação para GPS externo, alimentada pelos **12 V da bateria de baixa tensão** do carro. Ela converte só para si: os outros aparelhos do carro recebem 12 V e convertem perto deles.

As ligações abaixo passaram por uma checagem automática: todo pino listado tem destino, nenhuma rede tem um ponto só, e somente PS1 e U3 tocam os dois lados da isolação. **O circuito ainda não foi montado nem testado.**

## Como usar no Altium

1. Abra **Panels > Manufacturer Part Search** e busque o código exato da lista.
2. Prefira resultados com **símbolo e footprint**. Clique com o botão direito e escolha **Place**.
3. Use as mesmas referências (U1, C3...) e os mesmos nomes de rede deste arquivo.
4. Compare o símbolo com a tabela pelo **número do pino**, não pela posição no desenho.
5. `GND` e `GND_ISO` são redes diferentes e nunca se unem. O mesmo vale para `+5V` e `+5V_ISO`.

O desenho está em `tcu-esquematico.pdf` e a lista para compra em `tcu-lista-de-pecas.xlsx`.

## Diferenças em relação à bancada

| Na bancada | Na placa | Motivo |
|---|---|---|
| ADuM1201 + TJA1050 | ISO1050 | Um chip só faz a isolação e a comunicação CAN |
| Sem IMU e sem GPS | LSM6DSV16X e NEO-M8N externo | Existem só na produção. O firmware da bancada deve funcionar sem eles |
| B0505S | UCC12051-Q1 | O ISO1050 pede de 4,75 a 5,25 V no lado isolado. O B0505S não regula a saída |

**Fonte isolada:** o UCC12051-Q1 garante de 4,8 a 5,2 V com 55 mA, dentro da faixa do ISO1050. Se faltar, o `UCC12050DVE` tem os mesmos pinos, mas garante só de 4,7 a 5,3 V. Meça `+5V_ISO` na primeira placa.

O ISO1050 continua em produção, mas a TI recomenda o ISO1042 para projetos novos. A pinagem precisa ser conferida antes de trocar um pelo outro.

## Entrada de 12 V

J1 -> fusível F1 -> diodo D4 (inversão) -> proteção de picos D1 e C19 -> conversor U4 (5 V) -> U1 (3,3 V).

- O conversor aceita de 6,5 a 36 V. Com 5 V na entrada, a placa não liga.
- D1 limita picos a 29,2 V, abaixo dos 36 V que o conversor aguenta.
- Na bancada, use uma fonte isolada de 9 a 12 V. U4 não é isolado; a isolação do Sevcon continua em PS1 e U3.

## IMU e GPS

**IMU (U5, LSM6DSV16X):** usa um SPI separado do cartão SD (SPI3). Prenda bem a placa, perto do centro de gravidade, e anote a direção dos eixos X e Y em relação ao carro.

**GPS:** módulo externo GY-NEO-M8N, ligado por cabo em J1.

| J1 | Rede | No módulo |
|---|---|---|
| 10 | `+3V3_GPS` | VCC |
| 11 | `GND` | GND |
| 12 | `GPS_RX_C` | RX |
| 13 | `GPS_TX_C` | TX |
| 14 | `GPS_PPS_C` | PPS, se existir |

- A loja informa de 2,7 a 3,6 V. Não ligue em 5 V.
- U6 alimenta só o GPS, para um curto no cabo não derrubar o `+3V3` da ECU.
- Confira os nomes gravados no módulo antes de montar o cabo: a loja não publica a pinagem.

## Conectores Ampseal

| | J1: alimentação e GPS | J5: Sevcon |
|---|---|---|
| Na placa, 90 graus | `776266-1`, 14 vias, preto | `776279-2`, 8 vias, natural |
| No cabo | `776273-1`, 14 vias, preto | `776286-2`, 8 vias, natural |

Os tamanhos são diferentes de propósito: um plugue não encaixa no conector do outro. Compre também os terminais `770854-1` (estanhados, fio de 20 a 16 AWG).

## Cuidados no PCB

- Sob PS1 e U3 não passa cobre em nenhuma camada, nem trilha, nem plano, nem via.
- Todo o lado isolado (`GND_ISO`, `+5V_ISO`, `CANH`, `CANL`, `CAN_TERM`) fica junto, longe do resto. Trate-o como alta tensão: no carro, ele está ligado ao B− do Sevcon.
- JP1 e J5 estão do lado isolado. Só mexa neles com o Sevcon desligado e descarregado.
- A distância mínima da barreira deve ser definida com quem responde pela alta tensão da equipe, pelo regulamento.
- J2 (ST-Link) só é usado com o Sevcon desconectado. Não alimente a placa por J1 e por J2 ao mesmo tempo.

## Lista de peças

Quantidades para **uma** placa.

| Código para buscar | Fabricante | Qtd | Referências | O que é |
|---|---|---|---|---|
| `776266-1` | TE Connectivity | 1 | J1 | Ampseal 14 vias, 90 graus, preto, estanhado |
| `MF-MSMF050/30X-2` | Bourns | 1 | F1 | Fusivel rearmavel 0,5 A 30 V, 1812 |
| `SS14-E3/61T` | Vishay | 1 | D4 | Diodo Schottky 40 V 1 A, SMA |
| `SMAJ18A` | Littelfuse | 1 | D1 | TVS 18 V unidirecional, SMA |
| `12105C106KAT2A` | KYOCERA AVX | 1 | C19 | 10 uF 50 V X7R 10% 1210 |
| `TSR 1-2450SM` | Traco Power | 1 | U4 | Conversor de 6,5 a 36 V para 5 V, 1 A, SMD |
| `12103C106KAT2A` | KYOCERA AVX | 8 | C1, C2, C5, C12, C13, C15, C22, C23 | 10 uF 25 V X7R 10% 1210 |
| `AP2112K-3.3TRG1` | Diodes Incorporated | 2 | U1, U6 | Regulador 3,3 V 600 mA, SOT-23-5 |
| `STM32G431KBT6` | STMicroelectronics | 1 | U2 | Microcontrolador, LQFP-32 |
| `KAF21BR71H104JM` | KYOCERA AVX | 11 | C3, C4, C6, C8, C11, C14, C16, C17, C18, C20, C21 | 100 nF 50 V X7R 5% 0805 |
| `0603YC105MAT2A` | KYOCERA AVX | 1 | C7 | 1 uF 16 V X7R 20% 0603 |
| `ABM8G-16.000MHZ-8-D2Y-T` | Abracon | 1 | Y1 | Cristal 16 MHz, CL 8 pF, 3,2 x 2,5 mm |
| `06035A6R8CAT2A` | KYOCERA AVX | 2 | C9, C10 | 6,8 pF 50 V C0G 0,25 pF 0603 |
| `CRCW060310K0FKEE` | Vishay | 7 | R1, R3, R4, R5, R6, R7, R8 | 10 k 1% 0603 |
| `CRCW06031K00FKEA` | Vishay | 1 | R2 | 1 k 1% 0603 |
| `LTST-C191KGKT` | Lite-On | 1 | D2 | LED verde 0603 |
| `61300511121` | Wurth Elektronik | 1 | J2 | Barra de pinos 1x5, 2,54 mm |
| `61300311121` | Wurth Elektronik | 1 | J3 | Barra de pinos 1x3, 2,54 mm |
| `104031-0811` | Molex | 1 | J4 | Soquete microSD com chave de deteccao |
| `UCC12051QDVERQ1` | Texas Instruments | 1 | PS1 | DC-DC isolado e regulado, 5 V para 5 V, 0,5 W, SOIC-16 largo |
| `ISO1050DWR` | Texas Instruments | 1 | U3 | Transceiver CAN isolado, SOIC-16 largo |
| `NUP2105LT1G` | onsemi | 1 | D3 | Protetor para barramento CAN, SOT-23 |
| `CRCW1206120RFKEA` | Vishay | 1 | R9 | 120 R 1% 1206 |
| `61300211121` | Wurth Elektronik | 1 | JP1 | Barra de pinos 1x2, 2,54 mm |
| `776279-2` | TE Connectivity | 1 | J5 | Ampseal 8 vias, 90 graus, natural, estanhado |
| `LSM6DSV16XTR` | STMicroelectronics | 1 | U5 | Acelerometro e giroscopio, LGA-14, 2,5 x 3 mm |
| `CRCW0603100RFKEA` | Vishay | 3 | R10, R11, R12 | 100 R 1% 0603 |
| `60900213421` | Wurth Elektronik | 1 | (JP1) | Jumper de encaixe 2,54 mm |

## Ligações, folha por folha

"NC" = não ligar: ponha um **No ERC** (Place > Directives) no pino.

### `Alimentacao.SchDoc`

**J1: 776266-1** (Entrada de 12 V e cabo do GPS)

| Pino | Nome | Rede |
|---|---|---|
| 1 | +12V | `VIN_12V` |
| 2 | - | `GND` |
| 3 | livre | NC |
| 4 | livre | NC |
| 5 | livre | NC |
| 6 | livre | NC |
| 7 | livre | NC |
| 8 | livre | NC |
| 9 | livre | NC |
| 10 | GPS VCC | `+3V3_GPS` |
| 11 | GPS GND | `GND` |
| 12 | GPS RX | `GPS_RX_C` |
| 13 | GPS TX | `GPS_TX_C` |
| 14 | GPS PPS | `GPS_PPS_C` |

**U4: TSR 1-2450SM** (Gera os 5 V da ECU. Não passe trilhas embaixo dele)

| Pino | Nome | Rede |
|---|---|---|
| 1 | +Vin | `VIN_P` |
| 5 | +Vout | `+5V` |
| 6 | NC | NC |
| 7 | GND | `GND` |
| 9 | GND | `GND` |
| 10 | NC | NC |

**U1: AP2112K-3.3TRG1** (Gera o 3,3 V da ECU)

| Pino | Nome | Rede |
|---|---|---|
| 1 | VIN | `+5V` |
| 2 | GND | `GND` |
| 3 | EN | `+5V` |
| 4 | NC | NC |
| 5 | VOUT | `+3V3` |

**Peças de dois terminais**

| Ref. | Peça | De | Para | Observação |
|---|---|---|---|---|
| F1 | Fusivel rearmavel 0,5 A 30 V, 1812 | `VIN_12V` | `VIN_F` | Fusível, em série |
| D4 | Diodo Schottky 40 V 1 A, SMA | `VIN_F` (anodo) | `VIN_P` (catodo) | Proteção contra inversão, em série. A faixa do diodo fica em VIN_P |
| D1 | TVS 18 V unidirecional, SMA | `VIN_P` (catodo) | `GND` (anodo) | A faixa do diodo fica em VIN_P |
| C19 | 10 uF 50 V X7R 10% 1210 | `VIN_P` | `GND` | Junto aos pinos 1 e 9 de U4 |
| C1 | 10 uF 25 V X7R 10% 1210 | `+5V` | `GND` | Junto à entrada de U1 |
| C2 | 10 uF 25 V X7R 10% 1210 | `+3V3` | `GND` | Junto à saída de U1 |

### `MCU.SchDoc`

**U2: STM32G431KBT6**

| Pino | Nome | Rede |
|---|---|---|
| 1 | VDD | `+3V3` |
| 2 | PF0-OSC_IN | `OSC_IN` |
| 3 | PF1-OSC_OUT | `OSC_OUT` |
| 4 | PG10-NRST | `NRST` |
| 5 | PA0 | NC |
| 6 | PA1 | NC |
| 7 | PA2 | `UART_TX` |
| 8 | PA3 | `UART_RX` |
| 9 | PA4 | `SD_CS` |
| 10 | PA5 | `SD_SCK` |
| 11 | PA6 | `SD_MISO` |
| 12 | PA7 | `SD_MOSI` |
| 13 | PB0 | `IMU_INT` |
| 14 | VSSA | `GND` |
| 15 | VDDA | `+3V3` |
| 16 | VSS | `GND` |
| 17 | VDD | `+3V3` |
| 18 | PA8 | `GPS_PPS` |
| 19 | PA9 | NC |
| 20 | PA10 | NC |
| 21 | PA11 | `CAN_RX` |
| 22 | PA12 | `CAN_TX` |
| 23 | PA13 | `SWDIO` |
| 24 | PA14 | `SWCLK` |
| 25 | PA15 | `IMU_CS` |
| 26 | PB3 | `IMU_SCK` |
| 27 | PB4 | `IMU_MISO` |
| 28 | PB5 | `IMU_MOSI` |
| 29 | PB6 | `GPS_RX` |
| 30 | PB7 | `GPS_TX` |
| 31 | PB8-BOOT0 | `LED` |
| 32 | VSS | `GND` |

**Y1: ABM8G-16.000MHZ-8-D2Y-T** (Bem perto dos pinos 2 e 3)

| Pino | Nome | Rede |
|---|---|---|
| 1 | cristal | `OSC_IN` |
| 2 | GND | `GND` |
| 3 | cristal | `OSC_OUT` |
| 4 | GND | `GND` |

**J2: 61300511121** (Conector do ST-Link)

| Pino | Nome | Rede |
|---|---|---|
| 1 | VDD | `+3V3` |
| 2 | SWCLK | `SWCLK` |
| 3 | GND | `GND` |
| 4 | SWDIO | `SWDIO` |
| 5 | NRST | `NRST` |

**J3: 61300311121** (Serial de depuração, 3,3 V)

| Pino | Nome | Rede |
|---|---|---|
| 1 | GND | `GND` |
| 2 | TX | `UART_TX` |
| 3 | RX | `UART_RX` |

**Peças de dois terminais**

| Ref. | Peça | De | Para | Observação |
|---|---|---|---|---|
| C3 | 100 nF 50 V X7R 5% 0805 | `+3V3` | `GND` | Colado no pino 1 de U2 |
| C4 | 100 nF 50 V X7R 5% 0805 | `+3V3` | `GND` | Colado no pino 17 de U2 |
| C5 | 10 uF 25 V X7R 10% 1210 | `+3V3` | `GND` | Perto de U2 |
| C6 | 100 nF 50 V X7R 5% 0805 | `+3V3` | `GND` | Colado no pino 15 (VDDA) |
| C7 | 1 uF 16 V X7R 20% 0603 | `+3V3` | `GND` | Junto ao pino 15 (VDDA) |
| C8 | 100 nF 50 V X7R 5% 0805 | `NRST` | `GND` | Junto ao pino 4 |
| C9 | 6,8 pF 50 V C0G 0,25 pF 0603 | `OSC_IN` | `GND` | Junto ao cristal |
| C10 | 6,8 pF 50 V C0G 0,25 pF 0603 | `OSC_OUT` | `GND` | Junto ao cristal |
| R1 | 10 k 1% 0603 | `LED` | `GND` | Mantém BOOT0 em nível baixo na partida |
| R2 | 1 k 1% 0603 | `LED` | `LED_A` | Limita a corrente do LED |
| D2 | LED verde 0603 | `LED_A` (anodo) | `GND` (catodo) | Acende em nível alto |

### `SD.SchDoc`

**J4: 104031-0811** (Números 9 a 14 conforme a biblioteca SamacSys. Em outra biblioteca podem mudar)

| Pino | Nome | Rede |
|---|---|---|
| 1 | DAT2 | `SD_DAT2` |
| 2 | DAT3/CD | `SD_CS` |
| 3 | CMD | `SD_MOSI` |
| 4 | VDD | `+3V3` |
| 5 | CLK | `SD_SCK` |
| 6 | VSS | `GND` |
| 7 | DAT0 | `SD_MISO` |
| 8 | DAT1 | `SD_DAT1` |
| 9 | carcaça | `GND` |
| 10 | carcaça | `GND` |
| 11 | carcaça | `GND` |
| 12 | chave de detecção | NC |
| 13 | chave de detecção | NC |
| 14 | carcaça | `GND` |

**Peças de dois terminais**

| Ref. | Peça | De | Para | Observação |
|---|---|---|---|---|
| R3 | 10 k 1% 0603 | `+3V3` | `SD_CS` |  |
| R4 | 10 k 1% 0603 | `+3V3` | `SD_MOSI` |  |
| R5 | 10 k 1% 0603 | `+3V3` | `SD_MISO` |  |
| R6 | 10 k 1% 0603 | `+3V3` | `SD_DAT1` |  |
| R7 | 10 k 1% 0603 | `+3V3` | `SD_DAT2` |  |
| C11 | 100 nF 50 V X7R 5% 0805 | `+3V3` | `GND` | Colado no pino 4 de J4 |
| C12 | 10 uF 25 V X7R 10% 1210 | `+3V3` | `GND` | Junto ao soquete |

### `CAN_Isolado.SchDoc`

**PS1: UCC12051QDVERQ1** (Atravessa a barreira. O datasheet manda ligar os pinos 6 a 8 e 10 a 12 ao terra do seu lado)

| Pino | Nome | Rede |
|---|---|---|
| 1 | EN | `+5V` |
| 2 | GNDP | `GND` |
| 3 | VINP | `+5V` |
| 4 | SYNC | `GND` |
| 5 | SYNC_OK | NC |
| 6 | NC | `GND` |
| 7 | NC | `GND` |
| 8 | NC | `GND` |
| 9 | GNDS | `GND_ISO` |
| 10 | NC | `GND_ISO` |
| 11 | NC | `GND_ISO` |
| 12 | NC | `GND_ISO` |
| 13 | SEL | `+5V_ISO` |
| 14 | VISO | `+5V_ISO` |
| 15 | GNDS | `GND_ISO` |
| 16 | GNDS | `GND_ISO` |

**U3: ISO1050DWR** (Atravessa a barreira)

| Pino | Nome | Rede |
|---|---|---|
| 1 | VCC1 | `+3V3` |
| 2 | GND1 | `GND` |
| 3 | RXD | `CAN_RX` |
| 4 | NC | NC |
| 5 | NC | NC |
| 6 | TXD | `CAN_TX` |
| 7 | GND1 | `GND` |
| 8 | GND1 | `GND` |
| 9 | GND2 | `GND_ISO` |
| 10 | GND2 | `GND_ISO` |
| 11 | NC | NC |
| 12 | CANL | `CANL` |
| 13 | CANH | `CANH` |
| 14 | NC | NC |
| 15 | GND2 | `GND_ISO` |
| 16 | VCC2 | `+5V_ISO` |

**D3: NUP2105LT1G** (Junto a J5)

| Pino | Nome | Rede |
|---|---|---|
| 1 | linha 1 | `CANH` |
| 2 | linha 2 | `CANL` |
| 3 | comum | `GND_ISO` |

**J5: 776279-2** (Sai para o Sevcon. Plugue natural 776286-2)

| Pino | Nome | Rede |
|---|---|---|
| 1 | CANH | `CANH` |
| 2 | CANL | `CANL` |
| 3 | GND_ISO | `GND_ISO` |
| 4 | livre | NC |
| 5 | livre | NC |
| 6 | livre | NC |
| 7 | livre | NC |
| 8 | livre | NC |

**Peças de dois terminais**

| Ref. | Peça | De | Para | Observação |
|---|---|---|---|---|
| C13 | 10 uF 25 V X7R 10% 1210 | `+5V` | `GND` | Colado nos pinos 3 e 2 de PS1 |
| C14 | 100 nF 50 V X7R 5% 0805 | `+5V` | `GND` | Colado nos pinos 3 e 2 de PS1 |
| C15 | 10 uF 25 V X7R 10% 1210 | `+5V_ISO` | `GND_ISO` | Colado nos pinos 14 e 15 de PS1 |
| C16 | 100 nF 50 V X7R 5% 0805 | `+5V_ISO` | `GND_ISO` | Colado nos pinos 14 e 15 de PS1 |
| C17 | 100 nF 50 V X7R 5% 0805 | `+3V3` | `GND` | Entre os pinos 1 e 2 de U3 |
| C18 | 100 nF 50 V X7R 5% 0805 | `+5V_ISO` | `GND_ISO` | Entre os pinos 16 e 15 de U3 |
| R8 | 10 k 1% 0603 | `+3V3` | `CAN_TX` | Mantém o barramento livre enquanto o STM32 inicia |
| R9 | 120 R 1% 1206 | `CANH` | `CAN_TERM` | Terminação, em série com JP1 |
| JP1 | Barra de pinos 1x2, 2,54 mm | `CAN_TERM` (pino 1) | `CANL` (pino 2) | Com o jumper: terminação ligada |

### `Sensores.SchDoc`

**U5: LSM6DSV16XTR** (IMU. Solde também os pinos sem ligação)

| Pino | Nome | Rede |
|---|---|---|
| 1 | SDO | `IMU_MISO` |
| 2 | SDx | `GND` |
| 3 | SCx | `GND` |
| 4 | INT1 | `IMU_INT` |
| 5 | Vdd_IO | `+3V3` |
| 6 | GND | `GND` |
| 7 | GND | `GND` |
| 8 | Vdd | `+3V3` |
| 9 | INT2 | NC |
| 10 | OCS_Aux | NC |
| 11 | SDO_Aux | NC |
| 12 | CS | `IMU_CS` |
| 13 | SCL | `IMU_SCK` |
| 14 | SDA | `IMU_MOSI` |

**U6: AP2112K-3.3TRG1** (Alimenta só o GPS. Um curto no cabo não derruba o +3V3 da ECU)

| Pino | Nome | Rede |
|---|---|---|
| 1 | VIN | `+5V` |
| 2 | GND | `GND` |
| 3 | EN | `+5V` |
| 4 | NC | NC |
| 5 | VOUT | `+3V3_GPS` |

**Peças de dois terminais**

| Ref. | Peça | De | Para | Observação |
|---|---|---|---|---|
| C20 | 100 nF 50 V X7R 5% 0805 | `+3V3` | `GND` | Colado no pino 8 de U5 |
| C21 | 100 nF 50 V X7R 5% 0805 | `+3V3` | `GND` | Colado no pino 5 de U5 |
| C22 | 10 uF 25 V X7R 10% 1210 | `+5V` | `GND` | Junto à entrada de U6 |
| C23 | 10 uF 25 V X7R 10% 1210 | `+3V3_GPS` | `GND` | Junto à saída de U6 |
| R10 | 100 R 1% 0603 | `GPS_RX` | `GPS_RX_C` | Junto a J1. Vai ao RX do módulo |
| R11 | 100 R 1% 0603 | `GPS_TX` | `GPS_TX_C` | Junto a J1. Vem do TX do módulo |
| R12 | 100 R 1% 0603 | `GPS_PPS` | `GPS_PPS_C` | Junto a J1. Opcional, só se o módulo tiver PPS |

## Conferência: todos os pontos de cada rede

Compare com o painel **Navigator** do Altium, depois de Project > Validate.

| Rede | Pontos (referência.pino) |
|---|---|
| `+3V3` | U1.5, C2.1, U2.1, U2.15, U2.17, C3.1, C4.1, C5.1, C6.1, C7.1, J2.1, J4.4, R3.1, R4.1, R5.1, R6.1, R7.1, C11.1, C12.1, U3.1, C17.1, R8.1, U5.5, U5.8, C20.1, C21.1 |
| `+3V3_GPS` | J1.10, U6.5, C23.1 |
| `+5V` | U4.5, C1.1, U1.1, U1.3, PS1.1, PS1.3, C13.1, C14.1, U6.1, U6.3, C22.1 |
| `+5V_ISO` | PS1.13, PS1.14, C15.1, C16.1, U3.16, C18.1 |
| `CANH` | U3.13, D3.1, R9.1, J5.1 |
| `CANL` | U3.12, D3.2, JP1.2, J5.2 |
| `CAN_RX` | U2.21, U3.3 |
| `CAN_TERM` | R9.2, JP1.1 |
| `CAN_TX` | U2.22, U3.6, R8.2 |
| `GND` | J1.2, J1.11, D1.A, C19.2, U4.7, U4.9, C1.2, U1.2, C2.2, U2.14, U2.16, U2.32, C3.2, C4.2, C5.2, C6.2, C7.2, C8.2, Y1.2, Y1.4, C9.2, C10.2, R1.2, D2.K, J2.3, J3.1, J4.6, J4.9, J4.10, J4.11, J4.14, C11.2, C12.2, PS1.2, PS1.4, PS1.6, PS1.7, PS1.8, C13.2, C14.2, U3.2, U3.7, U3.8, C17.2, U5.2, U5.3, U5.6, U5.7, C20.2, C21.2, U6.2, C22.2, C23.2 |
| `GND_ISO` | PS1.9, PS1.10, PS1.11, PS1.12, PS1.15, PS1.16, C15.2, C16.2, U3.9, U3.10, U3.15, C18.2, D3.3, J5.3 |
| `GPS_PPS` | U2.18, R12.1 |
| `GPS_PPS_C` | J1.14, R12.2 |
| `GPS_RX` | U2.29, R10.1 |
| `GPS_RX_C` | J1.12, R10.2 |
| `GPS_TX` | U2.30, R11.1 |
| `GPS_TX_C` | J1.13, R11.2 |
| `IMU_CS` | U2.25, U5.12 |
| `IMU_INT` | U2.13, U5.4 |
| `IMU_MISO` | U2.27, U5.1 |
| `IMU_MOSI` | U2.28, U5.14 |
| `IMU_SCK` | U2.26, U5.13 |
| `LED` | U2.31, R1.1, R2.1 |
| `LED_A` | R2.2, D2.A |
| `NRST` | U2.4, C8.1, J2.5 |
| `OSC_IN` | U2.2, Y1.1, C9.1 |
| `OSC_OUT` | U2.3, Y1.3, C10.1 |
| `SD_CS` | U2.9, J4.2, R3.2 |
| `SD_DAT1` | J4.8, R6.2 |
| `SD_DAT2` | J4.1, R7.2 |
| `SD_MISO` | U2.11, J4.7, R5.2 |
| `SD_MOSI` | U2.12, J4.3, R4.2 |
| `SD_SCK` | U2.10, J4.5 |
| `SWCLK` | U2.24, J2.2 |
| `SWDIO` | U2.23, J2.4 |
| `UART_RX` | U2.8, J3.3 |
| `UART_TX` | U2.7, J3.2 |
| `VIN_12V` | J1.1, F1.1 |
| `VIN_F` | F1.2, D4.A |
| `VIN_P` | D4.K, D1.K, C19.1, U4.1 |
