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
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_i2c.h"
#include "iot_gpio.h"
#include "iot_errno.h"

#include "oled_ssd1306.h"
#include "uart_ex.h"
#include "hal_iot_gpio_ex.h"
// #include "iot_adc.h"

#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX 0

#include <stdio.h>

static void OledmentTask(const char *arg)
{
    int run_first_loop = 1; // 标志变量，用于控制是否执行第一个循环

    while (1) {
        if (run_first_loop) {
            while (uart_status == 0) {
                printf("\nOled ready....! \n");
                (void)arg;
                OledInit();
                OledFillScreen(0);
                IoTI2cInit(AHT20_I2C_IDX, AHT20_BAUDRATE);
                OledShowString(20, 3, "Hello 3861!", 1); /* 屏幕第20列3行显示1行 */
                osDelay(100);
            }
        }

        while (uart_status) {
            // printf("Oled_tankflag: %d\n", tankflag);
                (void)arg;
                OledInit();
                OledFillScreen(0);
                IoTI2cInit(AHT20_I2C_IDX, AHT20_BAUDRATE);
            if (tankflag == 0) {
                OledShowString(20, 3, "Ivalid apple!", 1); /* 屏幕第20列3行显示1行 */
                x_min = 0;
                y_min = 0;
                x_max = 0;
                y_max = 0;
                osDelay(100);
            }
            if (tankflag == 1) {
                OledShowString(20, 3, "Good apple!", 1); /* 屏幕第20列3行显示1行 */
                osDelay(100);
            }
             if (tankflag == 2) {
                OledShowString(20, 3, "Bad apple!", 1); /* 屏幕第20列3行显示1行 */
                osDelay(100);
            }
            if (tankflag == 3) {
                OledShowString(20, 3, "huangAppleBig!", 1); /* 屏幕第20列3行显示1行 */
                osDelay(100);
            }
              if (tankflag == 4) {
                OledShowString(20, 3, "huangAppleSmall!", 1); /* 屏幕第20列3行显示1行 */
                osDelay(100);
            }
              if (tankflag == 5) {
                OledShowString(20, 3, "hongAppleBig!", 1); /* 屏幕第20列3行显示1行 */
                osDelay(100);
            }
              if (tankflag == 6) {
                OledShowString(20, 3, "hongAppleSmall!", 1); /* 屏幕第20列3行显示1行 */
                osDelay(100);
            }
              if (tankflag == 7) {
                OledShowString(20, 3, "guoAppleBig!", 1); /* 屏幕第20列3行显示1行 */
                osDelay(100);
            }
              if (tankflag == 8) {
                OledShowString(20, 3, "guoAppleSmall!", 1); /* 屏幕第20列3行显示1行 */
                osDelay(100);
            }
        }

        if (uart_status == 0) {
            run_first_loop = 1; // 设置标志变量为1，以便再次执行第一个循环
        }
        else {
            run_first_loop = 0; // 设置标志变量为0，以防止再次执行第一个循环
        }
    }
}

void OledDemo(void)
{
    osThreadAttr_t attr;
    attr.name = "OledmentTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096; /* 任务大小4096 */
    attr.priority = osPriorityNormal;

    if (osThreadNew(OledmentTask, NULL, &attr) == NULL) {
        printf("[OledDemo] Falied to create OledmentTask!\n");
    }
}

SYS_RUN(OledDemo);