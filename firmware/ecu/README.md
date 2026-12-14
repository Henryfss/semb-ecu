# ECU: versão mínima

Primeiro passo do firmware da ECU. Roda em duas placas, com o mesmo código de aplicação: **Blue Pill (STM32F103C8)**, a padrão do `make`, e **NUCLEO-G431KB** (`make PLACA=nucleo`). Esta versão **observa e registra**; ela **não comanda o Sevcon**.

| Faz | Não faz (ainda) |
|---|---|
| Escuta Sevcon e EMUS no CAN a 500 kbit/s | Mandar torque por CAN (precisa habilitar um RPDO no DVT) |
| Pergunta o acelerador ao Sevcon, por SDO: valor calibrado (2620h) e tensão (2220h) | Mexer nas chaves FS1, Forward e Seat do Sevcon |
| Grava um CSV no microSD a cada 100 ms | Máquina de estados do RTD, freio, buzzer |
| Manda `0x500` (pedal %) e o heartbeat `0x710` | LCD |

O motor gira como hoje: **potenciômetro ligado direto no Sevcon** e chaves físicas. Pelo `.dcf`, o Sevcon só aceita acelerador com três entradas digitais ativas: **Forward (DI1, 2121h), FS1 (DI3, 2123h) e Seat (DI4, 2124h)**, todas normalmente abertas. Só faz sentido tirar essas chaves quando a ECU comandar o torque por CAN.

## Ligação na bancada

Mapa completo, com a isolação e a alimentação: [`docs/pinagem.md`](../../docs/pinagem.md).

| Sinal | Blue Pill | Nucleo | Liga em |
|---|---|---|---|
| CAN RX / TX | **PB8 / PB9** | PA11 / PA12 (D10 / D2) | RXD / TXD do transceptor, ou ADuM1201 |
| SD SCK / MISO / MOSI / CS | PA5 / PA6 / PA7 / PA4 | Os mesmos (A4 / A5 / A6 / A3) | Módulo microSD, sinais em 3,3 V |
| Log em texto (115200) | PA2, com conversor USB-serial de 3,3 V (opcional) | USB do ST-Link (porta COM) | PC |
| LED | PC13 (o da placa) | PB8 (LD2) | |

**Por que PB8/PB9 na Blue Pill:** PA11 e PA12 são os fios de dados da USB da placa, e carregadores e powerbanks costumam ligar um no outro, o que curto-circuitaria TX com RX. Em PB8/PB9 a USB pode alimentar a placa sem afetar o CAN.

> Nucleo: os nomes Arduino (A4, D10...) e os pinos PA5/PA6, que dividem trilhas com outros na Nucleo-32 por pontes de solda, **precisam ser conferidos no manual UM2397** antes de soldar. O LED em PB8 também.
**Isolação do CAN:** a parte de baixa tensão do Sevcon é referenciada ao B− do pack. Entre a ECU e o Sevcon precisa haver transceptor CAN isolado (ou o barramento ser o do lado isolado).

**Por que a ECU não lê o pedal:** ele está ligado no Sevcon, que já o mede e calibra. Medir de novo duplicaria o sinal e uniria o GND da ECU ao B−. Quando a ECU passar a comandar o torque por CAN, os dois sensores do pedal (APPS1 e APPS2) virão para o ADC dela, e aí a leitura entra no firmware.

**SDO e DVT:** a leitura do acelerador usa o canal SDO padrão do Sevcon (0x601/0x581), o mesmo do DVT por CAN. Com o DVT conectado, use `LER_ACEL_SEVCON 0`. Melhoria futura: mapear o 2620h num TPDO pelo DVT, e o Sevcon passa a enviá-lo sozinho.

## Estrutura (padrão do lab-13)

O firmware segue a arquitetura do lab-13 do Prof. Daniel P. Carvalho (UFU): registradores definidos à mão, sem HAL da ST nem CMSIS, sem libc, e cada camada só conhece as de baixo.

