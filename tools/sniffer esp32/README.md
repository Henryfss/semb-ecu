# Sniffer CAN com ESP32 (Sevcon Gen4)

Firmware para um **ESP32 devkit comum** (ESP32-WROOM-32, "DevKitC" ou "DOIT V1") que **só escuta** o barramento CAN. Para cada quadro, imprime uma linha CSV na serial. A cada 2 s, imprime um resumo decodificado pelo **.dcf do Sevcon** ([`docs/ref/circe-ms2223-sevcon.dcf`](../../docs/ref/circe-ms2223-sevcon.dcf)).

Objetivos:

1. confirmar que o **inversor Sevcon Gen4 Size 6** fala o que o .dcf diz (bitrate, Node ID, PDOs e períodos);
2. validar o **transceiver CAN emprestado**;
3. deixar a **decodificação pronta para o STM32G431** (`lib/decode/` não depende do ESP32).

---

## 1. Por que Arduino + PlatformIO (e não ESP-IDF puro)

- **O driver é o mesmo.** O Arduino-ESP32 é construído em cima do ESP-IDF. Por isso, de dentro do Arduino, usamos direto o driver oficial do CAN da Espressif (`driver/twai.h`), com modo listen-only, contadores de erro e fila. Não usamos a biblioteca antiga `ESP32-Arduino-CAN` dos sniffers da equipe, que mexe nos registradores por conta própria e não informa erros de barramento.
- **É mais simples de ler e de defender.** `Serial.println` e `setup()/loop()` todo mundo conhece, e o ESP-IDF puro exigiria CMake, menuconfig e `sdkconfig`.
- **Já está instalado nesta máquina e compila sem internet** (plataforma `espressif32@7.0.1`, com Arduino-ESP32 2.0.17 e ESP-IDF 4.4).
- **O que importa portar não depende disso.** A camada que muda (Arduino ou ESP-IDF) é só o `main.cpp` e o `can_esp32.cpp`. A decodificação é C puro.

## 2. Arquivos

```
firmware/sniffer-esp32/
├── platformio.ini          placa esp32dev, framework arduino, serial 115200
├── src/
│   ├── config.h            PINOS, bitrate, modo, baud da serial  <- ajuste aqui
│   ├── main.cpp            serial, teclado, LED, resumo           (só ESP32)
│   ├── can_esp32.h/.cpp    controlador TWAI + fila de recepção     (só ESP32)
├── lib/decode/             C puro, SEM hardware                    (vai para o STM32)
│   ├── decode.h/.c         classifica e decodifica NMT, SYNC, EMCY, PDO, SDO, heartbeat
│   ├── od.h                formato da tabela do dicionário de objetos
│   └── od_sevcon.h/.c      tabela GERADA do .dcf (não editar à mão)
├── tools/dcf2c.py          gera od_sevcon.* a partir do .dcf
└── teste_pc/               roda o mesmo decode.c no PC (autoteste e decodificar logs)
```

Caminho de um quadro:

```
CANH/CANL -> transceiver -> TWAI (hardware) -> interrupção -> fila do driver (64)
   -> tarefa_rx (núcleo 0, prioridade alta): anota o tempo em µs, copia
   -> fila de 1024 quadros -> loop() (núcleo 1): dec_registrar + CSV na serial
```

**Por que duas filas e uma tarefa?** A serial é lenta (cerca de 11 KB/s a 115200 baud). A tarefa de recepção pega cada quadro assim que ele chega e anota o tempo certo. A fila grande (1024 quadros, ~3 s de folga) absorve os momentos em que a serial atrasa. Se mesmo assim faltar espaço, o resumo mostra `perdidos fila=N`: nada se perde sem aviso.

## 3. O que o .dcf diz (e o firmware usa)

