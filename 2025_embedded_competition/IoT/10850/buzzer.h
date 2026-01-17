#ifndef __BUZZER_H__
#define __BUZZER_H__

#include <stdint.h>  // 添加这一行，包含标准整数类型定义
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"

// 使用GPIO13作为蜂鸣器控制引脚
#define BUZZER_PIN WIFI_IOT_IO_NAME_GPIO_13
#define BUZZER_FUNC WIFI_IOT_IO_FUNC_GPIO_13_GPIO

void BUZZER_Init(void);
void BUZZER_On(void);
void BUZZER_Off(void);
void BUZZER_Alert(uint8_t times, uint32_t interval);

#endif