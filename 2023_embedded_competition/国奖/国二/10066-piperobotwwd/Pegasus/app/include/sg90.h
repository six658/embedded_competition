#ifndef __SG90_H__
#define __SG90_H__
#include "iot_gpio.h"
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "iot_pwm.h"
#include "hi_pwm.h"
#include "hi_gpio.h"
#include "iot_log.h"
#include "publicshare.h"
void testwhereturn(unsigned int B42_state);
void carsgogoogovoid();
void carstopvoid();
void carleft();
void carright();
void carbehind();
void clearn_startt();
void clearn_stop();
void c42_stop();
void car_stop(void);
void gpio_control (unsigned int  gpio, IotGpioValue value);
#endif