import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from docxlib import Doc

R = os.path.dirname(os.path.abspath(__file__))
F = lambda n: os.path.join(R, 'fig', n)
d = Doc(os.path.join(R, 'mod'))

# =====================================================================
d.H1('1. Introdução')
d.P('A equipe Tadarida Electric Racing, da UFU, constrói um carro elétrico para a competição Formula SAE. No carro, o inversor Sevcon Gen4 e o BMS EMUS G1 trocam informações por um barramento CAN. Este trabalho desenvolve a **TCU (Telemetry Control Unit)**, uma unidade embarcada que escuta esse barramento, consulta o inversor e grava a telemetria em um arquivo CSV no cartão microSD. Na versão de produção, a placa também recebe uma IMU (acelerômetro e giroscópio) e um GPS.')
d.P('O trabalho foi dividido em três frentes:')
d.ITEM('**Hardware:** uma montagem de bancada em protoboard, usada para validar o firmware, e o esquemático da placa de produção no Altium Designer.')
d.ITEM('**Firmware:** drivers escritos por acesso direto aos registradores, sem HAL nem CubeMX, e a aplicação de registro.')
d.ITEM('**Validação e documentação:** testes no PC, simulador do microcontrolador, medições na bancada, depuração com GDB e este relatório.')
d.P('Todo o código está no repositório `github.com/Henryfss/semb-ecu`, cujo README descreve como compilar e gravar. A Figura 1 mostra a arquitetura da placa de produção e a sua posição no barramento do carro.')
d.FIG(F('fig_diagrama.png'), 'Diagrama de blocos da TCU e do barramento CAN do carro', 16)

# =====================================================================
d.H1('2. Escolha do microcontrolador')
d.P('O requisito que mais restringe a escolha é o CAN: o inversor e o BMS só conversam por ele. O STM32F411 da placa usada nas aulas não tem controlador CAN, então a placa de produção usa o **STM32G431KBT6**. A Tabela 1 resume a escolha.')
d.TAB('Requisitos do projeto e recursos do STM32G431KBT6', ['Requisito', 'STM32G431KBT6', 'Observação'], [
    ['CAN com o inversor e o BMS', 'FDCAN1 (compatível com CAN 2.0)', 'Basta um transceptor externo'],
    ['Cartão microSD e IMU em barramentos separados', 'SPI1 e SPI3', 'Gravar no cartão não atrasa a leitura da IMU'],
    ['GPS e serial de depuração', 'USART1 e USART2', 'Mais uma USART livre'],
    ['Memória para FatFs e buffers', '128 KB de flash, 32 KB de SRAM', 'O firmware atual ocupa cerca de 21 KB de flash'],
    ['Montagem pela equipe', 'LQFP-32, passo de 0,8 mm', 'Soldável com ferro; sem BGA'],
    ['Disponibilidade', 'Kit NUCLEO-G431KB e chip avulso', 'O firmware compila para o kit e para o chip'],
], [4, 4, 5])
d.P('A bancada usa uma **Blue Pill (STM32F103C8)**, que já estava disponível e tem o periférico bxCAN. O firmware foi escrito para as duas placas: a aplicação é a mesma, e o Makefile escolhe os drivers de cada chip (`make` para a Blue Pill e `make PLACA=nucleo` para o G431).')

# =====================================================================
d.H1('3. Arquitetura e isolação')
d.P('O CAN do inversor é referenciado ao negativo do pack de tração (B−), que trabalha perto de 115 V. O regulamento FSAE 2027 (EV.7.5) exige separação galvânica entre o sistema de tração e o sistema de baixa tensão (GLV), que alimenta a TCU. Por isso, a interface CAN é isolada nas duas versões do hardware: a parte lógica fica no GND da placa, e o transceptor fica num terra isolado (`GND_ISO`), ligado ao B− do inversor. Esses dois terras nunca se unem.')
d.TAB('Diferenças entre a bancada e a placa de produção', ['Função', 'Bancada', 'Produção (TCU)'], [
    ['Microcontrolador', 'Blue Pill (STM32F103C8)', 'STM32G431KBT6 na própria placa'],
    ['Isolação dos sinais CAN', 'ADuM1201 (isolador digital)', 'ISO1050 (transceptor CAN isolado)'],
    ['5 V do lado isolado', 'B0505S (não regulado)', 'UCC12051-Q1 (regulado, 4,8 a 5,2 V)'],
    ['Transceptor CAN', 'Módulo TJA1050', 'Integrado ao ISO1050'],
    ['Cartão', 'Módulo microSD', 'Soquete Molex 104031-0811'],
    ['IMU e GPS', 'Não há', 'LSM6DSV16X e NEO-M8N externo'],
    ['Alimentação', 'USB (powerbank) ou ST-Link', '12 V da bateria GLV'],
], [3, 4, 4])

