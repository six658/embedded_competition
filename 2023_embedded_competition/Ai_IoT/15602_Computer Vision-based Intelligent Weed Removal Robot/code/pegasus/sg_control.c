#include <stdio.h>
#include <stdlib.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_gpio_ex.h"
#include "iot_watchdog.h"
#include "hi_time.h"
#include "sg_exculate.h"

#define  COUNT   20
#define  FREQ_TIME    20000//微秒
int im=0;
int location0,location1,location2,location3;

static  IotGpioValue val=IOT_GPIO_VALUE0;

void SetAngle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    if(im==0)
        {
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE1);
            hi_udelay(duty);
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
            hi_udelay(time - duty);
        }
        else if(im==1)
        {
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE1);
            hi_udelay(duty);
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE0);
            hi_udelay(time - duty);
        }
        else if(im==2)
        {
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE1);
            hi_udelay(duty);
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
            hi_udelay(time - duty);
        }
        else if(im==3)
        {
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE1);
            hi_udelay(duty);
            IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_10, IOT_GPIO_VALUE0);
            hi_udelay(time - duty);
        }
}

/* The steering gear is centered
 * 1、依据角度与脉冲的关系，设置高电平时间为1500微秒
 * 2、不断地发送信号，控制舵机居中
*/
void RegressMiddle(void)
{
    unsigned int angle = 1500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

/* Turn 90 degrees to the right of the steering gear
 * 1、依据角度与脉冲的关系，设置高电平时间为500微秒
 * 2、不断地发送信号，控制舵机向右旋转90度  
*/
/*  Steering gear turn right */
void EngineTurnRight(void)
{
    unsigned int angle = 500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

/* Turn 90 degrees to the left of the steering gear
 * 1、依据角度与脉冲的关系，设置高电平时间为2500微秒
 * 2、不断地发送信号，控制舵机向左旋转90度
*/
/* Steering gear turn left */
void EngineTurnLeft(void)
{
    unsigned int angle = 2500;
    for (int i = 0; i < COUNT; i++) {
        SetAngle(angle);
    }
}

void S92RInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_10);//初始化 
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_GPIO);//配置复用功能 
    IoTGpioSetDir(IOT_IO_NAME_GPIO_10, IOT_GPIO_DIR_OUT);//指定管脚方向 in or out

    IoTGpioInit(IOT_IO_NAME_GPIO_6);//初始化指定的IO
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_GPIO);//配置指定IO的复用功能,id:指定的IO号,val:配置的复用功能
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);//设置指定IO的管脚方向

    IoTGpioInit(IOT_IO_NAME_GPIO_7);//初始化 
    IoSetFunc(IOT_IO_NAME_GPIO_7, IOT_IO_FUNC_GPIO_7_GPIO);//配置复用功能 
    IoTGpioSetDir(IOT_IO_NAME_GPIO_7, IOT_GPIO_DIR_OUT);//指定管脚方向 in or out

    IoTGpioInit(IOT_IO_NAME_GPIO_9);//初始化指定的IO
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_GPIO);//配置指定IO的复用功能,id:指定的IO号,val:配置的复用功能
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);//设置指定IO的管脚方向

    IoTGpioInit(IOT_IO_NAME_GPIO_2);//初始化指定的IO
    IoSetFunc(IOT_IO_NAME_GPIO_2, IOT_IO_FUNC_GPIO_2_GPIO);//配置指定IO的复用功能,id:指定的IO号,val:配置的复用功能
    IoTGpioSetDir(IOT_IO_NAME_GPIO_2, IOT_GPIO_DIR_IN);//设置指定IO的管脚方向
}


void Sg92RTask(void)
{
    unsigned int time = 1000;
    int n=0,m=0;
    unsigned int signal;
    S92RInit();
    while(1)
    {
        RECEIVE(&signal);
        switch(signal)
        {
        case 0:
                im=0;
                angle2(location0,im);
                break;
        case 1:
                im=1;
                angle2(location1,im);
                break;
        case 2:
                im=2;
                angle2(location2,im);
                break;
        case 3:
                im=3;
                angle2(location3,im);
                break;
        default :break;
        }
    }

   
}

void Sg92rSampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "Sg92RTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // 堆栈大小为1024*5 stack size 5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)Sg92RTask, NULL, &attr) == NULL) {
        printf("[GA12N205Task] Failed to create Hcsr04SampleTask!\n");
    }
}

APP_FEATURE_INIT(Sg92rSampleEntry);