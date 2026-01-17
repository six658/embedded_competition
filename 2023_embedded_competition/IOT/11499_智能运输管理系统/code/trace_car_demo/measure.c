#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <memory.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "measure.h"
#include "hi_time.h"

int num=0;
extern car_state;

void MeasureInit(void){
    IoTGpioInit(IOT_IO_NAME_GPIO_11);//左
    IoTGpioInit(IOT_IO_NAME_GPIO_5);//中
    IoTGpioInit(IOT_IO_NAME_GPIO_10);//右

    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_GPIO);

    IoTGpioSetDir(IOT_IO_NAME_GPIO_11, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_10, IOT_GPIO_DIR_IN);
//超声波-------------------------------------------------------------------------------------
    IoTGpioInit(IOT_IO_NAME_GPIO_13);
    IoTGpioInit(IOT_IO_NAME_GPIO_14);
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_14, IOT_GPIO_DIR_IN);

    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_13, IOT_GPIO_DIR_OUT);
//测速---------------------------------------------------------------------------------------
    //A9黄线 GPIO9 A12棕线 GPIO12
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_12, IOT_GPIO_DIR_IN);
}

float GetDistance  (void) {
    static unsigned long start_time = 0, time = 0;
    float distance = 0.0;
    IotGpioValue value = IOT_GPIO_VALUE0;
    unsigned int flag = 0;
    IoTWatchDogDisable();
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_13, IOT_GPIO_VALUE1);
    hi_udelay(20);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_13, IOT_GPIO_VALUE0);
    while (1) {
        IoTGpioGetInputVal(IOT_IO_NAME_GPIO_14, &value);
        if ( value == IOT_GPIO_VALUE1 && flag == 0) {
            start_time = hi_get_us();
            flag = 1;
        }
        if (value == IOT_GPIO_VALUE0 && flag == 1) {
            time = hi_get_us() - start_time;
            start_time = 0;
            break;
        }
    }
    distance = time * 0.034 / 2;
    return distance;
}
int counter(void)
{
    num++;
    return 1;
}
double get_speed(void)
{
    static unsigned long start_time = 0, time = 0;
    IoTWatchDogDisable();
    if(car_state == 1){
    start_time = hi_get_us();
    while(1){
        IoTGpioRegisterIsrFunc(IOT_IO_NAME_GPIO_12, IOT_INT_TYPE_EDGE,
                               IOT_GPIO_EDGE_RISE_LEVEL_HIGH, counter, NULL);
        if(num==10){
            num=0;
            break;
        }
    }   
    time = hi_get_us() - start_time;
    return (((0.5*6.5*3.14)*1000000)/time);
    }else{
        return 0;
    }
}