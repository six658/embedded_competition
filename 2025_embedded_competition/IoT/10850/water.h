/* water.h */
#ifndef __WATER_H__
#define __WATER_H__

#include <stdint.h>
#include "sensor_config.h"

// 定义水位传感器模式
#define MODE 1  // 0=数字模式，1=模拟模式

// 函数声明
void WATER_Init(void);
float WATER_GetHeight(void);

#endif // __WATER_H__