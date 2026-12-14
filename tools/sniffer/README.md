# Sniffer CAN (NUCLEO-G431KB)

Firmware bare-metal (só registradores, sem HAL) que imprime pela serial todo quadro CAN recebido, com dica de decodificação CANopen (heartbeat, PDO, EMCY, SDO). Serve para levantar o mapa CAN do Sevcon e, depois, do EMUS.

O mesmo código de FDCAN (`can_init` e a interrupção) vai ser a base do driver CAN da ECU.

## Dependências

- `arm-none-eabi-gcc` (GNU Arm Embedded Toolchain)
- Cabeçalhos CMSIS da ST e da ARM:

```bash
cd firmware/lib
git clone --depth 1 https://github.com/STMicroelectronics/cmsis_device_g4.git
git clone --depth 1 https://github.com/STMicroelectronics/cmsis_core.git
```

- Para gravar: STM32CubeProgrammer (ou arrastar o `.bin` para o drive `NOD_G431KB` que aparece ao ligar a Nucleo).

## Compilar e gravar

```bash
cd firmware/sniffer
make          # gera build/sniffer.bin (~3 KB)
make flash    # grava via STM32_Programmer_CLI
```

## Ligação

| Nucleo | Transceiver |
|---|---|
| PA12 (FDCAN1_TX) | TX / CTX / D |
| PA11 (FDCAN1_RX) | RX / CRX / R |
| 3V3 | VCC (SN65HVD230) |
| GND | GND |

> Conferir no manual da Nucleo-32 (UM2397) em quais pinos do conector PA11 e PA12 estão.

## Uso

Serial do ST-Link a **460800 baud**, 8N1. Teclas:

| Tecla | Ação |
|---|---|
| `1` `5` `2` `8` | 1 Mbit/s, 500k, 250k, 125k |
| `m` | Modo monitor liga/desliga (ver [guia](../../docs/sniffer-sevcon.md)) |
| `f` | Impressão dos quadros liga/desliga (fica só o status) |
| `r` | Zera contadores |

Exemplo de saída:

```
t=1532 701 [1] 7F  HEARTBEAT no=1 pre-operational
t=1540 081 [8] 00 10 01 00 00 00 00 00  EMCY no=1
# 500 kbit/s NORMAL | quadros/s=12 total=37 | TEC=0 REC=0 ultimo_erro=- | perdidos hw=0 sw=0
```

## Detalhes técnicos

- Clock: HSI16, sem PLL. O HSI tem ±1 % de tolerância, suficiente para bancada. Na ECU final usaremos o cristal (HSE) para o CAN.
- Bit timing: 16 tq por bit (SYNC 1 + SEG1 13 + SEG2 2), amostragem em 87,5 %, SJW 2.
- Recepção: Rx FIFO 0 sem filtros → interrupção `FDCAN1_IT0` → fila circular de 256 quadros → impressão no loop principal.
