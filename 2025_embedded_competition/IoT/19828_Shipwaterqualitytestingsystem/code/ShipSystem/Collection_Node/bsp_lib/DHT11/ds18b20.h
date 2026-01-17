#ifndef __DS18B20_H__
#define __DS18B20_H__
#include "pinctrl.h"
#include "soc_osal.h"
#include "gpio.h"
uint8_t DS18B20_Init(void);
short DS18B20_Get_Temp(void);
#endif