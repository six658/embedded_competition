#include "iot_gpio.h"
#include "hi_time.h"
#include "bsp_sg90.h"


/*
 * 设置舵机初始化
 */
void set_angle(int SG_GPIO , unsigned int duty)
{
    IoTGpioInit(SG_GPIO);
    IoSetFunc(SG_GPIO , 0);
    unsigned int time = 20000;
    IoTGpioSetDir(SG_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(SG_GPIO, IOT_GPIO_VALUE1);
    hi_udelay(duty);
    IoTGpioSetOutputVal(SG_GPIO, IOT_GPIO_VALUE0);
    hi_udelay(time - duty);
}
/**
 * 设置角度
 */
void set_angle_by_degree(int SG_GPIO , unsigned int degree)
{
    if (degree > 180) degree = 180;
    unsigned int duty = 500 + (degree * 2000) / 180; // 映射：0° -> 500us, 180° -> 2500us

    for (int i = 0; i < 10; i++) {
        set_angle(SG_GPIO , duty);
    }
}

void Door_ON(void)  //90度
{
    set_angle_by_degree(9 , 0);
}

void Door_OFF(void)
{
    set_angle_by_degree(9 , 90);
}

void Window_ON(void)
{
    set_angle_by_degree(10 , 0);
}

void Window_OFF(void)
{
    set_angle_by_degree(10 , 90);
}
