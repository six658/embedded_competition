#ifndef __DS18B20_H
#define __DS18B20_H 
#include "stdint.h"
#include "wifiiot_gpio.h"


#define dq_pin           WIFI_IOT_GPIO_IDX_10
#define dq_out()         GpioSetDir(dq_pin, WIFI_IOT_GPIO_DIR_OUT)
#define dq_out_1()       GpioSetOutputVal(dq_pin, 1)
#define dq_out_0()       GpioSetOutputVal(dq_pin, 0)

#define dq_in()          GpioSetDir(dq_pin, WIFI_IOT_GPIO_DIR_IN)

void delay_us(uint32_t us);
uint8_t read_dq(WifiIotGpioIdx id,WifiIotGpioValue *val);
void wd_init(void);
uint8_t wd_read_bit(void);
uint8_t wd_read_byte(void);
void wd_write_byte(uint8_t dat);
float wd_get(void);

#endif

