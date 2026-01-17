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

#ifndef APP_DEMO_ENVIRONMENT_H
#define APP_DEMO_ENVIRONMENT_H

#include <stdio.h>
#include <stdlib.h>
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_i2c.h"

/* 简化的环境监测系统函数声明 */

/**
 * @brief 环境监测主函数
 * 初始化硬件并启动环境监测
 */
void EnvironmentFunc(void);

/**
 * @brief 环境数据显示函数
 * 持续显示温湿度和可燃气体数据
 */
void ShowEnvironmentData(void);

/**
 * @brief 环境监测显示初始化
 * 初始化OLED显示并设置界面布局
 */
void EnvironmentDisplay(void);

/**
 * @brief 毫秒级延时函数
 * @param ms 延时时间(毫秒)
 * @return 执行结果
 */
unsigned int TaskMsleep(unsigned int ms);

#endif /* APP_DEMO_ENVIRONMENT_H */