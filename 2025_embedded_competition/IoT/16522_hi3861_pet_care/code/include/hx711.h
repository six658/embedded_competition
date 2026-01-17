#ifndef _HX711_H__
#define _HX711_H__
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"

#define u8 unsigned char
#define u16 unsigned short
#define u32 unsigned int

// HX711 GPIO定义
#define HX711_DOUT_PIN  WIFI_IOT_IO_NAME_GPIO_12  // 数据引脚
#define HX711_SCK_PIN   WIFI_IOT_IO_NAME_GPIO_13  // 时钟引脚

// 增益选择 (128/64/32)
#define HX711_GAIN_128_CHANNEL_A 1
#define HX711_GAIN_64_CHANNEL_A  3
#define HX711_GAIN_32_CHANNEL_B  2

// 校准参数 - 根据实际称重传感器调整
extern float hx711_offset;    // 零点偏移值
extern float hx711_scale;     // 转换比例因子

void HX711_Init(void);                // 初始化HX711
u32 HX711_Read(void);                 // 读取原始数据
u32 HX711_Read_Average(u8 times);     // 读取平均数据
float HX711_Get_Weight(u8 times);     // 获取重量(克)
void HX711_Tare(u8 times);            // 去皮重
void HX711_SetScale(float scale);     // 设置比例因子
void HX711_SetOffset(u32 offset);     // 设置偏移值

#endif