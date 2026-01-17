#include <stdio.h>
#include <stdlib.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_gpio_ex.h"
#include "iot_watchdog.h"
#include "hi_time.h"

#define  COUNT   10
#define  FREQ_TIME    20000
#define SOFT_PWM_GPIO IOT_IO_NAME_GPIO_9
#define DIR_GPIO IOT_IO_NAME_GPIO_8

void OnePulse(unsigned int T_us)
{
    IoTGpioSetOutputVal(SOFT_PWM_GPIO, IOT_GPIO_VALUE1);
    //TaskMsleep(10);
    hi_udelay(T_us/2);  //���������̲����޷������
    //usleep(T_us/2);
    //for(int i=0;i<T_us*500;i++); //���������̲����޷������
    
    IoTGpioSetOutputVal(SOFT_PWM_GPIO, IOT_GPIO_VALUE0);
    //TaskMsleep(10);
    hi_udelay(T_us/2);
    //usleep(T_us/2);
    //for(int i=0;i<T_us*500;i++);
}

void SoftPWM_GPIO_Init(void)
{
    IoTGpioInit(SOFT_PWM_GPIO);
    IoTGpioInit(DIR_GPIO);
    IoSetFunc(SOFT_PWM_GPIO, IOT_IO_FUNC_GPIO_9_GPIO);
    IoSetFunc(DIR_GPIO, IOT_IO_FUNC_GPIO_8_GPIO);
    IoTGpioSetDir(SOFT_PWM_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(DIR_GPIO, IOT_GPIO_DIR_OUT);
}

void SoftPWM(unsigned int times, unsigned int T_us)
{
    static i = 0;
    for(i=0;i<times;i++)
    {
        OnePulse(T_us);
    }
}

void SoftGPIOPWMTask(void)
{
    SoftPWM_GPIO_Init();
    Uart1GpioInit();
    Uart1Config();
    IoTGpioSetOutputVal(DIR_GPIO, IOT_GPIO_VALUE0);
    TaskMsleep(100);
    SoftPWM(200,2000);
    while (1) {
        //IoTGpioSetOutputVal(SOFT_PWM_GPIO, IOT_GPIO_VALUE1);
        //TaskMsleep(2);
        //IoTGpioSetOutputVal(SOFT_PWM_GPIO, IOT_GPIO_VALUE0);
        TaskMsleep(100);
        
    }
}

void SoftGPIOPWMSampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "SoftGPIOPWMTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // 堆栈大小�?1024*5 stack size 5*1024
    attr.priority = osPriorityLow;

    if (osThreadNew((osThreadFunc_t)SoftGPIOPWMTask, NULL, &attr) == NULL) {
        printf("[SoftGPIOPWMTask] Failed to create SoftGPIOPWMSampleTask!\n");
    }
}

APP_FEATURE_INIT(SoftGPIOPWMTask);
