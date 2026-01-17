#ifndef BH1750_H
#define BH1750_H

//寄存器宏定义  
#define BH1750_ADDR 0x23                      // BH1750 设备地址
#define BH1750_SEND_DATA_LEN 2                // 发送数据长度
#define BH1750_RECV_DATA_LEN 2                // 接收数据长度
#define BH1750_READ_DELAY_US 180              // 读取延迟时间 (微秒)
#define BH1750_COEFFICIENT_LUX 1.2            // 光照强度系数

#define FUNC_GPIO_15_I2C1_SDA 2
#define FUNC_GPIO_16_I2C1_SCL 2

#define I2C1_SDA_GPIO 15
#define I2C1_SCL_GPIO 16

#define WIFI_IOT_I2C_IDX_1 1
#define WIFI_IOT_I2C_BAUDRATE 400000


#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "i2c.h"
#include "osal_debug.h"
#include "gpio.h"
#include "pinctrl.h"
#include "app_init.h"

//E53_IA1传感器数据类型定义
typedef struct {
    float Lux; // 光照强度
} E53IA1Data;

int E53IA1Init(void);
int BH1750ReadData(E53IA1Data *ReadData);

#endif 