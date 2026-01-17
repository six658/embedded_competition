#ifndef SENSOR_COLLECT_H
#define SENSOR_COLLECT_H
#include <stdint.h>
#include "soc_osal.h"
typedef struct {
    float CO2; // 温度
    float light;    // 湿度
    char beep[6];
    char LED[6];
    char SW1[6];
    char SW2[6];
    char fan[6];
}adc_msg;
void LED_task(char *led);
void FAN_task(char *FAN);
uint32_t adc_task(adc_msg *msg);

#endif
