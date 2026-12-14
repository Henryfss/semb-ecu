#############################################################################
# Makefile - firmware da ECU (Blue Pill STM32F103 ou NUCLEO-G431KB)
#
# Este arquivo tambem e material de estudo: os comentarios explicam o
# PORQUE de cada decisao, nao apenas o que cada linha faz.
#
# Uso:
#   make                 compila para a Blue Pill: ecu-bluepill.elf e .bin
#   make PLACA=nucleo    o mesmo para a NUCLEO-G431KB (vale com todo comando)
#   make flash           compila (se preciso) e grava na placa pelo ST-Link
#   make openocd         abre a ponte gdb <-> ST-Link (deixe rodando)
#   make debug           grava e depura com o gdb (em outro terminal)
#   make test            roda os testes no PC (gcc nativo), sem a placa
#   make clean           apaga tudo que foi gerado
#   make -n              mostra os comandos SEM executa-los (dry run)
#   make CC=outro-gcc    sobrescreve uma variavel pela linha de comando
#
# Requisitos: toolchain arm-none-eabi-gcc no PATH e, para gravar, openocd.
#
# Secoes:
#   1. Toolchain
#   2. Diretorios e flags
#   3. Fontes e objetos (e a diferenca entre = e :=)
#   4. Regras
#   5. Dependencias automaticas de headers
#   6. Limpeza
#   7. Testes no PC
#############################################################################

#############################################################################
# 1. Toolchain
#
# Programas em variaveis: trocar de compilador exige mudar uma linha so, e
# quem usa o Makefile pode sobrescrever pela linha de comando.
# Aqui usamos "=" porque sao apenas valores constantes (ver secao 3).
#############################################################################

PLACA    = bluepill
PROGNAME = ecu-$(PLACA)

CC = arm-none-eabi-gcc
LD = arm-none-eabi-gcc
CP = arm-none-eabi-objcopy
RM = rm -rf
GDB = arm-none-eabi-gdb

# O que muda de uma placa para a outra. Todo o resto do projeto e comum.
#   CHIP       pasta dos drivers (stm32/) e nome do linker script
#   MCPU       nucleo do processador
#   OCDTARGET  arquivo do openocd para o chip. "CPUTAPID 0" aceita qualquer
#              identificacao: ha Blue Pill com chip compativel, nao ST.

ifeq ($(PLACA),bluepill)
CHIP      = f103
MCPU      = cortex-m3
OCDTARGET = -c "set CPUTAPID 0" -f target/stm32f1x.cfg
else ifeq ($(PLACA),nucleo)
CHIP      = g431
MCPU      = cortex-m4
OCDTARGET = -f target/stm32g4x.cfg
else
$(error PLACA deve ser bluepill ou nucleo)
endif

# Gravacao: openocd conversa com o ST-Link e com o STM32.

OPENOCD  = openocd
OCDFLAGS = -f interface/stlink.cfg $(OCDTARGET)

#############################################################################
# 2. Diretorios e flags
#############################################################################

# Objetos (.o) ficam em OBJDIR e arquivos de dependencia (.d) em DEPDIR,
# espelhando a arvore de fontes. Assim a raiz do projeto fica limpa e
# "make clean" so precisa apagar duas pastas.

# Uma subpasta por placa: trocar de placa nao mistura objetos.

OBJDIR = build/$(PLACA)
DEPDIR = deps/$(PLACA)

# Onde o compilador procura os #include "...". Fica em uma lista e o -I de
# cada pasta e gerado por addprefix. Para o projeto ganhar uma pasta de
# headers, muda-se UMA linha aqui (e nada no CFLAGS). Usa ":=" porque e uma
# lista fixa (ver secao 3).

INCDIRS := app/inc armv7m/inc bsp/inc hal/inc stm32/inc stm32/$(CHIP) lib/fatfs

