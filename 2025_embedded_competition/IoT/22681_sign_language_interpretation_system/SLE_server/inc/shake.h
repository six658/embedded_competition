#ifndef SHAKE_H
#define SHAKE_H

#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "app_init.h"


void shake_start(void);
void shake_off(void);

#endif 