# =====================================================================
d.H1('4. Hardware de bancada')
d.P('A bancada foi montada em protoboard para validar o firmware antes da placa própria (Figura 2). O isolador ADuM1201 passa os sinais TX e RX do CAN pela barreira, e o conversor B0505S gera os 5 V do lado isolado, que alimentam o módulo TJA1050 e o lado 2 do isolador.')
d.FIG(F('bancada.jpg'), 'Montagem de bancada: Blue Pill, isolador ADuM1201, conversor B0505S, módulo TJA1050 e módulo microSD', 15)
d.P('A Tabela 3 traz o mapa de pinos da bancada. O CAN usa PB8 e PB9 em vez de PA11 e PA12, porque estes são as linhas de dados da USB da Blue Pill: muitos carregadores ligam uma na outra, o que poria TX em curto com RX.')
d.TAB('Mapa de pinos da bancada (Blue Pill)', ['Pino', 'Função', 'Nível lógico', 'Ligação'], [
    ['PA4', 'SD CS (saída)', '3,3 V, ativo em 0', 'CS do módulo microSD'],
    ['PA5 / PA6 / PA7', 'SPI1 SCK / MISO / MOSI', '3,3 V', 'Módulo microSD'],
    ['PB8', 'CAN RX (entrada)', '3,3 V', 'ADuM1201 pino 2 (VOA)'],
    ['PB9', 'CAN TX (saída)', '3,3 V', 'ADuM1201 pino 3 (VIB)'],
    ['PA2', 'USART2 TX, 115200 8N1', '3,3 V', 'Conversor USB-serial (opcional)'],
    ['PA13 / PA14', 'SWDIO / SWCLK', '3,3 V', 'ST-Link'],
    ['PC13', 'LED (saída)', 'Ativo em 0', 'LED da própria placa'],
], [2.2, 3.2, 2.2, 4])
d.P('Antes de ligar a bancada a outro equipamento, foram feitas as medições da Tabela 4.')
d.TAB('Medições na bancada', ['Medição', 'Esperado', 'Medido', 'Situação'], [
    ['GND da ECU contra GND isolado', 'Circuito aberto', 'Aberto', 'OK'],
    ['5 V isolado contra GND isolado', 'Sem curto', 'Aberto', 'OK'],
    ['VCC do TJA1050 (5 V isolado)', '4,75 a 5,25 V', '5,05 V', 'OK'],
    ['CANH contra CANL, só a bancada', 'Cerca de 120 Ω', '120 Ω', 'OK'],
    ['CANH contra CANL, com o inversor', 'Cerca de 60 Ω', '60 Ω', 'OK'],
    ['TXD contra GND, primeiro módulo CAN', 'Não pode ser baixo', '12 Ω', 'Módulo defeituoso, trocado'],
], [4.5, 2.6, 1.8, 3])
d.P('As medições também mostraram dois limites dos módulos prontos. O TJA1050 não funciona com 3,3 V, por isso o regulador AMS1117 do módulo foi retirado e ele passou a receber os 5 V isolados diretamente. Já o módulo MCP2551 (HW-913), usado no ESP32 de teste, demora cerca de 20 µs para voltar ao repouso e não serve para 500 kbit/s.')

# =====================================================================
d.H1('5. Placa de produção (TCU)')
d.H2('5.1 Organização do esquemático')
d.P('O esquemático foi dividido em cinco folhas, ligadas por portas e nomes de rede (Tabela 5). As Figuras 3 a 7 mostram cada folha.')
d.TAB('Folhas do esquemático', ['Folha', 'Conteúdo'], [
    ['Alimentacao', 'Conector J1, fusível, proteções, conversor de 5 V e regulador de 3,3 V'],
    ['MCU', 'STM32G431, cristal, desacoplamento, reset, BOOT0, LED, conectores SWD (J2) e serial (J3)'],
    ['SD', 'Soquete microSD, resistores de pull-up e desacoplamento'],
    ['CAN_Isolado', 'Fonte isolada UCC12051, transceptor ISO1050, proteção NUP2105, terminação e conector J5'],
    ['Sensores', 'IMU LSM6DSV16X, regulador próprio do GPS e resistores série da linha do GPS'],
], [2.5, 9])
d.FIG(F('Alimentacao.png'), 'Folha de alimentação', 16)
d.FIG(F('MCU.png'), 'Folha do microcontrolador', 16)
d.FIG(F('SD.png'), 'Folha do cartão microSD', 16)
d.FIG(F('CAN_Isolado.png'), 'Folha do CAN isolado', 16)
d.FIG(F('Sensores.png'), 'Folha dos sensores (IMU e GPS)', 16)

