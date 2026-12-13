# ECU FSAE – SEMB

Unidade de controle (VCU) para o carro elétrico FSAE da equipe. Lê o pedal e as entradas digitais, executa a sequência de **Ready to Drive**, comanda o inversor **Sevcon Gen4 Size 6** via CANopen, coleta dados do **BMS EMUS G1** e grava a telemetria em cartão SD.

- MCU: STM32G431KB (bancada: NUCLEO-G431KB; produção: chip soldado)
- Firmware: C bare-metal (registradores, sem HAL)
- PCB: Altium Designer

## Marcos

| Data | Entrega |
|---|---|
| 07/12/2026 | Mapa CAN do Sevcon levantado, esquemático da placa de bancada, compras feitas |
| 14/12/2026 | Placa de bancada montada; firmware com CAN, pedal, RTD, SD |
| 19/12/2026 | **Apresentação:** placa de bancada funcionando + esquemático da placa definitiva |
| ~20/01/2027 | Pedido da placa SMD na JLCPCB (antes do Ano Novo Chinês, 06/02) |
| Fev/2027 | Placa definitiva entregue |

## Estrutura

```
docs/                 Arquitetura, mapa CAN, Ready to Drive, guias
hardware/bancada/     Projeto Altium da placa de face simples (com a Nucleo)
hardware/producao/    Projeto Altium da placa SMD
firmware/ecu/         Firmware bare-metal da ECU (STM32G431)
firmware/sniffer/     Sniffer CAN para levantar o mapa do Sevcon/EMUS
firmware/display/     Firmware do display (16x2 agora; Waveshare 7" depois)
tools/                Scripts: sniffer CAN, conversão dos logs do SD
```

## Documentos

- [Arquitetura](docs/arquitetura.md)
- [Mapa CAN](docs/mapa-can.md)
- [Ready to Drive e segurança do pedal](docs/ready-to-drive.md)
- [Guia do sniffer do Sevcon](docs/sniffer-sevcon.md)
- [Lista de compras da bancada](hardware/bancada/bom-bancada.md)
