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

#define IOT_PWM_PORT_PWM0   0
#define IOT_PWM_PORT_PWM1   1
#define IOT_PWM_PORT_PWM2   2
#define IOT_PWM_PORT_PWM3   3
#define IOT_FREQ            65535
#define IOT_DUTY            50

int16_t hardware_PWM_duty;
float expect_flow;
extern float weight_g_diff_filtered;
Pid_Typedef flood_Pid_struct;

typedef struct{
    int16_t PWM_duty;
    float flow;
}flow2PWM;
flow2PWM test01[5];

extern flag_Hx711 flag_Hx711_1;
//void flow2PWM_Init();
void flow2PWM_Init()
{
    test01[0].flow=0.44;
    test01[0].PWM_duty = 80;
    test01[1].flow=0.5;
    test01[1].PWM_duty = 90;
    test01[2].flow=0.6;
    test01[2].PWM_duty = 100;
    test01[3].flow=0.3;
    test01[3].PWM_duty = 70;
    test01[4].flow=0.2;
    test01[4].PWM_duty = 60;
}
//int16_t PWM_Duty_Calc(float flow);

int16_t PWM_Duty_PID_Calc(float PID_SetPiont,Pid_Typedef *P,float PID_Actual_Value)
{
    P->SetPoint = PID_SetPiont;
    return LIMIT_MAX_MIN((int16_t)PID_Calc(P,PID_Actual_Value),98,10);
}

void PWM_Duty_PID_Init()
{
    flood_Pid_struct.LastError = 0;
    flood_Pid_struct.P = 300;
    flood_Pid_struct.I = 0;
    flood_Pid_struct.D =300;
    flood_Pid_struct.IMax = 100;
    flood_Pid_struct.OutMax = 98;
}
int16_t PWM_Duty_Calc(float flow)
{
    int16_t PWM_duty_down_limit;
    int16_t PWM_duty_up_limit;
    int8_t i_min = 4;
    int8_t i_max = 2;
    for(int i = 0; i < 5; i++ )
    {
        if(test01[i].flow < flow && test01[i].PWM_duty > PWM_duty_down_limit)
        {
            i_min = i;
            PWM_duty_down_limit = test01[i].PWM_duty;
        }
        if(test01[i].flow > flow && test01[i].PWM_duty < PWM_duty_up_limit)
        {
            i_max = i;
            PWM_duty_up_limit = test01[i].PWM_duty;
        }
    }

    return (int16_t)(flow-test01[i_min].flow)/(test01[i_max].flow-test01[i_min].flow)*(test01[i_max].PWM_duty-test01[i_min].PWM_duty)+test01[i_min].PWM_duty;
}

void PWM1Stop(void)
{
    IoTPwmStop(IOT_PWM_PORT_PWM1);
}

void PWM1_Duty_Set(int16_t duty)
{
    IoTPwmStart(IOT_PWM_PORT_PWM1, duty, IOT_FREQ);
}

void PWM_GPIO_Init(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_10);
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_PWM1_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_10, IOT_GPIO_DIR_OUT);
    IoTPwmInit(IOT_PWM_PORT_PWM1);
    PWM1Stop();
}

void HardWarePWMTask(void)
{
    PWM_GPIO_Init();
    flow2PWM_Init();
    static int16_t i = 0 , j = 1;
    PWM_Duty_PID_Init();
    while(1)
    {
        if(flag_Hx711_1.stop_water_flag == 1)
        {
            hardware_PWM_duty = 10;
            //PWM1_Duty_Set(0);
        }
        else if(flag_Hx711_1.flag_water_flowing == 1)
        {
            hardware_PWM_duty = PWM_Duty_Calc(0.34);
            hardware_PWM_duty = 99;
            //hardware_PWM_duty = PWM_Duty_PID_Calc(0.7,&flood_Pid_struct,weight_g_diff_filtered);
            //PWM1_Duty_Set(hardware_PWM_duty);
        }
        else
        {
            hardware_PWM_duty = 10;
            //PWM1_Duty_Set(0);
        }

        PWM1_Duty_Set(hardware_PWM_duty);
        // PWM1_Duty_Set(i);
        // hardware_PWM_duty = PWM_Duty_Calc(0.34);
        i+=j;
        if(i>95)
            j = -1;
        if(i<94)
            j = 1;
        TaskMsleep(200);
    }
}

void HardWarePWMSampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "HardWarePWMTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 5; // ��ջ��СΪ1024*5,stack size 1024*5
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)HardWarePWMTask, NULL, &attr) == NULL) {
        printf("[GA12N205Task] Failed to create Hcsr04SampleTask!\n");
    }
}

APP_FEATURE_INIT(HardWarePWMSampleEntry);