d.H2('5.2 Alimentação, consumo e queda de tensão')
d.P('A placa recebe os 12 V da bateria GLV pelo pino 1 de J1. O caminho é: fusível rearmável F1 (0,5 A), diodo Schottky D4 contra inversão de polaridade, diodo TVS D1 (`SMAJ18A`) contra picos, conversor chaveado U4 (`TSR 1-2450SM`, 6,5 a 36 V para 5 V, 1 A) e regulador linear U1 (`AP2112K-3.3`, 600 mA). O GPS tem um regulador só para ele (U6), para que um curto no cabo externo não derrube o 3,3 V do microcontrolador.')
d.P('A Tabela 6 lista o consumo previsto de cada carga. Os valores marcados como estimativa ainda precisam ser medidos na placa montada.')
d.TAB('Consumo previsto por trilho', ['Carga', 'Trilho', 'Corrente', 'Origem do valor'], [
    ['STM32G431 a 16 MHz', '+3V3', '≈ 5 mA', 'Datasheet DS12589 (2 a 14 mA, conforme a temperatura)'],
    ['Cartão microSD gravando', '+3V3', '≈ 100 mA', 'Estimativa de pico'],
    ['ISO1050, lado 1', '+3V3', '3,6 mA (máx.)', 'Datasheet'],
    ['LSM6DSV16X', '+3V3', '0,65 mA', 'Datasheet (modo de alto desempenho)'],
    ['LED + resistores de pull-up', '+3V3', '≈ 3,5 mA', 'Cálculo (1,3 mA no LED e 0,33 mA por resistor de 10 kΩ)'],
    ['**Total do +3V3**', '', '**≈ 113 mA**', 'Limite do AP2112K: 600 mA'],
    ['Módulo GPS', '+3V3_GPS', '≈ 50 mA', 'Estimativa (medir no módulo)'],
    ['ISO1050, lado 2 (dominante)', '+5V_ISO', '73 mA (máx.)', 'Datasheet'],
    ['UCC12051 (entrada)', '+5V', '≈ 122 mA', 'Cálculo com eficiência de 60% (datasheet)'],
], [3.6, 1.8, 2, 5])
d.P('A corrente no trilho de 5 V é a soma das três cargas, já que os reguladores lineares consomem na entrada a mesma corrente que entregam. O resultado fica abaixo do limite de 1 A do conversor U4:')
d.EQ('I_{5V} = I_{3V3} + I_{GPS} + I_{PS1} ≈ 113 + 50 + 122 ≈ 285 mA')
d.P('Com uma eficiência estimada de 90% no conversor (o datasheet informa até 96%), a corrente tirada da bateria de 12 V é:')
d.EQ('I_{12V} ≈ (5 V × 0,285 A) / (0,90 × 12 V) ≈ 0,13 A')
d.P('Esse valor fica bem abaixo da corrente de manutenção do fusível (0,5 A). A queda de tensão até a entrada do conversor vem do diodo D4 (cerca de 0,45 V, estimado para essa corrente) e da resistência do fusível (até cerca de 1 Ω, estimada):')
d.EQ('V_{IN_P} ≈ 12 − 0,45 − 0,13 × 1 ≈ 11,4 V')
d.P('Como o conversor funciona a partir de 6,5 V, a placa continua ligada mesmo com a bateria bem descarregada. O regulador U1 dissipa:')
d.EQ('P_{U1} = (5 − 3,3) V × 0,113 A ≈ 0,19 W')
d.P('Essa potência é aceitável para o encapsulamento SOT-23-5. O TVS de 18 V conduz antes dos 36 V que o conversor suporta e não atua com os 12 V normais da bateria.')

d.H2('5.3 Circuito mínimo do microcontrolador')
d.ITEM('**Desacoplamento:** um capacitor de 100 nF colado em cada pino VDD (pinos 1 e 17) e um de 10 µF perto do chip.')
d.ITEM('**VDDA (pino 15):** 1 µF e 100 nF junto ao pino. Não há ferrite porque esta versão não usa o ADC; ele pode entrar quando os sensores do pedal forem lidos pela placa.')
d.ITEM('**Reset:** o NRST tem pull-up interno. Um capacitor de 100 nF para o GND filtra ruído, e o pino também vai ao conector SWD (J2, pino 5).')
d.ITEM('**Boot:** o pino PB8-BOOT0 tem um resistor de 10 kΩ para o GND (R1). Assim, o chip sempre parte da flash, e o mesmo pino aciona o LED de estado depois da partida (acende em nível alto, com 1 kΩ em série).')
d.ITEM('**Depuração:** J2 (VDD, SWCLK, GND, SWDIO, NRST) para o ST-Link, e J3 para a serial de depuração (USART2).')
d.P('**Clock.** O oscilador interno HSI16 tem tolerância de ±1% (datasheet). Para o CAN a 500 kbit/s, com 16 quanta por bit e SJW de 2 quanta, a tolerância máxima do oscilador, pelas regras de sincronismo do protocolo, é o menor entre SJW/(20·NBT) e PS2/(2·(13·NBT − PS2)), com NBT = 16 e SJW = PS2 = 2:')
d.EQ('Δf ≤ min(2/320 ; 2/412) = min(0,625% ; 0,485%) = 0,485%')
d.P('Como ±1% está acima desse limite, a placa usa um cristal de 16 MHz (Y1, carga de 8 pF). Os capacitores C9 e C10 foram escolhidos considerando uma capacitância parasita estimada de cerca de 4,6 pF:')
d.EQ('C_{L} = C9·C10 / (C9 + C10) + C_{par} ≈ 3,4 + 4,6 ≈ 8 pF')

