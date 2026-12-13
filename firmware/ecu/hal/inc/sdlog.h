/****************************************************************************
 * hal/inc/sdlog.h
 *
 *   Arquivo de log no cartao microSD. Esconde o FatFs da aplicacao.
 *
 ****************************************************************************/

#ifndef __HAL_INC_SDLOG_H
#define __HAL_INC_SDLOG_H

#include <stdbool.h>
#include <stdint.h>

/* Monta o cartao e cria ECU000.CSV, ECU001.CSV... (o primeiro nome livre; nunca
 * apaga nada) com a linha "header". Pode ser chamada de novo depois de erro. */

bool sdlogBegin(const char *header);
bool sdlogWrite(const char *text, uint32_t len);
bool sdlogSync(void); /* leva ao cartao o que ainda esta na RAM */
const char *sdlogName(void);

#endif /* __HAL_INC_SDLOG_H */