| Item | Valor no .dcf | Objeto |
|---|---|---|
| Bitrate | **500 kbit/s** | `[DeviceComissioning] Baudrate=500`, `5900h:2 = 1` |
| Node ID | **1** | `NodeID=1`, `5900h:1` |
| Mestre NMT | o **próprio Sevcon** (0 escravos) | `5800h = 1`, `2810h:0 = 0` |
| SYNC | **gerado pelo Sevcon**, `0x080`, a cada **20 ms** | `1005h = 0x40000080` (bit 30), `1006h = 20000 µs` |
| Heartbeat | `0x701` a cada **500 ms** | `1017h` |
| EMCY | `0x081` | `1014h` |
| SDO | pedido `0x601`, resposta `0x581` | `1200h` |
| TPDO1 `0x181` (síncrono, 8 B) | Target Id, Target Iq, Id, Iq (int16, 1/16 A) | `1800h`/`1A00h` |
| TPDO2 `0x281` (6 B) | Ud, Uq (1/16 V), modulação de tensão (0,39 %) | `1801h`/`1A01h` |
| TPDO3 `0x381` (8 B) | temperatura do motor T1 (°C), torque real (1/16 Nm), fator de cutback, indutância medida | `1802h`/`1A02h` |
| TPDO4 `0x481` (7 B) | tensão do capacitor (1/16 V), temperatura do dissipador (°C), torque alvo (0,1 %), corrente AC (A) | `1803h`/`1A03h` |
| TPDO5 `0x444` (8 B) | velocidade (rpm, int32), velocidade alvo (rpm) | `1804h`/`1A04h` |
| RPDOs | **todos desabilitados** (RPDO1 = `0x6B4` com bit 31 ligado) | `1400h..1404h` |
| Modo de tração | torque, com acelerador **analógico** | `2900h = 0`, `2910h` |
| Tensão nominal | 102 V (controlador de 96/110 V) | `2C00h = 0x660` |

Tudo isso vai para `od_sevcon.c` pelo script. O firmware **não tem nenhum nome ou escala digitado à mão**. Se o .dcf mudar, basta rodar o script de novo (seção 9).

## 4. Ligação

### 4.1 Transceiver 3,3 V (SN65HVD230 ou parecido): ligação direta

```
 ESP32 DevKit                 Módulo SN65HVD230                 Sevcon Gen4 (conector AMPSeal 35 vias)
 ┌───────────┐               ┌────────────────┐
 │ 3V3       ├──────────────►│ 3V3 / VCC      │
 │ GND       ├───────┬──────►│ GND            │
 │ GPIO25 TX ├──────────────►│ CTX / TXD / D  │
 │ GPIO35 RX │◄──────────────┤ CRX / RXD / R  │
 └───────────┘       │       │ CANH           ├──── par trançado ────► pino 13 (CAN High)  (ou 16)
                     │       │ CANL           ├──────────────────────► pino 24 (CAN Low)   (ou 27)
                     │       └────────────────┘
                     └─────────────────────────────── GND comum ─────► B- do Sevcon (negativo da fonte da chave)
```

| ESP32 | Transceiver | Observação |
|---|---|---|
| `PINO_CAN_TX` = GPIO25 | TXD / CTX / D | em listen-only fica sempre em nível alto (recessivo) |
| `PINO_CAN_RX` = GPIO35 | RXD / CRX / R | GPIO35 é só entrada, o que basta para RX |
| 3V3 | VCC | o SN65HVD230 consome cerca de 10 mA |
| GND | GND | **o mesmo GND do Sevcon (B-)** |

- **Trocar os pinos:** edite `PINO_CAN_TX`/`PINO_CAN_RX` em [`src/config.h`](src/config.h). O TX não pode ser 34, 35, 36 ou 39, que são só entrada. Evite 6 a 11 (flash) e 1/3 (USB). O padrão 25/35 é o mesmo dos sniffers antigos da equipe.
- **GND comum é obrigatório.** O CAN é diferencial, mas o transceiver só entende CANH/CANL se estiverem dentro da faixa de modo comum em relação ao GND dele. O Sevcon não tem pino de GND de CAN: a referência é o **B-**.
- **Use par trançado** para CANH/CANL.

### 4.2 Terminação (120 Ω em cada ponta)

O barramento precisa de **dois** resistores de 120 Ω, um em cada ponta física, que dão **60 Ω** entre CANH e CANL.