d.H2('5.4 Cartão microSD')
d.P('O cartão usa o SPI1 (PA4 a PA7). As linhas CS, MOSI e MISO, e também DAT1 e DAT2, que não são usadas no modo SPI, têm resistores de pull-up de 10 kΩ. Eles mantêm o cartão em estado definido enquanto o microcontrolador inicia e evitam que o cartão saia do modo SPI. Como as linhas são acionadas em push-pull pelo SPI, os resistores não limitam a velocidade: com 10 kΩ, cada um consome no máximo 0,33 mA. O soquete tem 100 nF e 10 µF junto ao pino de alimentação, e a carcaça vai ao GND.')

d.H2('5.5 CAN isolado')
d.P('O conversor UCC12051-Q1 (PS1) gera `+5V_ISO` a partir dos 5 V da placa. O pino SEL ligado a VISO fixa a saída em 5,0 V, dentro da faixa de 4,75 a 5,25 V que o ISO1050 exige. O ISO1050 (U3) faz, em um só chip, a isolação e a camada física do CAN. Do lado isolado ficam:')
d.ITEM('o protetor NUP2105 (D3), contra descargas eletrostáticas e picos nas linhas CANH e CANL;')
d.ITEM('a terminação de 120 Ω (R9, 1206), ligada por um jumper (JP1), para que a placa possa ficar no meio ou na ponta do barramento;')
d.ITEM('o conector J5, para o inversor.')
d.P('O resistor de 120 Ω casa com a impedância do par trançado; com uma terminação em cada ponta, o barramento mede 60 Ω. Com cerca de 2 V diferenciais no estado dominante, ele dissipa uns 33 mW, bem abaixo dos 250 mW do encapsulamento 1206. O resistor R8 (10 kΩ, pull-up em `CAN_TX`) mantém o barramento livre enquanto o microcontrolador inicia.')
d.P('No layout, a região isolada precisa ficar separada do resto da placa. Para tensões de 50 a 150 V, o regulamento (EV.7.5.7) pede pelo menos 1,0 mm de distância pelo ar e 5,0 mm pela superfície da placa (1,0 mm com verniz). Embaixo do PS1 e do U3 não deve haver cobre em nenhuma camada.')

d.H2('5.6 Sensores')
d.P('A IMU LSM6DSV16X usa o SPI3 (PB3 a PB5, com CS em PA15) e avisa quando há dados novos pela interrupção INT1, ligada ao PB0. O GPS é um módulo externo, ligado por cabo ao conector J1, e usa a USART1 nos pinos PB6 e PB7. Os pinos PA9 e PA10 foram evitados porque o periférico USB-C (UCPD) do G431 tem resistores de pull-down neles. As três linhas do GPS têm resistores de 100 Ω em série, perto do conector, que limitam a corrente se o cabo encostar em outra tensão.')

d.H2('5.7 Proteções')
d.TAB('Proteções da placa de produção', ['Ponto', 'Proteção', 'Contra'], [
    ['Entrada de 12 V', 'F1 (PTC 0,5 A), D4 (Schottky), D1 (TVS 18 V), C19', 'Curto, inversão de polaridade, picos'],
    ['Barramento CAN', 'ISO1050, UCC12051, NUP2105', 'Diferença de potencial com o pack, ESD'],
    ['Cabo do GPS', 'R10 a R12 (100 Ω) e regulador U6 dedicado', 'Curto no cabo externo'],
    ['Cartão microSD', 'Pull-ups de 10 kΩ', 'Estados indefinidos na partida'],
    ['CAN_TX', 'Pull-up R8 (10 kΩ)', 'Ocupar o barramento durante o reset'],
    ['BOOT0', 'Pull-down R1 (10 kΩ)', 'Partir do bootloader por engano'],
], [2.6, 5, 4])

d.H2('5.8 Verificação elétrica (ERC)')
d.P('A compilação do projeto no Altium (Project > Validate PCB Project) terminou sem erros (Figura 8). Durante a revisão, o ERC apontou e foram corrigidos: um pino de alimentação do ISO1050 sem ligação, o conflito entre o pino +Vout do TSR 1-2450SM (definido como saída no símbolo do fabricante e redefinido como alimentação) e as entradas dos reguladores, e pinos sem uso, que receberam a diretiva No ERC. Os avisos que permanecem são de dois tipos, sem efeito elétrico: objetos fora da grade (os símbolos usam grade de 100 mil e a folha estava em 1 mm) e portas sem direção definida ligadas a pinos de entrada e saída do microcontrolador.')
d.FIG(F('erc.png'), 'Painel de mensagens do Altium após a compilação, sem erros', 16)

d.H2('5.9 Layout')
d.P('A Figura 9 mostra a primeira versão do layout, de duas camadas, com todos os componentes posicionados e roteados. Esta versão foi feita para demonstrar o fluxo completo do esquemático até a placa e ainda não segue todos os critérios de projeto. Para a versão de fabricação, ficam previstas as seguintes regras:')
d.ITEM('plano de GND na camada de baixo, e um plano `GND_ISO` separado, só na região isolada;')
d.ITEM('capacitores de desacoplamento colados aos pinos de alimentação de cada chip;')
d.ITEM('cristal junto aos pinos 2 e 3 do microcontrolador, com trilhas curtas;')
d.ITEM('CANH e CANL roteados como par diferencial até o conector do CAN;')
d.ITEM('nenhum cobre sob PS1 e U3, e as distâncias do item 5.5 entre os dois lados da barreira;')
d.ITEM('IMU longe de furos de fixação, conectores e do conversor de 5 V;')
d.ITEM('verificação de regras de projeto (DRC) com os limites da fabricante escolhida e geração dos arquivos Gerber.')
d.FIG(F('pcb3d.png'), 'Visualização 3D da primeira versão do layout da TCU', 16)
d.P('A lista de materiais, com códigos de fabricante e quantidades, está em `hardware/producao/` no repositório, junto com os arquivos do Altium.')

