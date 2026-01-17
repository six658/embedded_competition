/*
 * Copyright (C) 2023 HiHope Open Source Organization .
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

#include "cmsis_os2.h"
#include "ohos_init.h"
#include "iot_gpio.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include "hi_adc.h"
#include "hi_errno.h"
#define MOTOR_TASK_GPIO 10
#define LED_TASK_STACK_SIZE 1024
#define LED_TASK_PRIO 25
#define DELAY_TICKS_50 (50)
#define GPIO_HIGH (1)
#define GPIO_LOW (0)
#define PWM_PIN_NAME 6

#define IOT_PWM_DUTY_MAX 100
#define PWM_FREQ_DIVITION 64000
#define DELAY_US 250000
#define STACK_SIZE (4096)
#define PWM_PORT_NUM (3)
#define DOUBLE (2)
extern moisture_threshold;
extern hi_u16 moisture_value;
extern float temp_value;
extern float temp_threshold;
static void *GpioTask(void)
{

    IoTGpioInit(MOTOR_TASK_GPIO);
    IoTGpioSetDir(MOTOR_TASK_GPIO, IOT_GPIO_DIR_OUT);
     hi_io_set_func(PWM_PIN_NAME, HI_IO_FUNC_GPIO_6_PWM3_OUT);
    IoTPwmInit(PWM_PORT_NUM);
    while (1)
    {
        if ((unsigned int)moisture_value < (unsigned int)moisture_threshold)
        {
            printf("Watering!\n");
            IoTGpioSetOutputVal(MOTOR_TASK_GPIO, GPIO_HIGH);
            osDelay(DELAY_TICKS_50);
        }
        else
        {
            printf("NotWatering!\n");
            IoTGpioSetOutputVal(MOTOR_TASK_GPIO, GPIO_LOW);
            osDelay(DELAY_TICKS_50);
        }
        if (temp_value > temp_threshold)
        {
            IoTPwmStart(PWM_PORT_NUM, 50, PWM_FREQ_DIVITION);
            osDelay(100);
        }
       else{
          IoTPwmStop(PWM_PORT_NUM);
          osDelay(100);
       }
    }
    return NULL;
}

static void GpioExampleEntry(void)
{
    osThreadAttr_t attr;
    IoTGpioInit(PWM_PIN_NAME);
    attr.name = "GpioTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = LED_TASK_STACK_SIZE;
    attr.priority = LED_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)GpioTask, NULL, &attr) == NULL)
    {
        printf("[GpioExample] Falied to create GpioTask!\n");
    }
}
SYS_RUN(GpioExampleEntry);
