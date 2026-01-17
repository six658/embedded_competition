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

#ifndef APP_DEMO_HUMAN_SENSOR_H
#define APP_DEMO_HUMAN_SENSOR_H

#include <stdio.h>
#include "hi_io.h"
#include "hi_gpio.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"

// 人体传感器GPIO定义
#define HUMAN_SENSOR_GPIO 2
#define HUMAN_SENSOR_GPIO_FUN HI_IO_FUNC_GPIO_2_GPIO

// 人体检测状态
typedef enum {
    HUMAN_NOT_DETECTED = 0,
    HUMAN_DETECTED = 1
} HumanDetectStatus;

// 人体传感器数据结构
typedef struct {
    HumanDetectStatus status;
    unsigned int detect_count;
    unsigned long last_detect_time;
} HumanSensorData;

// 函数声明
void human_sensor_init(void);
int human_detect(void);
HumanDetectStatus get_human_detect_status(void);
void update_human_sensor_data(void);
HumanSensorData* get_human_sensor_data(void);
void reset_human_sensor_data(void);

#endif // APP_DEMO_HUMAN_SENSOR_H 