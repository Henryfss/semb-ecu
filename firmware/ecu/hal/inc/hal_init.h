/****************************************************************************
 * hal/inc/hal_init.h
 *
 *   Header INTERNO da HAL: so main() deve inclui-lo.
 *
 ****************************************************************************/

#ifndef __HAL_INC_HAL_INIT_H
#define __HAL_INC_HAL_INIT_H

/* Liga o tick de 1 ms, os pinos da placa e a serial. Chamada uma unica
 * vez por main(), antes de setup(). */

void init(void);

#endif /* __HAL_INC_HAL_INIT_H */
