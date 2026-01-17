#ifndef bozhong_H
#define bozhong_H
#include "common_def.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "gpio.h"
#include "pinctrl.h"
#include "duoji.h"
#define IN1_A(a) uapi_gpio_set_val(0,a);
#define IN2_B(a) uapi_gpio_set_val(1,a);
#define IN3_C(a) uapi_gpio_set_val(2,a);
#define IN4_D(a) uapi_gpio_set_val(3,a);
void bozhong_init(void);
void BOZHONG(int step4);

#endif