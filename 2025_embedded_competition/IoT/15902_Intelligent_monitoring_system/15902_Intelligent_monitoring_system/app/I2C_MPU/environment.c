/*
 * Copyright (C) 2021 HiHope Open Source Organization .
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
#include "iot_pwm.h"
#include "iot_errno.h"
#include "hi_io.h"
#include "aht20.h"

#define MS_PER_S 1000

#define BEEP_PWM_DUTY 50
#define BEEP_PWM_FREQ 4000
#define BEEP_PIN_NAME 9
#define BEEP_PIN_FUNCTION 5
#define WIFI_IOT_PWM_PORT_PWM0 0

#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX  0

#define STACK_SIZE     4096
#define DELAY_500MS    500000
#define IDX_0          0
#define EPS            (1e-7)

unsigned int g_sensorStatus = 0;
float range_20 = 20.0f;
float range_35 = 35.0f;
float range_50 = 50.0f;

static void EnvironmentTask(void)
{
    int ret = 0;
    uint32_t retval = 0;
    float humidity = 0.0f;
    float temperature = 0.0f;

    // 初始化AHT20传感器
    IoTI2cInit(AHT20_I2C_IDX, AHT20_BAUDRATE);

    // 初始化蜂鸣器
    IoTGpioInit(BEEP_PIN_NAME);
    retval = hi_io_set_func(BEEP_PIN_NAME, BEEP_PIN_FUNCTION);
    if (retval != IOT_SUCCESS) {
        printf("IoTGpioInit(9) failed, %0X!\n", retval);
    }
    IoTGpioSetDir(BEEP_PIN_NAME, IOT_GPIO_DIR_OUT);
    IoTPwmInit(WIFI_IOT_PWM_PORT_PWM0);

    // 等待AHT20校准完成
    while (IOT_SUCCESS != AHT20_Calibrate()) {
        printf("AHT20 sensor init failed!\r\n");
        usleep(MS_PER_S);
    }
    printf("AHT20 sensor initialized successfully!\r\n");

    int measureCnt = 1000;
    while (measureCnt--) {
        // 读取温湿度数据
        retval = AHT20_StartMeasure();
        if (retval != IOT_SUCCESS) {
            printf("trigger measure failed!\r\n");
            usleep(DELAY_500MS);
            continue;
        }

        retval = AHT20_GetMeasureResult(&temperature, &humidity);
        if (retval != IOT_SUCCESS) {
            printf("get humidity data failed!\r\n");
            usleep(DELAY_500MS);
            continue;
        }

        // 打印温湿度数据到串口
        printf("Temperature: %.2f °C, Humidity: %.2f %%\r\n", temperature, humidity);

        // 检查温湿度是否超出正常范围
        g_sensorStatus = 0;
        if (temperature > range_35 || temperature < 0) {
            g_sensorStatus++;
            printf("Temperature abnormal: %.2f °C!\r\n", temperature);
        }

        if (humidity < range_20 || humidity > range_50) {
            g_sensorStatus++;
            printf("Humidity abnormal: %.2f %%\r\n", humidity);
        }

        // 如果有异常，触发蜂鸣器报警
        if (g_sensorStatus > 0) {
            IoTPwmStart(WIFI_IOT_PWM_PORT_PWM0, BEEP_PWM_DUTY, BEEP_PWM_FREQ);
            usleep(DELAY_500MS);
            IoTPwmStop(WIFI_IOT_PWM_PORT_PWM0);
        }

        usleep(DELAY_500MS);
    }
}

static void EnvironmentDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "EnvironmentTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = STACK_SIZE;
    attr.priority = osPriorityNormal;

    if (osThreadNew(EnvironmentTask, NULL, &attr) == NULL) {
        printf("[EnvironmentDemo] Failed to create EnvironmentTask!\n");
    }
}

APP_FEATURE_INIT(EnvironmentDemo);