- **No Sevcon:** ele tem um 120 Ω interno. Para ligar, faça um jumper entre os **pinos 2 e 24** do conector (manual do Gen4, págs. 3-13 e 3-15).
- **No transceiver:** muitos módulos SN65HVD230 já têm um 120 Ω soldado (geralmente "R2" ou "120"). Se não tiver, coloque um 120 Ω entre CANH e CANL na ponta do ESP32.
- **Para conferir,** com tudo **desligado**, meça a resistência entre CANH e CANL na fiação completa: **~60 Ω** está certo, **~120 Ω** indica que falta uma terminação e **~40 Ω** indica três (sobra uma).

### 4.3 Transceiver de 5 V (TJA1050, MCP2551...)

O ESP32 **não tolera 5 V** nos pinos, ao contrário do PA11 do STM32.

- **RX:** use um divisor do RXD do transceiver para o GPIO35 (1 kΩ em série e 2 kΩ para o GND dá ~3,3 V).
- **TX:** no **TJA1050** o nível alto do TXD exige 0,7·VCC = 3,5 V, e o ESP32 só dá 3,3 V. **Em listen-only, deixe o TX do ESP32 desconectado**: o pull-up interno do TJA1050 mantém o barramento recessivo. O MCP2551 aceita 3,3 V no TXD.
- **ISO1050 (isolado):** o lado lógico (VCC1) pode ser 3,3 V e é ligado direto como o SN65HVD230. O lado do barramento (VCC2) precisa de **5 V isolados**, e o GND2 vai ao B-.

### 4.4 Alimentação do Sevcon na bancada

Este Gen4 é de **96/110 V** (`2C00h` = 102 V). Pelo manual (pág. 4-2, *working voltage limits*), a lógica só funciona a partir de **~48 V** na entrada da chave (pinos 1/6/10). Uma fonte de 12/24 V **não liga este controlador**.

- Sugestão: uma fonte de bancada entre **50 e 60 V**. Até 60 V CC ainda fica abaixo do limite de alta tensão do regulamento FSAE. Ligue o positivo à chave (pinos 1/6/10, com fusível) e o negativo ao **B-**.
- Não precisa de motor, pack nem contator principal. É normal o Sevcon acusar falha (subtensão, pré-carga, motor ausente), e essas falhas aparecem como **EMCY `0x081`**, que é justamente o que queremos ver.

## 5. Compilar e gravar

Pré-requisitos (Windows): VS Code com a extensão **PlatformIO IDE**, ou só o PlatformIO Core (nesta máquina: `%USERPROFILE%\.platformio\penv\Scripts\pio.exe`). Também precisa do driver USB-serial da placa (CP210x ou CH340).

> Compile e grave pelo **PowerShell do Windows**, não pelo WSL: o WSL não enxerga a porta USB sem configuração extra (usbipd). O git continua no WSL normalmente.

```powershell
cd C:\Users\henry\Downloads\SEMB\ecu-fsae\firmware\sniffer-esp32
```

```powershell
pio run
```

```powershell
pio run -t upload
```

```powershell
pio device monitor
```

- `pio run` compila e deve terminar em `[SUCCESS]` (~25 % da flash, ~7 % da RAM).
- `pio run -t upload` grava. Se aparecer `Failed to connect`, segure o botão **BOOT** da placa até começar a gravação.
- `pio device monitor` abre a serial a 115200. As teclas vão direto, sem Enter. Para sair, use `Ctrl+C`.
- Se `pio` não for reconhecido, use o caminho completo `& "$env:USERPROFILE\.platformio\penv\Scripts\pio.exe" run`. No VS Code, os botões ✓ (compilar), → (gravar) e 🔌 (serial) fazem o mesmo.

### Testar a decodificação sem placa (no WSL)

```bash
cd firmware/sniffer-esp32
make -C teste_pc teste
```

Compila `decode.c` com o gcc do PC e roda 22 conferências com quadros de exemplo no layout do .dcf. A saída deve terminar em `TESTE OK (0 falhas)`. Isso **prova que a decodificação não depende do ESP32**.

## 6. O que aparece na serial

