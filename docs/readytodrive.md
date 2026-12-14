# Ready to Drive e segurança do pedal

> As regras abaixo resumem o regulamento FSAE EV. **Conferir os números das regras e os valores na versão do regulamento da sua competição** (FSAE Brasil usa o regulamento FSAE Rules com adendos). Os valores aqui estão marcados como referência para o firmware.

## Máquina de estados

```
          +-------+   Sevcon heartbeat OK      +-----------+
 Reset -> | INIT  | -------------------------> |   IDLE    |
          +-------+   + BMS sem falha          +-----+-----+
                                                     |
                     Sevcon reporta barramento DC    |
                     carregado (TS ativo)            v
                                               +-----------+
                                               | TS_ACTIVE |<--------------+
                                               +-----+-----+               |
                                                     |                     |
                 freio pressionado + botão RTD       |                     |
                 + APPS < 5 % + sem falhas           v                     |
                                               +-----------+               |
                                               |  RTD_SOUND| buzzer 1–3 s  |
                                               +-----+-----+               |
                                                     | fim do som          |
                                                     v                     |
                                               +-----------+  TS desligado |
                                               |   READY   |---------------+
                                               +-----+-----+
                                                     | falha (APPS, BMS,
                                                     | Sevcon, CAN timeout)
                                                     v
                                               +-----------+
                                               |   FAULT   | torque = 0
                                               +-----------+
```

**Regra principal:** o torque enviado ao Sevcon é **sempre zero** fora do estado `READY`. A ECU continua enviando o RPDO com torque zero, para o Sevcon não entrar em falha por timeout.

## Verificações do pedal (APPS)

| Verificação | Condição | Ação |
|---|---|---|
| Dois sensores | APPS1 e APPS2 com curvas diferentes (ex.: um com offset ou invertido) | Detecta curto entre os sinais |
| Implausibilidade | Diferença > 10 pontos percentuais por mais de 100 ms | Torque = 0 até a falha sumir |
| Fora da faixa | Tensão fora da faixa válida (sensor aberto ou em curto) | Torque = 0 |
| Freio + acelerador | APPS > 25 % com freio acionado | Torque = 0 até APPS < 5 % |
| Timeout CAN | Sem heartbeat do Sevcon por > 500 ms | Estado FAULT |

## Testes para a apresentação

1. Ligar sem freio e apertar o botão: **não** entra em READY.
2. Freio + botão: buzzer toca, LCD mostra `READY`.
3. Pedal em 50 %: torque proporcional chega ao Sevcon (ver no sniffer ou no DVT).
4. Desconectar um sensor do pedal: torque vai a zero em até 100 ms, LCD mostra falha.
5. Pedal + freio juntos: torque vai a zero e só volta depois de soltar o pedal.
