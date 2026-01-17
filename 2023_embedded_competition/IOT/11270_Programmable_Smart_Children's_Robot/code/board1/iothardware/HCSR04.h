#ifndef __HCSR04_H__
#define __HCSR04_H__

#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include <sys/time.h>

/**********************超声波引脚定义****************/

#define HCS_TRIG_GPIO 13
#define HCS_ECHO_GPIO 14

#define Trig_H IoTGpioSetOutputVal(HCS_TRIG_GPIO, IOT_GPIO_VALUE1)
#define Trig_L IoTGpioSetOutputVal(HCS_TRIG_GPIO, IOT_GPIO_VALUE0)

void HCSR04_Gpio_Init();
float Get_HCS_Distance();
float KalmanFilter_for_hcs(const double ResrcData, double ProcessNiose_Q, double MeasureNoise_R);

#endif