```
# === Sniffer CAN ESP32 - ECU FSAE / Sevcon Gen4 ===
# .dcf: circe-ms2223-sevcon.dcf | Sevcon no=1 | bitrate do .dcf: 500 kbit/s
# pinos: TX=GPIO25 RX=GPIO35 | agora: 500 kbit/s, LISTEN-ONLY (sem ACK)
t_us,id,dlc,dados
1532104,701,1,00
1540230,081,8,0032050000000000
1552011,080,0,
1552342,181,8,0000000000000000
...
# t=4 s | 500 kbit/s LISTEN-ONLY | RODANDO | quadros=612 (302/s) | perdidos fila=0 driver=0 fifo=0 | erros_barramento=0 TEC=0 REC=0
# conhecidos (circe-ms2223-sevcon.dcf, no=1): vistos 8 de 12
#  0x080 n=100 periodo=20.0 ms | SYNC
#  0x701 n=4 periodo=500.0 ms | HEARTBEAT no=1 Operational
#  0x181 n=100 periodo=20.0 ms | TPDO1 Target Id=0.00 A; Target Iq=0.00 A; Id=0.00 A; Iq=0.00 A
#  0x481 n=100 periodo=20.0 ms | TPDO4 Capacitor Voltage=55.06 V; Heatsink Temperature=24 DegC; ...
# esperados e ainda nao vistos: nenhum (tudo que o .dcf promete apareceu)
# desconhecidos (fora do .dcf): 0 IDs
```

(Valores ilustrativos.)

- **Linhas CSV:** `t_us,id,dlc,dados`. `t_us` é o tempo em µs desde que o ESP32 ligou. `id` está em hex: 3 dígitos é ID de 11 bits, 8 dígitos é ID de 29 bits (EMUS). `dados` são os bytes em hex, sem espaço; `R` indica remote frame.
- **Linhas com `#`** são comentários. Um programa que lê CSV pode ignorá-las.
- **Resumo:** para cada ID que está no .dcf, mostra a contagem, o período médio e o **último valor decodificado** (nome do objeto, valor físico e unidade). Em seguida vêm os IDs que o .dcf promete e ainda não apareceram e a **lista à parte dos desconhecidos**, com um palpite pelo padrão CANopen.
- **Dicas automáticas:** se não chega nada, o resumo diz o motivo provável.

| Tecla | Ação |
|---|---|
| `1` `5` `2` `8` | bitrate 1M, 500k, 250k, 125k |
| `m` | alterna **listen-only** e **normal** (só ACK) |
| `f` | liga/desliga as linhas por quadro (fica só o resumo) |
| `d` | liga/desliga a decodificação em cada linha (5ª coluna entre aspas) |
| `s` | imprime o resumo agora |
| `r` | zera os contadores |
| `h` | ajuda |

As teclas `1/5/2/8/m/f/r` são as mesmas do sniffer da Nucleo ([`firmware/sniffer`](../sniffer/README.md)).

### Limite da serial

Com o Sevcon em operational passam cerca de **302 quadros/s**: SYNC e 5 TPDOs a cada 20 ms, mais o heartbeat. Em CSV dá ~9,5 KB/s, ou seja, **~82 % dos 11,5 KB/s** de 115200 baud. Cabe, mas a decodificação em toda linha (`d`) **não cabe** e gera perdas, que aparecem em `perdidos fila`. Por isso o padrão é CSV cru mais o resumo decodificado.

Para ter tudo decodificado, capture o CSV cru e decodifique depois no PC com o mesmo código:

```powershell
pio device monitor -f direct -f log2file
```

O comando grava `platformio-device-monitor-*.log` na pasta do projeto. Depois, no WSL:

```bash
./teste_pc/decodifica < platformio-device-monitor-AAAAMMDD-HHMMSS.log
```

Se quiser mais folga, mude `SERIAL_BAUD` em `config.h` e `monitor_speed` no `platformio.ini` para 921600. Os devkits comuns aguentam.

## 7. Por que pode não chegar NADA em listen-only

No CAN, **todo quadro precisa de pelo menos um ACK** de outro nó. Em **listen-only o ESP32 não dá ACK**, e é justamente isso que o torna seguro: ele nunca põe um bit no barramento.

Se o **Sevcon for o único outro nó** ligado (só Sevcon e ESP32 na bancada), acontece o seguinte:

1. O Sevcon transmite e ninguém dá ACK.
2. Ele marca erro de ACK e interrompe o quadro com um quadro de erro.
3. Ele retransmite o mesmo quadro sem parar.

O ESP32 vê o quadro ser cortado e **descarta**, então não sai nenhuma linha CSV.

