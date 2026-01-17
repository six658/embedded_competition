#include <stdio.h>
#include <unistd.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "iot_pwm.h"
#include "spi_HX711.h"
#include "pid.h"
#include "spi_HX711.h"

#define IOT_PWM_PORT_PWM0   0
#define IOT_PWM_PORT_PWM1   1
#define IOT_PWM_PORT_PWM2   2
#define IOT_PWM_PORT_PWM3   3
#define IOT_FREQ            6000
#define IOT_DUTY            50

uint8_t Bujin_Enable = 0;
extern flag_Hx711 flag_Hx711_1;

void PWM3Stop(void)
{
    IoTPwmStop(IOT_PWM_PORT_PWM3);
}

void PWM3_Duty_Set(int16_t duty)
{
    IoTPwmStart(IOT_PWM_PORT_PWM3, duty, IOT_FREQ);
}

void Bujin_PWM_GPIO_Init(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_PWM3_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM3);
    PWM3Stop();
}

void BujinPWMTask(void)
{
    Bujin_PWM_GPIO_Init();
    while(1)
    {
        if(Bujin_Enable == 1 && flag_Hx711_1.stop_water_flag!=1)
            PWM3_Duty_Set(50);
        else 
            PWM3Stop();
        // PWM1_Duty_Set(i);
        // hardware_PWM_duty = PWM_Duty_Calc(0.34);
        TaskMsleep(200);
    }
}

void BujinPWMSampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "BujinPWMTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // ��ջ��СΪ1024*5,stack size 1024*5
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)BujinPWMTask, NULL, &attr) == NULL) {
        printf("[GA12N205Task] Failed to create BujinPWMTask!\n");
    }
}

APP_FEATURE_INIT(BujinPWMSampleEntry);