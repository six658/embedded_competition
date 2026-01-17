#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include "wifiiot_gpio.h"
#include "ohos_init.h"
#include "wifiiot_gpio_ex.h"



//水泵1开启
void start1(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0,WIFI_IOT_IO_FUNC_GPIO_0_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_0,WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_0, 1);
}
//水泵1关闭
void stop1(void)
{
   GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0,WIFI_IOT_IO_FUNC_GPIO_0_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_0,WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_0, 0);
}
//水泵2开启
void start2(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_1,WIFI_IOT_IO_FUNC_GPIO_1_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_1,WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_1, 1);
}
//水泵2关闭
void stop2(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_1,WIFI_IOT_IO_FUNC_GPIO_1_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_1,WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_1, 0);
}