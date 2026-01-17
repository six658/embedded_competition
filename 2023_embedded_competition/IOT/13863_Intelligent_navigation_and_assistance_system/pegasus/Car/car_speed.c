/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <unistd.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "hi_pwm.h"
#include "hi_gpio.h"
#include "hi_io.h"
// #include "motor_control.h"

#define IOT_PWM_PORT_PWM0   0
#define IOT_PWM_PORT_PWM1   1
#define IOT_PWM_PORT_PWM2   2
#define IOT_PWM_PORT_PWM3   3
#define IOT_PWM_PORT_PWM4   4
#define IOT_FREQ            65535

void pwm_init(void)
{
    hi_gpio_init();
    hi_io_set_func(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_PWM3_OUT);
    hi_io_set_func(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_PWM4_OUT);
    hi_io_set_func(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_PWM0_OUT);
    hi_io_set_func(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_PWM1_OUT);
    
    hi_pwm_init(IOT_PWM_PORT_PWM3);
    hi_pwm_init(IOT_PWM_PORT_PWM4);
    hi_pwm_init(IOT_PWM_PORT_PWM0);
    hi_pwm_init(IOT_PWM_PORT_PWM1);

}

//void car_stop(void);




void car_forward0()
{
    printf("slow forward");
    hi_pwm_start(IOT_PWM_PORT_PWM1,1250,1500);
    hi_pwm_start(IOT_PWM_PORT_PWM3,965,1500);
    

}
void car_right0()
{
     printf("slow right");
    hi_pwm_start(IOT_PWM_PORT_PWM3,1000,1500);
}
void car_left0()
{
     printf("slow left");
    hi_pwm_start(IOT_PWM_PORT_PWM1,1000,1500);
}

void car_stop0(void)
{
    printf("slow stop");
    IoTPwmStop(IOT_PWM_PORT_PWM0);
    IoTPwmStop(IOT_PWM_PORT_PWM1);
    IoTPwmStop(IOT_PWM_PORT_PWM2);
    IoTPwmStop(IOT_PWM_PORT_PWM3);
}