# =====================================================================
d.H1('6. Firmware')
d.H2('6.1 Ferramentas')
d.P('O firmware é compilado com `arm-none-eabi-gcc` e um Makefile próprio, no WSL. A gravação e a depuração usam o OpenOCD e o GDB, ligados ao chip pelo ST-Link por SWD (`make flash`, `make openocd` e `make debug`). O comando `make test` compila e roda os testes no PC. Na Blue Pill, o programa ocupa 20,6 KB de flash e 3,0 KB de RAM.')

d.H2('6.2 Camadas')
d.P('O firmware segue a arquitetura do laboratório 13 da disciplina: cada camada só conhece as de baixo, e os drivers ficam separados da aplicação (Tabela 8).')
d.TAB('Camadas do firmware', ['Pasta', 'Responsabilidade'], [
    ['`app/`', 'Aplicação: tarefas da TCU, decodificação dos quadros CAN e montagem do CSV'],
    ['`hal/`', 'Interface no estilo Arduino: millis, delay, pinMode, can, serial e sdlog'],
    ['`bsp/`', 'Mapa de pinos e clock de cada placa (Blue Pill ou Nucleo)'],
    ['`stm32/`', 'Drivers por registrador: RCC, GPIO, CAN, SPI e USART, com uma pasta por chip'],
    ['`armv7m/`', 'Núcleo Cortex-M: acesso a registradores, NVIC e SysTick'],
    ['`lib/fatfs/`', 'Sistema de arquivos FAT32 (FatFs R0.15a, de terceiros)'],
], [2.2, 9])

d.H2('6.3 Drivers')
d.P('**Clock.** O F103 parte do HSI de 8 MHz. O driver liga o cristal externo de 8 MHz e multiplica por 2 no PLL, chegando a 16 MHz. Se o cristal não partir, usa o HSI (8 MHz ÷ 2 × 4).')
d.P('**CAN.** O driver calcula o registrador de tempo de bit (BTR), configura um filtro que aceita todos os quadros e liga a interrupção de recepção. O trecho a seguir mostra a inicialização:')
d.CODE('''
int stm32_can_init(uint32_t clock_hz, uint32_t kbps, bool listen_only)
{
  uint32_t btr;
  if (stm32_can_timing(clock_hz, kbps, &btr) < 0)
      return -1;
  stm32_rcc_enable(STM32_RCC_APB1ENR, RCC_APB1ENR_CAN1EN);
  enter_init();                               /* INRQ: modo de configuracao */
  modifyreg32(STM32_CAN1_MCR, 0, CAN_MCR_TXFP);
  putreg32(btr | (listen_only ? CAN_BTR_SILM : 0), STM32_CAN1_BTR);

  /* Filtro 0 com mascara zero: passa tudo */
  modifyreg32(STM32_CAN1_FMR, 0, CAN_FMR_FINIT);
  modifyreg32(STM32_CAN1_FM1R, 1, 0);
  modifyreg32(STM32_CAN1_FS1R, 0, 1);
  modifyreg32(STM32_CAN1_FFA1R, 1, 0);
  putreg32(0, STM32_CAN1_F0R1);
  putreg32(0, STM32_CAN1_F0R2);
  modifyreg32(STM32_CAN1_FA1R, 0, 1);
  modifyreg32(STM32_CAN1_FMR, CAN_FMR_FINIT, 0);

  /* Interrupcao a cada quadro: no CAN e no NVIC */
  putreg32(CAN_IER_FMPIE0, STM32_CAN1_IER);
  putreg32(ARMV7M_NVIC_ISER_BIT(STM32_IRQ_CAN1_RX0),
           ARMV7M_NVIC_ISER(STM32_IRQ_CAN1_RX0));
  modifyreg32(STM32_CAN1_MCR, CAN_MCR_INRQ, 0);   /* entra no barramento */
  return 0;
}
''')
d.P('A FIFO de recepção do bxCAN guarda só 3 quadros, e uma gravação no cartão pode prender o laço principal por dezenas de milissegundos. Por isso, a interrupção copia cada quadro para um buffer circular de 128 posições, e a aplicação o esvazia no laço principal. Quadros perdidos por falta de espaço são contados e avisados pela serial.')
d.P('**SPI.** O SPI1 trabalha como mestre, no modo 0, com 8 bits. A inicialização do cartão roda a 250 kHz (16 MHz ÷ 64), abaixo dos 400 kHz que o cartão exige nessa fase. Depois o clock passa a 4 MHz (16 MHz ÷ 4).')
d.P('**USART e SysTick.** A USART2 envia o log em texto a 115200 bit/s. O SysTick gera a base de tempo de 1 ms usada por `millis()` e `delay()`.')