| Situação | O que fazer |
|---|---|
| Há outro nó no barramento (EMUS, adaptador USB-CAN do DVT, a Nucleo em modo normal) | listen-only funciona. É o modo para usar **no carro** |
| Só Sevcon + ESP32 na bancada | tecle **`m`** (modo NORMAL): o ESP32 passa a dar o ACK, mas continua sem transmitir nenhum quadro |

O guia [`docs/sniffer-sevcon.md`](../../docs/sniffer-sevcon.md) explica o mesmo para a Nucleo.

## 8. Roteiro de bancada

Siga na ordem. Cada passo diz o que ligar e o que deve aparecer.

**Passo 0: só o ESP32 no USB.**
Grave e abra o monitor.
- **Deve aparecer:** o cabeçalho (`.dcf: circe-ms2223-sevcon.dcf | Sevcon no=1 | 500 kbit/s`), a linha `t_us,id,dlc,dados` e, a cada 2 s, um resumo com `quadros=0 (0/s)`, estado `RODANDO` e a dica "barramento em silencio".
- Se aparecer `ERRO ao ligar o TWAI`, confira os pinos em `config.h`.

**Passo 1: transceiver no ESP32, CANH/CANL ainda soltos.**
Ligue 3V3, GND, TX e RX (seção 4.1) e meça com o multímetro:
- **3V3 e GND do módulo:** ~3,3 V;
- **GPIO35 (RX):** ~3,3 V, porque o barramento parado é recessivo e o RXD fica em nível alto;
- **CANH e CANL contra o GND:** ~2,3 V cada (3,3 V também é aceitável), com diferença ≈ 0 V.

Se o RX estiver em 0 V parado, o transceiver está sem alimentação, com defeito, ou TX/RX estão trocados. **Isso já valida metade do transceiver emprestado.**

**Passo 2: terminação, com tudo desligado.**
Ligue o par trançado aos pinos 13 (CANH) e 24 (CANL) do Sevcon e faça o jumper 2–24, se for usar a terminação interna.
- **Deve medir:** **~60 Ω** entre CANH e CANL (ver seção 4.2).

**Passo 3: ligar a lógica do Sevcon.**
Fonte de 50–60 V na chave (pinos 1/6/10, com fusível) e negativo no B-. O GND do ESP32 também vai no B-.
- **Listen-only (padrão), Sevcon sozinho:** provavelmente **nenhum quadro**, e talvez `erros_barramento` subindo com a dica "ninguem dando ACK". Isso **é esperado** (seção 7) e mostra que o transceiver está recebendo sinal.
- Tecle **`m`**. Deve aparecer `# religando: 500 kbit/s, NORMAL`.

**Passo 4: o que deve aparecer com o ACK (modo normal) ou com outro nó presente.**

| ID | Quando | Conteúdo esperado |
|---|---|---|
| `701,1,00` | uma vez, ao ligar o Sevcon | boot-up |
| `000,2,0100` | provavelmente, logo depois | NMT Start enviado pelo **próprio** Sevcon, que é mestre NMT |
| `080,0,` | a cada **20 ms** | SYNC gerado pelo Sevcon |
| `701,1,05` | a cada **500 ms** | heartbeat em **Operational** (`7F` = pré-operacional) |
| `181`, `281`, `381`, `481`, `444` | a cada **20 ms** (só em Operational) | TPDOs 1 a 5 |
| `081,8,...` | quando houver falha | EMCY: **anote os bytes** |

- No resumo, **confira os períodos**: SYNC e TPDOs com `periodo=20.0 ms`, heartbeat com `500.0 ms`. Também deve aparecer **`esperados e ainda nao vistos: nenhum`**, sem nenhum `ATENCAO: DLC=` (DLC diferente do que o .dcf mapeia).
- **Confira se os valores fazem sentido:** `Capacitor Voltage` perto da tensão da fonte da chave, `Heatsink Temperature` perto da temperatura ambiente e `Velocity=0 RPM`. Sem termistor no motor, `Motor Temperature 1` pode mostrar um valor absurdo, e isso é normal.
- Se o heartbeat ficar em `Pre-operational` e não aparecerem TPDOs, veja a dúvida 2 (seção 11).

