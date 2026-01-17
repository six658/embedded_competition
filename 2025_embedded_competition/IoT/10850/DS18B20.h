// DS18B20.h
#ifndef DS18B20_H
#define DS18B20_H

#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include <stdint.h>

#define DS18B20_GPIO WIFI_IOT_IO_NAME_GPIO_11  

void DS18B20_Init(void);
float DS18B20_GetTemp(void);

#endif