d.H2('6.4 Aplicação')
d.P('A aplicação é um laço cooperativo: cada tarefa roda quando o seu período vence, sem sistema operacional (Tabela 9).')
d.TAB('Tarefas da aplicação', ['Período', 'Tarefa'], [
    ['Contínuo', 'Esvazia o buffer do CAN e decodifica cada quadro'],
    ['20 ms', 'Envia o quadro de estado 0x500'],
    ['50 ms', 'Pede ao inversor, por SDO, o valor do acelerador (alternando 2620h e 2220h)'],
    ['100 ms', 'Monta uma linha do CSV e a envia à serial e ao cartão'],
    ['1 s', 'Grava o cartão (f_sync), envia o heartbeat 0x710 e trata bus-off'],
    ['2 s', 'Tenta abrir o cartão de novo, se ele faltou'],
    ['Contínuo', 'LED: pisca devagar gravando e rápido sem cartão'],
], [2, 9])
d.P('Cada vez que a placa liga, é criado um arquivo novo (`ECU000.CSV`, `ECU001.CSV`...), e nenhum é apagado. Um campo fica vazio quando o sinal não chegou nos últimos 500 ms. Como o cartão é gravado a cada segundo, desligar a placa perde no máximo o último segundo de dados.')

# =====================================================================
d.H1('7. Protocolos de comunicação')
d.H2('7.1 CAN')
d.P('O barramento usa quadros de 11 bits (CANopen) para o inversor e de 29 bits para o BMS, a 500 kbit/s. Com o clock de 16 MHz, o driver usa o divisor BRP = 2 e divide cada bit em 16 quanta (tq): 1 de sincronismo, TS1 = 13 e TS2 = 2:')
d.EQ('f_{bit} = 16 MHz / (2 × (1 + 13 + 2)) = 500 kbit/s')
d.P('A amostragem fica em (1 + 13)/16 = 87,5% do bit, o valor usado pelo CANopen. A Tabela 10 lista os quadros da TCU.')
d.TAB('Quadros CAN usados pela TCU', ['ID', 'Sentido', 'Conteúdo', 'Período'], [
    ['0x500', 'TCU → painel', '8 bytes: byte 1 = acelerador (%); byte 4, bit 2 = falha de leitura', '20 ms'],
    ['0x601', 'TCU → inversor', 'Pedido SDO de leitura: 0x40, índice (2620h ou 2220h), subíndice 0', '50 ms'],
    ['0x710', 'TCU → todos', 'Heartbeat CANopen da TCU (nó 0x10): 1 byte, 0x05', '1 s'],
    ['0x581', 'Inversor → TCU', 'Resposta SDO com o valor pedido', 'Após cada pedido'],
    ['0x381, 0x481, 0x444', 'Inversor → todos', 'TPDOs: rotação, torque, temperaturas e tensão do barramento CC, conforme o arquivo .dcf do inversor', 'Configurado no inversor'],
    ['0x701 / 0x081', 'Inversor → todos', 'Heartbeat (estado NMT) / falhas (EMCY)', '500 ms / em evento'],
    ['0x19B5xxxx', 'BMS → todos', 'Tensões e temperaturas das células, estado de carga', 'Configurado no BMS'],
], [2.4, 2.4, 5.2, 2])
d.P('Um quadro de 8 bytes tem cerca de 111 bits, ou cerca de 135 com os bits de enchimento. Os três quadros da TCU, enviados 50, 20 e 1 vez por segundo, ocupam uma fração pequena dos 500 kbit/s:')
d.EQ('(50 + 20) × 135 + 1 × 66 ≈ 9,5 kbit/s ≈ 1,9%')

d.H2('7.2 SPI do cartão')
d.P('O cartão funciona no modo SPI: o mestre seleciona o cartão com CS em nível baixo e troca bytes em modo 0 (CPOL = 0, CPHA = 0), com o bit mais significativo primeiro. A partida é feita a 250 kHz, começando pelo comando CMD0, e a transferência de blocos de 512 bytes a 4 MHz. O FatFs organiza esses blocos no formato FAT32, que o Windows abre diretamente.')

d.H2('7.3 Serial')
d.P('A USART2 trabalha em 115200 bit/s, 8 bits, sem paridade e com 1 bit de parada. Com 16 MHz, o divisor é 16 000 000 / 115 200 ≈ 139, o que dá 115 108 bit/s, um erro de 0,08%.')

# =====================================================================
d.H1('8. Ferramentas auxiliares e painel')
d.P('Para levantar o mapa CAN e testar a bancada, foram feitos outros três firmwares, também no repositório:')
d.ITEM('**Sniffer ESP32:** só escuta o barramento e decodifica cada quadro usando o dicionário de objetos gerado do arquivo .dcf do inversor (script `dcf2c.py`).')
d.ITEM('**Sniffer STM32:** versão do sniffer para o G431.')
d.ITEM('**Painel do piloto:** firmware para a tela Waveshare de 7 polegadas (ESP32-S3, ESP-IDF e LVGL), que lê o barramento e mostra os dados (Figura 10).')
d.FIG(F('painel.png'), 'Tela do painel do piloto (modo de demonstração)', 14)