**Passo 5: testar o bitrate errado.**
Tecle `2` (250k).
- **Deve aparecer:** nenhum quadro e `erros_barramento` subindo.

Tecle `5` para voltar aos 500k: os quadros devem voltar. **Isso confirma que 500 kbit/s é o bitrate real.**

**Passo 6: com o DVT conectado (opcional).**
Ao ler parâmetros no DVT, aparecem `601`/`581`, por exemplo `SDO le 0x5100:03 Capacitor Voltage` e `SDO resposta ... = 55.06 V`. Isso valida a tabela de objetos.

**Passo 7: guardar o resultado.**
Capture um log (seção 6), copie-o para `tools/logs/` e preencha a tabela de [`docs/mapa-can.md`](../../docs/mapa-can.md).

## 9. Se o .dcf mudar

Coloque o novo .dcf em `docs/ref/` e regenere a tabela (no WSL):

```bash
cd firmware/sniffer-esp32
python3 tools/dcf2c.py ../../docs/ref/circe-ms2223-sevcon.dcf lib/decode
make -C teste_pc teste
```

Depois recompile no PowerShell (`pio run`). Se o .dcf trocar o bitrate, o `CAN_KBPS` (`= OD_KBPS`) acompanha sozinho.

## 10. Portar para o STM32G431KB

- **Copiar sem mudar:** `lib/decode/` (`decode.c/h`, `od.h`, `od_sevcon.c/h`). É C99 sem `printf`, sem `malloc` e sem nada de hardware.
- **Reescrever:** `can_esp32.cpp` vira `can_stm32.c`, com as mesmas funções (`can_iniciar`, `can_ler`, `can_estado`) feitas com os registradores do FDCAN1. A base já está em [`firmware/sniffer/src/main.c`](../sniffer/src/main.c): `can_init` e a interrupção, com o modo monitor (`CCCR.MON`) no lugar do listen-only e o tempo vindo do SysTick ou de um timer.
- **Reescrever:** `main.cpp` vira `main.c`, com `uart_puts` no lugar de `Serial.println`.
- **Flash:** a tabela completa tem 1353 objetos (~51 KB de flash no ESP32). No STM32G431KB (128 KB) gere a versão enxuta, só com os 17 objetos dos PDOs (~1 KB): `python3 tools/dcf2c.py <dcf> <pasta> --minimo`. O `decode.c` em si fica na casa de 10 KB de código e 2,6 KB de RAM. Com a tabela enxuta, o SDO continua sendo decodificado, mas o nome de objetos fora dos PDOs aparece como `(fora do .dcf)`.

## 11. Dúvidas em aberto (conferir com o DVT)

1. **Listen-only × ACK:** na bancada só com o Sevcon é preciso usar `m` (seção 7). No carro, com o EMUS e a ECU no barramento, listen-only funciona.
2. **`2800h` ("Force system to pre-operational") = 1 no .dcf**, mas `5110h` (estado NMT) = Operational no mesmo arquivo. Se o Sevcon ligar em pré-operacional, só aparecem heartbeat `7F` e SYNC, sem TPDOs.
3. **Este .dcf é o que está gravado no inversor hoje?** O arquivo é um salvamento do DVT de 22/07/2026. Os sniffers antigos (`docs/ref/*.ino`) usavam **1 Mbit/s** e liam rotação em IDs que não existem neste .dcf (`0x080` com dados, `0x159`, `0x201`, `0x254`, `0x359`, `0x441`): provavelmente eram de outra configuração.
4. **Todos os RPDOs estão desabilitados e o torque vem do acelerador analógico.** Para a ECU comandar torque por CAN (como prevê o `mapa-can.md`), um RPDO precisa ser habilitado e mapeado no DVT.
5. **O Sevcon é mestre NMT e gera o próprio SYNC.** O `mapa-can.md` previa a ECU como mestre NMT, enviando SYNC a cada 10 ms. É preciso decidir quem manda.
6. **Alimentação da lógica:** 96/110 V, mínimo ~48 V. O `docs/sniffer-sevcon.md` fala em 12/24 V, o que não serve para este controlador.
7. **Modelo do transceiver emprestado:** se for de 5 V, siga a seção 4.3.