# Flags de compilacao:
#   -g                 informacao de depuracao
#   -mcpu=...          gera codigo para o nucleo do chip (M3 ou M4)
#   -DSTM32...         diz ao startup.c qual tabela de vetores usar
#   -mthumb            o Cortex-M so executa instrucoes Thumb
#   -O0                sem otimizacao: o depurador mostra o codigo como foi
#                      escrito. Um atraso por laco de contagem (for (...);)
#                      seria REMOVIDO com otimizacao; um atraso baseado em
#                      temporizador de hardware nao tem esse problema.
#   -Wall              habilita os avisos mais comuns
#   -ffreestanding     nao ha sistema operacional nem libc: o compilador nao
#                      deve supor que memcpy/memset existem (com -O2 ele
#                      trocaria os lacos do reset_handler por chamadas a
#                      elas, e o link falharia)
#   -I...              pastas de headers (INCDIRS)

CFLAGS = -g -mcpu=$(MCPU) -mthumb -O0 -Wall -ffreestanding \
         -DSTM32$(if $(filter f103,$(CHIP)),F103,G431) \
         $(addprefix -I,$(INCDIRS))

# Flags que pedem ao GCC para gerar, junto com o .o, um arquivo .d com a
# lista de headers que o .c incluiu (ver secao 5):
#   -MMD   gera o .d ignorando headers de sistema (<stdint.h> etc.).
#   -MP    cria um alvo vazio para cada header. Sem isso, apagar ou
#          renomear um .h faz o make falhar com "No rule to make target"
#          ate que se rode "make clean".
#   -MF    nome do arquivo .d. "$*" e o "stem" da regra de padrao: para
#          build/app/src/ecu.o o stem e app/src/ecu, e o .d fica em
#          deps/app/src/ecu.d.

DEPFLAGS = -MMD -MP -MF $(DEPDIR)/$*.d

# Flags de link:
#   -nostdlib   nao linka libc nem startup padrao (temos o nosso startup.c)
#   -lgcc       (no fim do link) rotinas do proprio compilador, como a
#               divisao de 64 bits; nao e a libc
#   -T          script que define onde cada secao vai na FLASH e na SRAM
#
# O script e uma variavel separada porque tambem entra como dependencia do
# .elf (secao 4): se ele mudar, o firmware precisa ser religado.

LDSCRIPT = stm32$(CHIP)-flash.ld
LFLAGS   = -nostdlib -T$(LDSCRIPT)

#############################################################################
# 3. Fontes e objetos
#
# "=" contra ":=":
#
#   =   expansao RECURSIVA (adiada). O lado direito NAO e avaliado na
#       definicao: fica guardado como texto e e reavaliado A CADA USO.
#
#   :=  expansao SIMPLES (imediata). O lado direito e avaliado UMA vez,
#       na linha da definicao, e o resultado fica fixo.
#
# Regra pratica:
#   - valores constantes (CC, CFLAGS...): "=" serve e e o uso comum;
#   - resultado de funcao como $(wildcard) ou $(shell): use ":=". Com "="
#     o wildcard varreria o disco de novo a cada referencia a $(SRCS).
#############################################################################

# Pastas de fontes. Todo .c dessas pastas entra no build automaticamente:
# adicionar um arquivo novo nelas nao exige editar o Makefile. Uma pasta
# NOVA, porem, precisa ser acrescentada aqui (e a de headers, em INCDIRS).
# O "." e a raiz do projeto (main.c e startup.c).