# =====================================================================
d.H1('9. Plano de testes e resultados')
d.P('A Tabela 11 reúne o plano de testes, o critério de sucesso de cada teste e o resultado obtido.')
d.TAB('Plano de testes e resultados', ['Teste', 'Critério de sucesso', 'Resultado'], [
    ['T1. Testes no PC (`make test`)', 'Acesso a registradores, delay, tempo de bit (F103 e G431) e CSV sem falhas', 'OK: todos passaram; 29 verificações do CSV, 0 falhas'],
    ['T2. Simulador da Blue Pill', 'Firmware completo contra chip, cartão e inversor simulados, sem perder quadros', 'OK: 44 s simulados, 311 linhas, 12 884 quadros, 0 perdidos, com e sem cristal'],
    ['T3. Gravação por SWD', 'OpenOCD grava e confere a flash', 'OK: "Verified OK"'],
    ['T4. Clock', 'PLL a partir do cristal, 16 MHz', 'OK: RCC_CFGR = 0x0001000A (HSE × 2, PLL ativo)'],
    ['T5. Tempo de bit', '500 kbit/s, amostragem em 87,5%, modo normal', 'OK: CAN_BTR = 0x011C0001, sem SILM e LBKM'],
    ['T6. Caminho de transmissão', 'Sem outro nó: erro de ACK, sem erro de bit, sem bus-off', 'OK: CAN_ESR = 0x00800033 (erro de ACK, TEC = 128)'],
    ['T7. Recepção por outro nó (ESP32)', 'Cerca de 71 quadros/s (50 + 20 + 1)', 'OK: cerca de 71 quadros/s, a 25 kbit/s'],
    ['T8. Isolação e terminação', 'GND contra GND isolado aberto; 60 Ω no barramento', 'OK (Tabela 4)'],
    ['T9. Gravação no cartão real', 'Arquivo novo a cada partida, uma linha a cada 100 ms, legível no PC', 'OK: arquivos ECU000 a ECU059.CSV (Figura 11)'],
    ['T10. Depuração com GDB', 'Breakpoint, pilha, variáveis e registradores', 'OK (seção 10)'],
], [3.3, 4.4, 4.4])
d.P('No teste T6, a TCU foi ligada ao barramento sem nenhum outro nó. Nesse caso, ninguém confirma os quadros: o esperado é o erro de ACK (código 3 no campo LEC), com o contador de erros de transmissão parado em 128 (estado passivo de erro) e sem bus-off. Foi exatamente isso que apareceu. Se o caminho do TX até o barramento e de volta ao RX estivesse interrompido, o erro seria de bit, e não de ACK. Assim, o teste confirma o caminho completo pelo isolador e pelo transceptor.')
d.P('No teste T9, o cartão gravado na bancada foi lido no PC (Figura 11). Cada partida gerou um arquivo novo, e as linhas aparecem a cada 100 ms. A primeira linha sai cerca de 1,9 s após a partida, tempo gasto na inicialização do cartão. Como a bancada estava sem outro nó no barramento, os campos de dados ficam vazios e o contador de quadros fica em zero, o comportamento previsto para sinais ausentes.')
d.FIG(F('csv.png'), 'Arquivo CSV gravado pela TCU de bancada, aberto no Excel', 15)
d.P('No teste T7, a demonstração usou 25 kbit/s por causa do transceptor lento do ESP32, e a TCU ficou no modo de autoteste do bxCAN, que transmite sem esperar ACK. A taxa medida bateu com a soma dos três quadros da TCU: 50 por segundo do 0x500, 20 do 0x601 e 1 do 0x710.')

# =====================================================================
d.H1('10. Depuração com GDB')
d.P('A sessão de depuração usa dois terminais: `make openocd`, que abre a ponte entre o GDB e o ST-Link, e `make debug`, que grava o programa, para em `setup()` e aceita comandos. O trecho abaixo é a saída real de uma sessão na Blue Pill. Ela mostra o programa parado no início de `setup()`, um breakpoint em `log_line()`, a pilha de chamadas (`bt`), a leitura do contador de milissegundos (`$1 = 100`, a primeira linha do CSV, 100 ms após a partida) e a leitura da estrutura `g_reg`, ainda vazia porque nenhum quadro havia chegado:')
d.CODE('''
Loading section .text, size 0x4d2c lma 0x80000ec
Start address 0x08000100, load size 20628
Temporary breakpoint 1, setup () at app/src/ecu.c:107
107	  pinMode(PIN_LED, OUTPUT);
#0  setup () at app/src/ecu.c:107
#1  0x080000f8 in main () at main.c:19
Breakpoint 2 at 0x800027e: file app/src/ecu.c, line 72.
Breakpoint 2, log_line () at app/src/ecu.c:72
72	  n = registro_linha(&g_reg, millis(), line, sizeof(line));
#0  log_line () at app/src/ecu.c:72
#1  0x08000440 in loop () at app/src/ecu.c:148
#2  0x080000fc in main () at main.c:23
$1 = 100
$2 = {valor = {0 <repeats 12 times>}, quando = {0 <repeats 12 times>},
      visto = {false <repeats 12 times>}, quadros = 0}
''')
d.P('Os registradores dos periféricos foram lidos pelo OpenOCD com o programa rodando. São os valores usados nos testes T4 a T6:')
d.CODE('''
> mdw 0x40021004          (RCC_CFGR)
0x40021004: 0001000a
> mdw 0x40006400 3        (CAN_MCR, CAN_MSR, CAN_TSR)
0x40006400: 00010004 00000900 82000008
> mdw 0x40006418 2        (CAN_ESR, CAN_BTR)
0x40006418: 00800033 011c0001
''')
d.P('Em CAN_MCR, o bit INRQ está em 0, ou seja, o controlador saiu do modo de configuração. Em CAN_BTR, BRP = 1, TS1 = 12 e TS2 = 1 (os campos guardam o valor menos 1), o que confirma os 16 quanta da equação (7). Em CAN_ESR, TEC = 0x80 e LEC = 3, o erro de ACK esperado sem outro nó no barramento.')

