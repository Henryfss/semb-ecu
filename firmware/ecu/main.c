/****************************************************************************
 * main.c
 *
 *   Copyright (C) 2021 Daniel P. Carvalho. All rights reserved.
 *   Authors: Daniel P. Carvalho <daniel.carvalho@ufu.br>
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include "arduino.h"
#include "hal_init.h"

int main(void)
{
  init();
  setup();

  while(1)
    {
      loop();
    }

  return 0;
}
