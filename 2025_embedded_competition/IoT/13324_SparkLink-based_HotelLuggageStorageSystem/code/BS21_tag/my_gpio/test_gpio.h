#ifndef TEST_GPIO_H
#define TEST_GPIO_H 

#include "boards.h"
#include "pinctrl.h"
#include "gpio.h"
#include "soc_osal.h"
#include "app_init.h"

#define BLINKY_PIN 6
#define BLINKY_DURATION_MS        500

void gpio_init();

void button_reboot();
#endif