```
main.c               init(), setup() e loop()
startup.c            vetores e reset_handler
stm32f103-flash.ld   linker script da Blue Pill (64 KB de flash, 20 KB de SRAM)
stm32g431-flash.ld   linker script da Nucleo (128 KB de flash, 22 KB de SRAM)
app/                 a ECU: ecu.c (tarefas), registro.c (decodifica CAN, monta CSV), config.h
hal/                 API estilo Arduino: millis, delay, pinMode, can, serial, sdlog
bsp/                 placa: clock e mapa de pinos (bluepill/ e nucleo/)
stm32/               drivers: inc/ é a interface comum; f103/ e g431/, os registradores de cada chip
armv7m/              núcleo: acesso a registradores e SysTick
lib/fatfs/           sistema de arquivos FAT32 (terceiros)
tests/               testes que rodam no PC, com um simulador em sim/
```

| Veio do lab-13 | Mudou |
|---|---|
| `armv7m.h`, `digital_io`, `test_regops.c`, `test_delay.c` | Nada, ou só o acesso de 8 bits (`putreg8`) que o SPI exige |
| `stm32_gpio`, `startup.c`, linker script, `Makefile`, `main.c` | Adaptados do F411 para o G431; o GPIO ganhou os modos alternativo e analógico |
| SysTick, `millis()`, `delay()` | Escritos conforme o roteiro do lab |
| USART, SPI, CAN, SD e todo o `stm32/f103` | Novos, no mesmo estilo |

**Duas placas, uma aplicação:** `app/`, `hal/` e `armv7m/` não sabem em qual chip rodam. O Makefile escolhe as pastas `bsp/<placa>` e `stm32/<chip>`:

| | Blue Pill (F103) | Nucleo (G431) |
|---|---|---|
| Núcleo | Cortex-M3 | Cortex-M4 |
| Clock de 16 MHz | Cristal de 8 MHz x 2, pelo PLL (sem cristal: HSI) | HSI, já no reset |
| GPIO | CRL/CRH, 4 bits por pino | MODER, OTYPER, PUPDR... |
| CAN | bxCAN: 3 caixas de envio, filtro obrigatório | FDCAN: RAM de mensagens |
| Interrupção do CAN | 20 | 21 |

**Por que não usar a placa do lab:** o STM32F411 da Black Pill não tem controlador CAN. No G431 mudam os endereços (o GPIO fica no AHB2, e não no AHB1), os bits do RCC e os tamanhos de memória.

**Interrupções:** SysTick (tempo) e CAN (recepção). A do CAN põe cada quadro num buffer circular de 128 posições, porque a FIFO do hardware só guarda 3 e gravar no SD pode prender o loop por dezenas de ms.

## Compilar e gravar

Nesta pasta, no WSL:

```bash
make                 # Blue Pill: ecu-bluepill.elf e .bin
make PLACA=nucleo    # Nucleo: ecu-nucleo.elf e .bin
```

Ajustes em `app/inc/config.h`: velocidade do CAN, node ID do Sevcon, modo só escuta, leitura do acelerador por SDO, períodos do log.

### Blue Pill, pelo ST-Link

Desligado, ligue quatro fios e **deixe o USB da Blue Pill solto**, para ter uma alimentação só:

| ST-Link | Blue Pill |
|---|---|
| SWDIO | DIO (PA13) |
| SWCLK | CLK (PA14) |
| GND | GND |
| 3.3V | 3.3V |

Os jumpers amarelos BOOT0 e BOOT1 ficam em 0. A ordem dos pinos muda de um ST-Link para outro: siga o que está escrito na carcaça.

O `usbipd` roda no **Windows** (PowerShell), e não no Ubuntu. O `bind` é só na primeira vez em cada porta USB, como administrador:

```powershell
usbipd list
usbipd bind --busid <ID>
usbipd attach --wsl --busid <ID>
```

Depois, no WSL:

```bash
make flash
```

### Nucleo

**Arraste `ecu-nucleo.bin` para o drive da Nucleo** que aparece no Windows; ela grava e reinicia sozinha. O caminho do `usbipd` com `make PLACA=nucleo flash` também funciona.

