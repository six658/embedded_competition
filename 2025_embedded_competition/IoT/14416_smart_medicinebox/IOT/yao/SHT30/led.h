// led.h
#ifndef LED_H
#define LED_H

#include "gpio.h"  // 包含GPIO相关头文件（根据实际平台调整）

// 声明LED初始化函数
void led_init(void);

// 声明LED打开/关闭函数
void led_on(void);
void led_off(void);

#endif  // LED_H