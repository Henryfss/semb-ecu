# Usa o LVGL que o PlatformIO baixou. Rode "pio pkg install" na pasta acima antes da primeira vez.
LVGL  ?= ../.pio/libdeps/demo/lvgl
OBJ   ?= $(HOME)/.cache/painel-obj
CFLAGS = -std=gnu11 -O2 -DLV_CONF_INCLUDE_SIMPLE -I../include -I../lib/painel -I$(LVGL) -I$(LVGL)/src
SRC_LV = $(shell find $(LVGL)/src -name '*.c')
SRC    = $(wildcard ../lib/painel/*.c) teste.c
OBJS   = $(patsubst $(LVGL)/%.c,$(OBJ)/lvgl/%.o,$(SRC_LV))

teste: $(OBJ)/teste
	mkdir -p telas
	$(OBJ)/teste

$(OBJ)/liblvgl.a: $(OBJS)
	@ar rcs $@ $^

$(OBJ)/lvgl/%.o: $(LVGL)/%.c ../include/lv_conf.h
	@mkdir -p $(dir $@)
	@$(CC) $(CFLAGS) -w -c $< -o $@

$(OBJ)/teste: $(OBJ)/liblvgl.a $(SRC) $(wildcard ../lib/painel/*.h)
	$(CC) $(CFLAGS) -Wall -Wextra $(SRC) $(OBJ)/liblvgl.a -lm -o $@

limpa:
	rm -rf $(OBJ) telas

.PHONY: teste limpa
