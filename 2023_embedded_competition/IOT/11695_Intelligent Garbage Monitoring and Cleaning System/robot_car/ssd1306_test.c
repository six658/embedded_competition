/*
 * Copyright (C) 2022 HiHope Open Source Organization .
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
 *
 * limitations under the License.
 */

#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "oled_ssd1306.h"
#include "iot_i2c.h"
#include "iot_watchdog.h"
#include "robot_control.h"
#include "iot_errno.h"
#include "robot_hcsr04.h"

#define OLED_I2C_BAUDRATE (400*1000)
#define GPIO13 13
#define GPIO14 14
#define FUNC_SDA 6
#define FUNC_SCL 6
#define I2C0 0
#define STACKSIZE 10240
#define PRIORITY 25

#define IDX_0 0
#define IDX_1 1
#define IDX_2 2
#define IDX_3 3
#define IDX_4 4
#define IDX_5 5
#define IDX_6 6
#define IDX_7 7

float depth = 0.0f;

void Ssd1306TestTask(void* arg)
{
    (void) arg;
    hi_io_set_func(GPIO13, FUNC_SDA);
    hi_io_set_func(GPIO14, FUNC_SCL);
    IoTI2cInit(I2C0, OLED_I2C_BAUDRATE);

    IoTWatchDogDisable();

    unsigned int time1 = 20000;
    unsigned int time2 = 100;
    unsigned int time3 = 10;
    unsigned int x1 = 0;
    unsigned int y1 = 0;
    unsigned int x2 = 10;
    unsigned int y2 = 10;
    usleep(time1);
    OledInit();
    OledFillScreen(0);
    OledShowString(0, IDX_1, "Hello Harmony!", 1);

    //uint32_t start = HAL_GetTick();
    //uint32_t end = HAL_GetTick();
    //printf("ssd1306_UpdateScreen time cost: %ud ms.\r\n", end - start);
    osDelay(time2);
    OledFillScreen(0);

    while (1) {
        int ret = 0;
        static char line[32] = {0};
        depth = GetDistance();
        if (depth > 99.99){
            depth = 99.99;
        }
        ret = snprintf_s(line, sizeof(line), sizeof(line) - 1, "dep(cm): %05.2f", depth);
        if (ret < 0)
        {
            continue;
        }
        OledShowString(0, IDX_3, line, 1);
        unsigned char status = GetCarStatus();
        if (status == CAR_OBSTACLE_AVOIDANCE_STATUS) {
            OledShowString(0, IDX_2, "__ultrasonic__", 1);
        } else if (status == CAR_STOP_STATUS) {
            OledShowString(0, IDX_2, "Robot_Car_Stop", 1);
        } else if (status == CAR_TRACE_STATUS) {
            OledShowString(0, IDX_2, "____trace_____", 1);
        }
        osDelay(time3);
    }
}

void Ssd1306TestDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "Ssd1306Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = STACKSIZE;
    attr.priority = PRIORITY;

    if (osThreadNew(Ssd1306TestTask, NULL, &attr) == NULL) {
        printf("[Ssd1306TestDemo] Falied to create Ssd1306TestTask!\n");
    }
}
APP_FEATURE_INIT(Ssd1306TestDemo);
