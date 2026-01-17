#include <stdio.h>
#include <unistd.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_pwm.h"
#include "iot_gpio.h"
#include "BEEP.h"

#define IOT_PWM_PORT_PWM4   4 
#define IOT_PWM_PORT_PWM5   5 //左退

#define IOT_FREQ            35000
#define IOT_DUTY1            98
#define IOT_DUTY2            90
#define IOT_Right            98
#define IOT_Left             95  

void BEEPInit(void)//13-PWM4,14-PWM5
{
    // 左电机GPIO5,GPIO6初始化
    //IoTGpioInit(IOT_IO_NAME_GPIO_5); //PWM2
    //IoTGpioInit(IOT_IO_NAME_GPIO_6); //PWM3
    IoTGpioInit(IOT_IO_NAME_GPIO_13); //PWM2
    IoTGpioInit(IOT_IO_NAME_GPIO_14); //PWM3
    // 设置GPIO5的管脚复用关系为PWM2输出
    //IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_PWM2_OUT);
    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_PWM4_OUT);
    // 设置GPIO6的管脚复用关系为PWM3输出
    //IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_PWM3_OUT);
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_PWM5_OUT);

    // GPIO5方向设置为输出
    //IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_13, IOT_GPIO_DIR_OUT);
    // GPIO6方向设置为输出
    //IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_14, IOT_GPIO_DIR_OUT);

    // 初始化PWM2
    //IoTPwmInit(IOT_PWM_PORT_PWM4);
    // 初始化PWM3
    IoTPwmInit(IOT_PWM_PORT_PWM5);
}

void BEEP_1(void)
{
    printf("BEEP!!!\n");
    //IoTPwmStart(IOT_PWM_PORT_PWM4, IOT_Right, IOT_FREQ);
    //IoTPwmStart(IOT_PWM_PORT_PWM5, IOT_Left, IOT_FREQ);
    //TaskMsleep(100);
    printf("频率\n");
    /*for(int i = 2000; i <=20000; i=i+1000){
        //IoTPwmStop(IOT_PWM_PORT_PWM5);
        printf("now f:%d\n",i);
        IoTPwmStart(IOT_PWM_PORT_PWM5, 98, i);
        TaskMsleep(500);
    }*/
   IoTPwmStart(IOT_PWM_PORT_PWM5, 98, 2000);
   IoTPwmStart(IOT_PWM_PORT_PWM5, 98, 4000);
   printf("BEEP1\t");
   TaskMsleep(500);
   IoTPwmStart(IOT_PWM_PORT_PWM5, 98, 6000);
   TaskMsleep(500);
   IoTPwmStart(IOT_PWM_PORT_PWM5, 98, 3000);
   printf("BEEP2\n");
   TaskMsleep(500);
    //IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY1, IOT_FREQ);
}

void BEEP_0(void)
{
    //IoTPwmStop(IOT_PWM_PORT_PWM4);
    IoTPwmStop(IOT_PWM_PORT_PWM5);
    //IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY1, IOT_FREQ);
}