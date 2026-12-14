# Demonstração de bancada

O ESP32 escuta os quadros CAN da ECU (Blue Pill) e os mostra no monitor serial. Testada em 14/12/2026: os três quadros da ECU (`0x500`, `0x601` e `0x710`) chegaram, cerca de 71 por segundo.

## Limites

- **25 kbit/s**, e não 500: o módulo MCP2551 usado no ESP32 é lento demais.
- A ECU fica no **autoteste do bxCAN** (loopback): transmite sem esperar confirmação (ACK) de outro aparelho.
- O ESP32 só escuta. Isto **não** testa a ECU recebendo quadros nem o Sevcon.

## Como rodar (PowerShell)

Ligação em [pinagem.md](../../docs/pinagem.md). Gravar o ESP32 uma vez: `pio run -t upload`. Depois:

1. `powershell -ExecutionPolicy Bypass -File preparar.ps1`: põe a ECU no modo da demonstração pelo ST-Link, só na memória. Repetir sempre que ela for religada.
2. `pio device monitor`

Para voltar ao normal, desligue e religue a ECU, ou rode `preparar.ps1 normal`.

Os endereços de memória em `ecu.sh` valem para a compilação atual da ECU. Se o firmware mudar, confira com `arm-none-eabi-nm`.