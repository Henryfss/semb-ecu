# Mapa CAN

> Status: **rascunho**. Os valores marcados com ⚠ precisam ser confirmados com o sniffer (ver [sniffer-sevcon.md](sniffer-sevcon.md)) e com o software de configuração de cada equipamento (DVT da Sevcon, EMUS Control Panel).

## Parâmetros do barramento

| Parâmetro | Valor |
|---|---|
| Bitrate | 500 kbit/s ⚠ |
| Ponto de amostragem | 87,5 % |
| Terminação | 120 Ω em cada extremidade física (uma no Sevcon, outra na ponta oposta) |
| Cabo | Par trançado, impedância 120 Ω |

## Nós

| Nó | Protocolo | ID / Node ID | Formato |
|---|---|---|---|
| Sevcon Gen4 | CANopen (CiA 301 / 402) | Node ID 1 ⚠ | 11 bits |
| ECU (este projeto) | CANopen mestre NMT simplificado | Node ID 0x10 | 11 bits |
| EMUS G1 | Protocolo próprio EMUS | Base 0x19B5 ⚠ | 29 bits (estendido) |

## Mensagens CANopen com o Sevcon (Node ID = N)

| COB-ID | Direção | Conteúdo | Período |
|---|---|---|---|
| 0x000 | ECU → todos | NMT: `01 00` = Start (operational) | Na partida |
| 0x080 | ECU → todos | SYNC (se o Sevcon estiver configurado para PDO síncrono) ⚠ | 10 ms |
| 0x200 + N | ECU → Sevcon | RPDO1: controlword (0x6040) + torque alvo (0x6071) ⚠ | 10 ms |
| 0x180 + N | Sevcon → ECU | TPDO1: statusword, rotação, torque real ⚠ | 10–20 ms |
| 0x280 + N | Sevcon → ECU | TPDO2: tensão do barramento DC, corrente, temperaturas ⚠ | 100 ms |
| 0x080 + N | Sevcon → ECU | EMCY: códigos de falha | Em evento |
| 0x700 + N | Sevcon → ECU | Heartbeat | 100–1000 ms ⚠ |
| 0x710 | ECU → todos | Heartbeat da ECU | 1000 ms |

O mapeamento real dos PDOs do Sevcon é definido no DVT. A forma mais segura é **ler o mapeamento atual com o DVT** e só então fixar esta tabela.

## Mensagens do EMUS G1

O EMUS transmite dados periódicos (tensões das células, temperaturas, corrente, SOC, flags de proteção) em IDs estendidos a partir da base configurada. A lista exata de IDs e o layout dos bytes estão no documento *EMUS BMS CAN Protocol* do fabricante. ⚠ Baixar o PDF e preencher:

| ID estendido | Conteúdo | Usado pela ECU para |
|---|---|---|
| ⚠ | Status geral / flags de proteção | Bloquear RTD, log |
| ⚠ | Tensão total, corrente, SOC | LCD, log |
| ⚠ | Temperatura máx/mín das células | Log, derating |
| ⚠ | Tensão máx/mín das células | Log |

## Mensagens próprias da ECU

| ID | Conteúdo | Período |
|---|---|---|
| 0x500 | Estado RTD, APPS1 %, APPS2 %, freio %, flags de falha | 20 ms |
| 0x501 | Torque pedido, contador de mensagens | 20 ms |

Essas mensagens servem para o display Waveshare (futuro) e para qualquer data logger externo ler o estado da ECU sem mudar o firmware.
