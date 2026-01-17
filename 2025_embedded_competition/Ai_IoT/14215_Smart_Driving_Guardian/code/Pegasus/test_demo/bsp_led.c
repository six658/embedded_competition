#include "iot_gpio.h"
#include "bsp_led.h"
#include "iot_gpio_ex.h"

#define LED         2
#define FAN         8
#define WET         6

void LED_Init(void)
{
    IoTGpioInit(LED);
    IoSetFunc(LED , IOT_IO_FUNC_GPIO_2_GPIO);
    IoTGpioSetDir(LED, IOT_GPIO_DIR_OUT);   //设置为输出
    IoTGpioSetOutputVal(LED, IOT_GPIO_VALUE0);
}

void FAN_Init(void)
{
    IoTGpioInit(FAN);
    IoTGpioSetDir(FAN, IOT_GPIO_DIR_OUT);   //设置为输出
    IoTGpioSetOutputVal(FAN, IOT_GPIO_VALUE1);
}

void WET_Init(void)
{
    IoTGpioInit(WET);
    IoTGpioSetDir(WET, IOT_GPIO_DIR_OUT);   //设置为输出
    IoTGpioSetOutputVal(WET, IOT_GPIO_VALUE0);
}

void LED_ON(void)
{
    IoTGpioSetOutputVal(LED, IOT_GPIO_VALUE1);
}

void LED_OFF(void)
{
    IoTGpioSetOutputVal(LED, IOT_GPIO_VALUE0);
}

void FAN_ON(void)
{
    IoTGpioSetOutputVal(FAN, IOT_GPIO_VALUE0);
}

void FAN_OFF(void)
{
    IoTGpioSetOutputVal(FAN, IOT_GPIO_VALUE1);
}
void WET_ON(void)
{
    IoTGpioSetOutputVal(WET, IOT_GPIO_VALUE1);
}

void WET_OFF(void)
{
    IoTGpioSetOutputVal(WET, IOT_GPIO_VALUE0);
}