## Depurar com GDB/OpenOCD via SWD

Com o ST-Link entregue ao WSL (acima), em dois terminais nesta pasta: `make openocd` no primeiro e `make debug` no segundo. O GDB grava o firmware, para em `setup()` e lista comandos para experimentar. `print g_reg` mostra os últimos valores recebidos do CAN, útil na Blue Pill, que não tem porta COM.

Enquanto o ST-Link está no WSL, ele some do Windows; `usbipd detach --busid <ID>` devolve.
## O que aparece

- **LED piscando devagar (1 Hz):** gravando no SD. **Rápido:** sem cartão (tenta de novo a cada 2 s).
- **Serial e arquivo `ECU000.CSV`, `ECU001.CSV`...** (um novo a cada ligada, nunca apaga):

```
t_ms,pedal_pct,acel_mV,rpm,torque_Nm_x10,t_motor_C,vcap_V_x10,t_inversor_C,nmt,emcy,soc_pct,vcel_min_mV,tcel_max_C,quadros_can
1200,50,886,3000,-40,-10,1160,30,5,21008,87,3300,35,18
```

(Valores do teste no PC, só para mostrar o formato.) Campo vazio = aquele sinal não chegou nos últimos 500 ms (1,5 s para o `nmt`, que o Sevcon envia a cada 500 ms). `torque` e `vcap` vêm multiplicados por 10 (sem vírgula para não brigar com o CSV). `nmt` = 5 é Sevcon operacional, 127 pré-operacional. `emcy` é o último código de falha visto. Os dados são gravados no cartão a cada 1 s: desligar perde no máximo o último segundo.

## Teste de bancada

1. **Sem CAN, sem cartão:** LED pisca rápido; na serial aparece uma linha a cada 100 ms, com os campos vazios.
2. **Com cartão:** LED devagar; tirar o cartão depois de alguns segundos e abrir o CSV no Excel/LibreOffice.
3. **Com o sniffer ESP32 no barramento:** ele deve ver `0x500` a cada 20 ms, `0x710` a cada 1 s e `0x601` a cada 50 ms.
4. **No Sevcon (com o pack, seguindo o procedimento de alta tensão):** girar o motor pelo pedal do Sevcon; no CSV `pedal_pct`, `acel_mV`, `rpm` e `torque` acompanham.

## De onde vêm os números

| Dado | Fonte |
|---|---|
| IDs e escalas do Sevcon (0x381, 0x481, 0x444) | Mapeamento de TPDO do `.dcf` do carro (`docs/ref/`) |
| Acelerador: 2620h (32767 = 100 %) e 2220h (1/256 V) | Escalas (`SCALING`) do `.dcf`; não conferidas com o Sevcon ligado |
| EMUS (0x19B5xxxx) | *EMUS G1 CAN Protocol* 3.2.3 |
| Layout do `0x500` | **Proposta** (a mesma do painel Waveshare), a equipe precisa aprovar |

## Testes no PC

```bash
make test
```

- **Unidades:** acesso a registradores e `delay()` (os do lab), tempo de bit do CAN nos dois chips, e decodificação dos quadros com o CSV (29 verificações).
- **Simulador da Blue Pill** (`tests/sim`): roda o firmware inteiro contra um STM32F103, um cartão SD e um Sevcon falsos. Confere clock, pinos, velocidades, o CSV gravado, bus-off, cartão arrancado e placa sem cristal.

O chip falso foi escrito a partir do mesmo entendimento do manual que os drivers: **um engano de leitura passaria nos dois. Só a placa confirma.** Os drivers da Nucleo não são simulados.
## Biblioteca de terceiros

`lib/fatfs`: FatFs R0.15a, de elm-chan.org (licença em `LICENSE.txt`), para o Windows conseguir abrir o CSV. Alterado só o `ffconf.h` (página de código 437, sem relógio, modo "tiny"). O `memoria.c` é nosso e fornece as funções de `<string.h>` que ele pede. O trabalho permite bibliotecas externas e o uso da Nucleo.
