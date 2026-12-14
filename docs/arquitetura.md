# Arquitetura

## Diagrama de blocos

```
                        +-----------------------------+
 Pedal APPS1 (analog) ->| ADC                         |
 Pedal APPS2 (analog) ->| ADC                         |
 Sensor de freio      ->| ADC / GPIO                  |
 Botão RTD            ->| GPIO (High/Low, c/ filtro)  |
 Demais entradas H/L  ->| GPIO (via optoacoplador)    |        +------------------+
                        |        STM32G431KB          |--SPI-->| Cartão microSD   |
       Buzzer RTD    <--| GPIO -> MOSFET              |        +------------------+
       LEDs status   <--| GPIO                        |--I2C-->| LCD 16x2 (PCF8574)|
                        |                             |        +------------------+
                        |  FDCAN1                     |
                        +-------------+---------------+
                                      | TX/RX (3,3 V)
                               +------+------+
                               | Transceiver |
                               +------+------+
                                      | CAN_H / CAN_L
   120 Ω ===+=================+=======+==============+=== 120 Ω
            |                 |                      |
      Sevcon Gen4        EMUS G1 BMS          (futuro: display
      (inversor)                               Waveshare via TWAI)
```

## Decisões

| Tema | Decisão | Motivo |
|---|---|---|
| Barramento CAN | **1 barramento** para inversor, BMS e ECU | O G431 tem só um FDCAN. A ocupação fica bem abaixo de 30% a 500 kbit/s. |
| Bitrate | 500 kbit/s (a confirmar com o sniffer) | O EMUS e o Sevcon precisam estar na mesma velocidade; os dois são configuráveis. |
| 2º barramento | Avaliar no esquemático definitivo: MCP2515 por SPI ou migrar para STM32G474 (3 FDCAN) | Isola falhas do BMS do inversor. |
| Telemetria | Somente SD por enquanto | Sem rádio até o fim de dezembro. LoRa fica como opção para 2027. |
| Display | LCD 16x2 I2C para a apresentação | Waveshare 7" fica para janeiro. |
| Firmware | Bare-metal, loop principal com tick de 1 ms (SysTick) e tarefas periódicas | Simples, determinístico e fácil de explicar para a banca. |

## Tarefas do firmware (loop cooperativo)

| Período | Tarefa |
|---|---|
| 1 ms | Leitura do ADC (pedal, freio) com média móvel |
| 10 ms | Máquina de estados RTD, plausibilidade do APPS, envio do RPDO de torque ao Sevcon |
| 10 ms | Recepção CAN (interrupção grava em buffer; tarefa decodifica) |
| 100 ms | Grava bloco no SD (buffer duplo, 512 bytes) |
| 200 ms | Atualiza LCD |
| 1000 ms | Heartbeat da ECU no CAN |

## Pinagem preliminar (NUCLEO-G431KB)

> A bancada montada usa a Blue Pill (STM32F103C8): ver [pinagem.md](pinagem.md). A tabela abaixo é a da Nucleo, para a placa definitiva.

> **Verificar** contra o manual UM2397 da Nucleo-32 antes de desenhar a placa. Os pinos marcados com * são compartilhados com algo na própria Nucleo (ex.: ponte de solda), conferir.

| Função | Pino STM32 | Observação |
|---|---|---|
| FDCAN1_RX / TX | PA11 / PA12 | AF9 |
| SPI1 SCK/MISO/MOSI | PA5 / PA6 / PA7 | Cartão SD |
| SD CS | PA4 | GPIO |
| I2C1 SCL / SDA | PA15 / PB7 | LCD 16x2 (via conversor de nível) |
| APPS1 / APPS2 | PA0 / PA1 | ADC1 |
| Sensor de freio | PB0 * | ADC1 |
| Botão RTD | PB4 | GPIO c/ pull-up + RC |
| Buzzer RTD | PB5 | GPIO -> MOSFET |
| USART2 TX/RX | PA2 / PA3 | Debug via ST-Link VCP |
