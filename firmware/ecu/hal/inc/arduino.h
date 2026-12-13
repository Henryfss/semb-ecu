/****************************************************************************
 * hal/inc/arduino.h
 *
 *   Authors: Daniel P. Carvalho <daniel.carvalho@ufu.br>
 *   Copyright (C) 2021 Daniel P. Carvalho. All rights reserved.
 *
 ****************************************************************************/

#ifndef __HAL_INC_ARDUINO_H
#define __HAL_INC_ARDUINO_H

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <stdint.h>

#include "board.h"
#include "can.h"
#include "digital_io.h"
#include "sdlog.h"
#include "serial.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/

/****************************************************************************
 * Public Functions
 ****************************************************************************/

void setup(void);

void loop(void);

/* Milissegundos desde a partida (da a volta em ~49,7 dias) */

uint32_t millis(void);

/* Espera pelo menos ms milissegundos inteiros */

void delay(uint32_t ms);

#endif /* __HAL_INC_ARDUINO_H */