# ECU FSAE – Sistemas Embarcados
Contribuintes do Projeto:
Henry Felipe - 12521ECP021
Leonardo Willy - 12411EBI019
Alexandre Tolentino - 12411EEL016
Orientador: Daniel Pereira

Engine Control Unit (ECU) para o carro elétrico FSAE - Tadarida Eletric Racing 2027: Lê o pedal e entradas digitais, executa a sequência de **Ready to Drive**, comanda o inversor **Sevcon Gen4 Size 6** via CANopen, coleta dados do **BMS EMUS G1** e do Inversor, gravando a telemetria em cartão SD.

Software para Design de PCB: Altium Designer
Bancada:
- MCU: Blue Pill (STM32F103C8); o firmware também compila para a NUCLEO-G431KB
- Firmware: C bare-metal (Controle de registradores, sem uso de HAL)

Projeto Final - FSAE:
- U-Blox m8n (GPS)
- Chip dedicado STM32G431KB
- GY-521 (Acelerômetro|Giroscópio)
- Waveshare-ESP32-S3 (Display Gráfico CAN)


| Data | Entrega |
|---|---|
| 07/12/2026 | Mapa CAN do Sevcon levantado, esquemático da placa de bancada, compras feitas |
| 14/12/2026 | **Apresentação** Placa de bancada montada; firmware com CAN, pedal, SDCard |
| 16/12/2026 | Esquemático da placa definitiva + adição de novas funcionalidades |
| 28/01/2027 | Pedido da placa SMD na JLCPCB |
| Março/2027 | Placa definitiva em mãos |

## Estrutura

```
docs/                 Arquitetura, Mapa CAN, Lógica Ready to Drive, Guias
hardware/producao/    Projeto Altium - Placa SMD
firmware/ecu/         Firmware bare-metal da ECU (STM32F103 ou STM32G431)
firmware/sniffer/     Sniffer CAN para levantar o mapa do Sevcon/EMUS usando ESP32
firmware/demo-bancada/ ESP32 mostrando os quadros da ECU no monitor serial
firmware/display/     Firmware do display (16x2 agora; Waveshare 7" para Projeto Final)
tools/                Scripts: sniffer CAN, conversão dos logs do SD
```

## Documentos

- [Arquitetura](docs/arquitetura.md)
- [Pinagem da bancada (Blue Pill)](docs/pinagem.md)
- [Mapa CAN](docs/mapa-can.md)
- [Ready to Drive e segurança do pedal](docs/ready-to-drive.md)
- [Guia do sniffer do Sevcon](docs/sniffer-sevcon.md)
- [Lista de compras da bancada](hardware/bancada/bom-bancada.md)
