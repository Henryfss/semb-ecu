# Guia: sniffer CAN do Sevcon

Objetivo: descobrir **bitrate, Node ID, mensagens que o Sevcon envia e o mapeamento dos PDOs** antes de escrever o firmware.

## Material

- NUCLEO-G431KB
- Transceiver (3,3 V, ex.: SN65HVD230. Se for 5 V como o TJA1050, alimentar com 5 V: o TX de 3,3 V costuma ser aceito, e PA11 é tolerante a 5 V, mas conferir no datasheet)
- Resistor de 120 Ω (se o Sevcon for a única outra ponta do barramento)
- Fonte de 12/24 V para a lógica do Sevcon (verificar a tensão no manual), **sem** alta tensão no barramento DC

## Ligação

```
Nucleo PA12 (FDCAN1_TX) ---> TX  transceiver
Nucleo PA11 (FDCAN1_RX) <--- RX  transceiver
3V3 / GND               ---> VCC / GND
transceiver CAN_H/CAN_L ---> CAN_H/CAN_L do Sevcon (conector de sinal)
120 Ω entre CAN_H e CAN_L na ponta da Nucleo
```

## Procedimento

1. Compilar e gravar o firmware em [`firmware/sniffer`](../firmware/sniffer/README.md).
2. Abrir a porta serial do ST-Link a **460800 baud** (PuTTY, Arduino Serial Monitor, `screen`...).
3. O sniffer começa em **500 kbit/s, modo NORMAL**. Trocar com as teclas `1` (1M), `5` (500k), `2` (250k), `8` (125k).
   - **Bitrate certo:** linhas de quadros chegando e `REC=0` na linha de status (`# ...`), que sai a cada segundo.
   - **Bitrate errado:** nenhum quadro, `REC` subindo e `ultimo_erro=stuff` ou `form`.
4. Identificar:
   - `HEARTBEAT no=N`: **N é o Node ID** do Sevcon
   - `TPDO1..4 no=N`: o que o Sevcon envia sozinho
   - `EMCY no=N`: falhas (anotar os bytes)
5. Copiar o log da serial para `tools/logs/` e preencher a tabela em [mapa-can.md](mapa-can.md).

### Por que modo NORMAL e não MONITOR?

Se o Sevcon é o único outro nó no barramento, **alguém precisa responder o ACK**. Em modo monitor a Nucleo fica calada, o Sevcon detecta erro de ACK, interrompe cada quadro com um quadro de erro e fica retransmitindo, e o sniffer não recebe nada válido. Em modo normal a Nucleo só envia o bit de ACK (nunca transmite quadros).

Use o modo monitor (tecla `m`) só quando já houver outro nó respondendo ACK, por exemplo com o EMUS ligado no mesmo barramento.

No bitrate errado, em modo normal, a Nucleo gera quadros de erro. Na bancada, sem alta tensão, isso é inofensivo: basta trocar o bitrate.

## Depois do sniffer

Com o DVT (software da Sevcon), conferir e anotar:
- Modo de controle (torque) e de onde vem o comando (CANopen)
- Mapeamento do RPDO que recebe o torque alvo
- Timeout de comunicação configurado
- Bitrate e Node ID (confirmar o que o sniffer achou)
