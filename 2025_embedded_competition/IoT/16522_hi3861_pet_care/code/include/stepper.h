#ifndef _STEPPER_H__
#define _STEPPER_H__

#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include <stdlib.h>  // 添加abs()函数需要的头文件
#include <stdint.h>  // 添加标准整数类型定义

// 步进电机引脚定义
#define STEPPER_IN1_PIN WIFI_IOT_IO_NAME_GPIO_2  // IN1
#define STEPPER_IN2_PIN WIFI_IOT_IO_NAME_GPIO_8  // IN2
#define STEPPER_IN3_PIN WIFI_IOT_IO_NAME_GPIO_7  // IN3
#define STEPPER_IN4_PIN WIFI_IOT_IO_NAME_GPIO_10  // IN4

// 步进电机步进模式 (8步/周期)
#define STEPS_PER_REVOLUTION 4096  // 28BYJ-48步进电机(减速比为64:1)每转步数

void Stepper_Init(void);
void Stepper_Rotate(int degrees);
void Stepper_Step(int steps, int direction);
void Stepper_Stop(void);

#endif
