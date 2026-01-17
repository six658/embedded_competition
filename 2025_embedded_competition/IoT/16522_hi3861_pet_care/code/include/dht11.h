#ifndef _DHT11_H__
#define _DHT11_H__
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#define u8 unsigned char
#define u16 unsigned short
#define u32 unsigned int
//IO方向设置
#define DHT11_GPIO WIFI_IOT_IO_NAME_GPIO_9
////IO操作函数                                             
#define DHT11_DQ_OUT_High GpioSetOutputVal(DHT11_GPIO, 1); //设置GPIO输出高电平
#define DHT11_DQ_OUT_Low GpioSetOutputVal(DHT11_GPIO, 0); //设置GPIO输出低电平   

u8 DHT11_Read_Byte(void);//读出一个字节
u8 DHT11_Read_Bit(void);//读出一个位
u8 DHT11_Check(void);//检测是否存在DHT11
void DHT11_Rst(void);//复位DHT11 

extern u8 DHT11_Init(void);//初始化DHT11
extern u8 DHT11_Read_Data(u8 *temp,u8 *humi);//读取温湿度

// 风扇控制GPIO
#define FAN_GPIO_INA    WIFI_IOT_IO_NAME_GPIO_0
#define FAN_GPIO_INB    WIFI_IOT_IO_NAME_GPIO_1

// 风扇控制宏
#define FAN_ON() do { \
    GpioSetOutputVal(FAN_GPIO_INA, 1); \
    GpioSetOutputVal(FAN_GPIO_INB, 0); \
} while(0)

#define FAN_OFF() do { \
    GpioSetOutputVal(FAN_GPIO_INA, 0); \
    GpioSetOutputVal(FAN_GPIO_INB, 0); \
} while(0)

// 添加风扇初始化函数
void Fan_Init(void);
#endif