#ifndef BUTTON_HANDLER_H
#define BUTTON_HANDLER_H

#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "watchdog.h"
#include "app_init.h"



void Formation_1(pin_t pin, uintptr_t param);

void send_data_server(void);

#endif 