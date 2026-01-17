#ifndef _WATER_H__
#define _WATER_H__

#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"

#define u8 unsigned char
#define u16 unsigned short
#define u32 unsigned int

// 水位传感器配置
#define WATER_ADC_CHANNEL WIFI_IOT_ADC_CHANNEL_5  // ADC5通道
#define WATER_GPIO WIFI_IOT_IO_NAME_GPIO_11       // IO11引脚

// 校准参数
#define CALIB_WATER_EMPTY 800.0       // 空水位时的ADC值
#define CALIB_WATER_FULL 4096.0        // 满水位时的ADC值
#define WATER_LEVEL_MIN 0.0         // 最小水位(cm)
#define WATER_LEVEL_MAX 100.0       // 最大水位(cm)

// 水位阈值定义
#define WATER_LOW_THRESHOLD 1.0    // 低水位阈值(cm)
#define WATER_HIGH_THRESHOLD 3.0   // 高水位阈值(cm)

// 水泵控制配置
#define PUMP_GPIO WIFI_IOT_IO_NAME_GPIO_14         // 水泵控制引脚
#define PUMP_ON_LEVEL WIFI_IOT_GPIO_VALUE1        // 水泵开启电平
#define PUMP_OFF_LEVEL WIFI_IOT_GPIO_VALUE0       // 水泵关闭电平

// 函数声明
u8 WaterSensor_Init(void);
float WaterSensor_GetLevel(void);  // 获取水位高度(cm)
u8 Water_Status(void);             // 获取水位状态
void Pump_Init(void);              // 初始化水泵
void Pump_Control(u8 state);       // 控制水泵开关

#endif
    