SRCDIRS := . app/src bsp/$(PLACA) hal/src stm32/$(CHIP) armv7m/src lib/fatfs
SRCS    := $(foreach d,$(SRCDIRS),$(wildcard $(d)/*.c))

# Substituicao de padrao: troca a extensao e o prefixo de cada nome.
#   app/src/ecu.c  ->  build/app/src/ecu.o
#   app/src/ecu.c  ->  deps/app/src/ecu.d

OBJS := $(patsubst %.c,$(OBJDIR)/%.o,$(SRCS))
DEPS := $(patsubst %.c,$(DEPDIR)/%.d,$(SRCS))

#############################################################################
# 4. Regras
#
# Formato de uma regra:
#
#   alvo: dependencias
#   <TAB>receita
#
# A receita DEVE comecar com TAB (nao espacos). O make so executa a
# receita se o alvo nao existir ou se alguma dependencia for mais nova.
#############################################################################

# Alvos que nao sao arquivos. Sem esta linha, se existisse um arquivo
# chamado "clean" na pasta, "make clean" diria que ja esta atualizado.

.PHONY: all clean flash openocd debug test

# A PRIMEIRA regra do arquivo e o alvo padrao (o que "make" sem argumentos
# constroi). Por isso ela vem antes do "-include" da secao 5.

all: $(PROGNAME).elf

# Link. Variaveis automaticas usadas nas receitas:
#   $@   o alvo da regra                        (ecu.elf)
#   $<   a primeira dependencia                 (na regra de padrao: o .c)
#   $^   todas as dependencias, sem repeticao
#   $*   o "stem" casado pelo % do padrao
#
# Aqui usamos $(OBJS) e nao $^ porque o linker script tambem e dependencia
# (para religar quando ele mudar), mas nao deve ser passado ao gcc como se
# fosse um arquivo de entrada: ele ja vai pela opcao -T.
#
# O .bin e gerado como efeito colateral do .elf (objcopy extrai so os bytes
# que vao para a FLASH).

$(PROGNAME).elf: $(OBJS) $(LDSCRIPT)
	$(LD) $(LFLAGS) $(OBJS) -lgcc -o $@
	$(CP) -O binary $@ $(PROGNAME).bin

# Gravacao: depende do .elf, entao recompila antes se algum fonte mudou. O
# comando de gravacao usa $< (a primeira dependencia, o .elf) e nao repete o
# nome do arquivo. "program" grava, "verify" confere o que foi gravado,
# "reset" reinicia a CPU e "exit" encerra o openocd.

flash: $(PROGNAME).elf
	$(OPENOCD) $(OCDFLAGS) -c "program $< verify reset exit"

# Depuracao via SWD, em dois terminais: no primeiro, o OpenOCD fica rodando como
# servidor (porta 3333); no segundo, o gdb se conecta a ele e le os simbolos
# (-g) do .elf. Os comandos iniciais do gdb estao em debug.gdb.

openocd:
	$(OPENOCD) $(OCDFLAGS)

debug: $(PROGNAME).elf
	$(GDB) -q -x debug.gdb $<

# Regra de padrao: ensina o make a construir QUALQUER build/x/y.o a partir
# de x/y.c. O % casa com o caminho sem extensao.
#
# Os diretorios sao criados AQUI, na receita, e nao com $(shell mkdir ...)
# no corpo do Makefile: o $(shell ...) fora de regra roda toda vez que o
# Makefile e LIDO (ate em "make clean" e em "make -n"); na receita, o mkdir
# so roda quando aquele arquivo realmente vai ser compilado.
#
# Repare que $(DEPS) NAO e dependencia desta regra. Ver secao 5.

$(OBJDIR)/%.o: %.c
	@mkdir -p $(dir $@) $(dir $(DEPDIR)/$*.d)
	$(CC) -c $(CFLAGS) $(DEPFLAGS) $< -o $@

#############################################################################
# 5. Dependencias automaticas de headers
#
# Problema: a regra acima diz que main.o depende de main.c, mas main.c
# inclui headers. Se um .h mudar, o main.o precisa ser recompilado, e o
# make nao sabe disso sozinho.
#
# Solucao em tres passos:
#   1. Ao compilar, o GCC (com -MMD -MF) escreve o .d, que e uma regra de
#      Makefile sem receita. Exemplo, deps/main.d:
#
#        build/./main.o: main.c hal/inc/arduino.h hal/inc/digital_io.h ...
#
#      (O "./" vem da raiz "." em SRCDIRS: o GCC escreve no .d o nome do
#      objeto exatamente como recebeu em -o, e o make trata build/./main.o e
#      build/main.o como o mesmo arquivo. Verificado com GNU Make 4.3.)
#
#   2. O "-include" abaixo carrega esses .d no Makefile, somando os
#      headers as dependencias de cada .o.
#   3. Na compilacao seguinte, se qualquer header mudar, o .o e refeito, e
#      o .d e regerado com a lista atualizada.
#
# Detalhes importantes:
#   - O "-" antes de include ignora arquivos inexistentes (na primeira
#     compilacao nenhum .d existe ainda).
#   - Fica DEPOIS da regra "all", senao a primeira regra dentro dos .d
#     viraria o alvo padrao.
#   - Os .d NAO sao dependencia de nada: so acrescentam dependencias aos .o.
#     Se fossem dependencia da regra do .o, cada .o dependeria de TODOS os
#     .d, e o make recompilaria tudo, sempre.
#############################################################################

-include $(DEPS)

#############################################################################
# 6. Limpeza
#############################################################################

clean:
	$(RM) build deps ecu-*.elf ecu-*.bin

#############################################################################
# 7. Testes no PC
#
# Parte da logica do firmware nao depende do hardware (macros de acesso a
# registradores, contagem de tempo...). Essa parte pode ser compilada com o
# gcc do PC e testada rapidamente, sem placa e sem gravar nada. O
# "registrador" vira uma variavel comum e o "relogio" uma funcao falsa.
#
# Cada teste e um programa com assert()/printf que o PC compila junto com o
# codigo testado e executa. Se algum teste falha, o make para com erro.
#
# Para acrescentar um teste, copie as duas linhas de um deles e troque os
# nomes (o teste e os .c que ele exercita). A lista e escrita a mao de
# proposito: cada teste precisa de um conjunto diferente de fontes.
#
# Aqui o gcc e o do PC (TESTCC), nao o arm-none-eabi-gcc; os testes nao usam
# -ffreestanding nem -nostdlib porque rodam sobre o sistema operacional.
#############################################################################

TESTCC    = gcc
TESTFLAGS = -Wall -Wextra -g $(addprefix -I,$(INCDIRS))
TESTDIR   = build/test

test:
	@mkdir -p $(TESTDIR)
	$(TESTCC) $(TESTFLAGS) tests/test_regops.c -o $(TESTDIR)/test_regops
	$(TESTDIR)/test_regops
	$(TESTCC) $(TESTFLAGS) tests/test_delay.c hal/src/delay.c -o $(TESTDIR)/test_delay
	$(TESTDIR)/test_delay
	$(TESTCC) $(TESTFLAGS) tests/test_can_timing.c stm32/g431/stm32_can_timing.c -o $(TESTDIR)/test_can_timing_g431
	$(TESTDIR)/test_can_timing_g431
	$(TESTCC) $(TESTFLAGS) -DSTM32F103 tests/test_can_timing.c stm32/f103/stm32_can_timing.c -o $(TESTDIR)/test_can_timing_f103
	$(TESTDIR)/test_can_timing_f103
	$(TESTCC) $(TESTFLAGS) -fsanitize=address,undefined tests/test_registro.c app/src/registro.c -o $(TESTDIR)/test_registro
	$(TESTDIR)/test_registro
	$(TESTCC) -Wall -g -fsanitize=address,undefined $(SIMINC) $(SIMSRC) -o $(TESTDIR)/sim_bluepill
	$(TESTDIR)/sim_bluepill
	$(TESTDIR)/sim_bluepill sem-cristal

# Simulador: o firmware da Blue Pill inteiro, menos startup.c e memoria.c (no
# PC, quem faz isso e o sistema). tests/sim vem primeiro para que o armv7m.h
# dele substitua o verdadeiro.

SIMINC = $(addprefix -I,tests/sim app/inc armv7m/inc bsp/inc hal/inc stm32/inc \
         stm32/f103 lib/fatfs)
SIMSRC = tests/sim/sim_bluepill.c $(wildcard app/src/*.c hal/src/*.c \
         armv7m/src/*.c bsp/bluepill/*.c stm32/f103/*.c) lib/fatfs/ff.c
