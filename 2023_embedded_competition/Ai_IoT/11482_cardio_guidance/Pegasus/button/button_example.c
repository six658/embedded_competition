/*
 * Copyright (C) 2022 HiHope Open Source Organization .
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http:// www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 *
 * limitations under the License.
 */

#include <stdio.h>

#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"

#define LED_INTERVAL_TIME 30
#define LED_TASK_STACK_SIZE 512
#define LED_TASK_PRIO 25
#define NUM 1

enum LedState_
{
    LED_ON = 0,
    LED_OFF,
    LED_SPARK,
};

enum LedState_ g_ledState_ = LED_SPARK;

static int *LedTask(const char *arg)
{

    (void)arg;
    while (NUM)
    {
        switch (g_ledState_)
        {
        case LED_ON:
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
            osDelay(LED_INTERVAL_TIME);
            break;
        case LED_OFF:
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE1);
            osDelay(LED_INTERVAL_TIME);
            break;
        case LED_SPARK:
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
            osDelay(LED_INTERVAL_TIME);
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE1);
            osDelay(LED_INTERVAL_TIME);
            break;
        default:
            osDelay(LED_INTERVAL_TIME);
            break;
        }
    }

    return NULL;
}

void OnButtonPressed(char *arg)
{
    (void)arg;

    enum LedState_ nextState = LED_SPARK;
    printf("KEY PRESS");
    switch (g_ledState_)
    {
    case LED_ON:
        nextState = LED_OFF;
        break;
    case LED_OFF:
        nextState = LED_ON;
        break;
    case LED_SPARK:
        nextState = LED_OFF;
        break;
    default:
        break;
    }

    g_ledState_ = nextState;
}

void ButtonExample(void)
{
    osThreadAttr_t attr;

    attr.name = "LedTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = LED_TASK_STACK_SIZE;
    attr.priority = LED_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)LedTask, NULL, &attr) == NULL)
    {
        printf("[LedExample] Failed to create LedTask!\n");
    }
}

// SYS_RUN(LedExampleEntry);