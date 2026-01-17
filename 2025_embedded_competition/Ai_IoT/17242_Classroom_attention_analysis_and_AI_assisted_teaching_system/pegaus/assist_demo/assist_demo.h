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

#ifndef ASSIST_DEMO_H
#define ASSIST_DEMO_H

#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <hi_time.h>
#include <hi_watchdog.h>
#include <hi_io.h>
#include "ssd1306_oled.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_errno.h"
#include "iot_config.h"

// LED GPIO 定义
#define IOT_GPIO_INDEX_10 10  // 红灯
#define IOT_GPIO_INDEX_11 11  // 绿灯  
#define IOT_GPIO_INDEX_12 12  // 黄灯
#define IOT_GPIO_INDEX_9  9   // 蜂鸣器

// PWM 定义
#define IO_FUNC_GPIO_OUT 0
#define IO_FUNC_GPIO_9_PWM0_OUT 5
#define PWM_CLK_160M 160000000
#define HI_FRQ_31   (31)

// GPIO和PWM常量定义
typedef enum {
    HI_GPIO_13 = 13,
    HI_GPIO_14 = 14
} HiGpioPin;

typedef enum {
    HI_PWM0 = 0,
    HI_PWM1 = 1,
    HI_PWM2 = 2,
    HI_PWM3 = 3
} HiPwmPort;

typedef enum {
    HI_I2C_SDA_SCL = 6
} HiI2cFunc;

// PWM 参数定义
#define PWM_FULL_DUTY     40000
#define PWM_LOW_DUTY      1
#define PWM_DUTY          99

// I2C 参数定义
#define HI_I2C_IDX_BAUDRATE     400000

// 分数等级枚举
typedef enum {
    SCORE_LEVEL_EXCELLENT = 0,  // 优秀：绿灯
    SCORE_LEVEL_GOOD,           // 良好：黄灯
    SCORE_LEVEL_POOR,           // 及格：红灯
    SCORE_LEVEL_FAIL            // 不及格：红灯+蜂鸣器
} ScoreLevel;

// 蜂鸣器状态
typedef enum {
    BEEP_OFF = 0,
    BEEP_ON,
    BEEP_INTERMITTENT  // 新增：间歇性工作模式
} BeepStatus;

// 蜂鸣器间歇参数定义
#define BEEP_CYCLE_TIME_MS    1000   // 周期时间：1秒
#define BEEP_ON_TIME_MS       500    // 每次响的时间：0.5秒
#define BEEP_OFF_TIME_MS      (BEEP_CYCLE_TIME_MS - BEEP_ON_TIME_MS)  // 每次停的时间：0.5秒

// 按键控制相关定义
#define KEY_INTERRUPT_PROTECT_TIME  40    // 按键防抖时间（毫秒）
#define BUTTON_GPIO              8        // 按键GPIO引脚（使用GPIO8）
#define TICK_COUNT_MAX           100      // 避免计数器溢出的最大值

// LED颜色
typedef enum {
    LED_RED = 0,
    LED_YELLOW,
    LED_GREEN,
    LED_OFF
} LedColor;

// 临时静音状态
typedef enum {
    TEMP_MUTE_OFF = 0,    // 不静音
    TEMP_MUTE_ON          // 临时静音
} TempMuteStatus;

// 函数声明
void AssistDemoInit(void);
void GpioControl(unsigned int gpio, unsigned int id, IotGpioDir dir, IotGpioValue gpioVal, unsigned char val);
void SetLedColor(LedColor color);
void SetBeepStatus(BeepStatus status);
// BeepControlTask现在是内部静态函数，无需在头文件中声明
void ButtonInit(void);  // 按键初始化
void ButtonInterrupt(const char *param);  // 按键中断处理函数
ScoreLevel GetScoreLevel(int score);
void ProcessScoreData(int score);
// 删除数据上报函数声明 - 根据用户要求只接收云平台下发的分数，不上报数据
// void ReportAssistStatus(int score, ScoreLevel level, BeepStatus beepStatus);
void AssistDemoTask(void);

#endif /* ASSIST_DEMO_H */ 