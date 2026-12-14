# Compila o decode.c no PC (WSL/Linux) com gcc, sem nada do ESP32.
#   make -C teste_pc          compila
#   make -C teste_pc teste    compila e roda o autoteste
DEC    = ../lib/decode
CFLAGS = -std=c99 -Wall -Wextra -Wpedantic -Wconversion -O1 -I$(DEC)

decodifica: decodifica.c $(DEC)/decode.c $(DEC)/od_sevcon.c $(DEC)/decode.h $(DEC)/od.h $(DEC)/od_sevcon.h
	$(CC) $(CFLAGS) -o $@ decodifica.c $(DEC)/decode.c $(DEC)/od_sevcon.c

teste: decodifica
	./decodifica --teste

clean:
	rm -f decodifica

.PHONY: teste clean
