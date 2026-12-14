// Telas do painel em LVGL 9.2, 800 x 480. Nao sabe nada de CAN nem da placa.
#pragma once
#include "dados.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum { TEMA_SOL, TEMA_NOITE } tema_t;

// Chame uma vez, depois de criar o lv_display. demo = mostra a etiqueta "DEMO".
void ui_iniciar(tema_t tema, bool demo);
void ui_atualizar(const painel_t *p);

#ifdef __cplusplus
}
#endif