# =====================================================================
d.H1('11. Conclusão')
d.P('O firmware atendeu ao esperado em todos os testes feitos: o clock, o tempo de bit e o modo do CAN foram confirmados pelos próprios registradores do chip; o caminho de transmissão pelo isolador e pelo transceptor foi validado; e um segundo nó (ESP32) recebeu os três quadros da TCU na taxa prevista. No PC, os testes e o simulador rodaram o firmware completo por 44 s simulados sem perder nenhum quadro.')
d.P('A bancada também mostrou por que a isolação precisa estar no projeto desde o início: o barramento do inversor é referenciado ao pack de tração, e foi preciso medir a isolação antes de cada ligação. Por isso, a placa de produção troca o conjunto ADuM1201, B0505S e TJA1050 por um transceptor isolado e uma fonte isolada regulada.')
d.P('Ficam para as próximas etapas: concluir o roteamento, o DRC e os Gerbers da placa de produção; montar e medir a placa (consumo e tensões); testar o firmware do G431, que hoje só foi compilado, e acrescentar a leitura da IMU e do GPS; e ligar a TCU ao inversor energizado.')

# =====================================================================
d.H1('12. Contribuição e uso de inteligência artificial')
d.P('**Contribuição.** O trabalho foi feito por um único integrante, Henry Felipe Silva Sousa, responsável por todas as decisões de projeto, pela montagem e pelas medições da bancada, pelo desenho do esquemático e do layout no Altium e pelos testes.')
d.P('**Uso de IA.** Foi usado o Claude Code, da Anthropic, como agente de programação. Sob orientação do aluno, ele escreveu e revisou partes do firmware, dos testes e do simulador; conferiu o esquemático contra os datasheets; fez cálculos de apoio; gerou documentação do repositório; e redigiu este relatório. O aluno é o dono do código e o responsável por ele: definiu os requisitos, revisou as mudanças, montou o hardware, fez as medições e conferiu os resultados apresentados.')

# =====================================================================
d.H1('Referências')
for r in [
    'STMICROELECTRONICS. RM0008: STM32F101xx, STM32F102xx, STM32F103xx, STM32F105xx and STM32F107xx reference manual.',
    'STMICROELECTRONICS. RM0440: STM32G4 Series reference manual.',
    'STMICROELECTRONICS. DS12589: STM32G431x6/x8/xB datasheet.',
    'STMICROELECTRONICS. LSM6DSV16X datasheet.',
    'TEXAS INSTRUMENTS. ISO1050: isolated CAN transceiver, datasheet.',
    'TEXAS INSTRUMENTS. UCC12051-Q1: isolated DC/DC converter, datasheet.',
    'TRACO POWER. TSR 1SM series datasheet.',
    'U-BLOX. NEO-M8 data sheet (UBX-15031086).',
    'SEVCON. Gen4 Product Manual, versão 3.4.',
    'SAE INTERNATIONAL. Formula SAE Rules 2027, seção EV.7.5.',
    'CHAN, ELM. FatFs: generic FAT filesystem module, R0.15a.',
    'CARVALHO, D. P. Laboratório 13 de Sistemas Embarcados. Uberlândia: UFU.',
]:
    d.body.append(f'<w:p><w:pPr><w:spacing w:after="120" w:line="240" w:lineRule="auto"/><w:jc w:val="left"/></w:pPr>{d.runs(r)}</w:p>')

capa = [
    ('PROCESSAMENTO DIGITAL DE SINAIS', 'SISTEMAS EMBARCADOS'),
    ('TRABALHO 7 – PROJETO DE FILTROS FIR E BUTTERWORTH', 'TRABALHO FINAL – UNIDADE DE TELEMETRIA (TCU) PARA O FÓRMULA SAE ELÉTRICO'),
]
saida = sys.argv[1]
d.salvar(saida, capa, 'Trabalho Final de Sistemas Embarcados – TCU FSAE')
print('ok', d.nfig, 'figuras', d.ntab, 'tabelas', d.neq, 'equações')
