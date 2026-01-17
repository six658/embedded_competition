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
#include <hi_time.h>
#include "app_demo_human_sensor.h"
#include "iot_log.h"

// 全局人体传感器数据
static HumanSensorData g_human_sensor_data = {0};

/**
 * 初始化人体红外检测传感器
 */
void human_sensor_init(void)
{
    // 初始化GPIO
    hi_gpio_init();

    // 复用引脚为通用IO
    hi_io_set_func(HUMAN_SENSOR_GPIO, HUMAN_SENSOR_GPIO_FUN);

    // 设置输入模式
    hi_gpio_set_dir(HUMAN_SENSOR_GPIO, HI_GPIO_DIR_IN);

    // 设置输入下拉
    hi_io_set_pull(HUMAN_SENSOR_GPIO, HI_IO_PULL_DOWN);

    // 初始化传感器数据
    reset_human_sensor_data();

    IOT_LOG_INFO("Human sensor initialized on GPIO %d\n", HUMAN_SENSOR_GPIO);
}

/**
 * 检测人体存在
 * @return 1表示检测到人，0表示无人
 */
int human_detect(void)
{
    hi_gpio_value human_detect_val = HI_GPIO_VALUE1;
    hi_gpio_get_input_val(HUMAN_SENSOR_GPIO, &human_detect_val);
    
    if (human_detect_val == HI_GPIO_VALUE1) {
        // 读取到高电平，代表检测到人
        return 1;
    }
    
    return 0; // 返回0表示无人
}

/**
 * 获取人体检测状态
 * @return 人体检测状态
 */
HumanDetectStatus get_human_detect_status(void)
{
    return g_human_sensor_data.status;
}

/**
 * 更新人体传感器数据
 */
void update_human_sensor_data(void)
{
    int detect_result = human_detect();
    unsigned long current_time = hi_get_tick();
    
    if (detect_result) {
        if (g_human_sensor_data.status == HUMAN_NOT_DETECTED) {
            // 状态从无人变为有人
            g_human_sensor_data.status = HUMAN_DETECTED;
            g_human_sensor_data.detect_count++;
            g_human_sensor_data.last_detect_time = current_time;
            IOT_LOG_INFO("Human detected! Count: %d\n", g_human_sensor_data.detect_count);
        }
    } else {
        if (g_human_sensor_data.status == HUMAN_DETECTED) {
            // 状态从有人变为无人
            g_human_sensor_data.status = HUMAN_NOT_DETECTED;
            IOT_LOG_INFO("Human left, detection duration: %lu ms\n", 
                        current_time - g_human_sensor_data.last_detect_time);
        }
    }
}

/**
 * 获取人体传感器数据
 * @return 人体传感器数据指针
 */
HumanSensorData* get_human_sensor_data(void)
{
    return &g_human_sensor_data;
}

/**
 * 重置人体传感器数据
 */
void reset_human_sensor_data(void)
{
    g_human_sensor_data.status = HUMAN_NOT_DETECTED;
    g_human_sensor_data.detect_count = 0;
    g_human_sensor_data.last_detect_time = 0;
    IOT_LOG_INFO("Human sensor data reset\n");
} 