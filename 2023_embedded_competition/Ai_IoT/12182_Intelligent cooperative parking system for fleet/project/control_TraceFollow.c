#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "iot_watchdog.h"
#include "robot_control.h"
#include "iot_errno.h"
#include "hi_pwm.h"
#include "hi_timer.h"
#include "iot_pwm.h"

#define GPIO0 0   // GPIO0  is connected to the left_reverse
#define GPIO1 1   // GPIO1  is connected to the left_forward
#define GPIO9 9   // GPIO9  is connected to the right_reverse
#define GPIO10 10 // GPIO10 is connected to the right_forward
#define GPIO11 11 // GPIO11 is connected to the left TCRT5000 module
#define GPIO12 12 // GPIO12 is connected to the right TCRT5000 module

extern unsigned char g_car_status;

unsigned int left_reverse = 1;
unsigned int left_forward = 1;
unsigned int right_reverse = 1;
unsigned int right_forward = 1;
IotGpioValue trace_detection;
IotGpioValue trace_detection_left;
IotGpioValue trace_detection_right;

void TurnLeft(void)
{
    left_reverse = 0;
    left_forward = 1;
    right_reverse = 1;
    right_forward = 0;
}



void TurnRight(void)
{
    left_reverse = 1;
    left_forward = 0;
    right_reverse = 0;
    right_forward = 1;
}

void GoForward(void)
{
    left_reverse = 0;
    left_forward = 1;
    right_reverse = 0;
    right_forward = 1;
}

void GoBack(void)
{
    left_reverse = 1;
    left_forward = 0;
    right_reverse = 1;
    right_forward = 0;
}

void CarStop(void)
{
    left_reverse = 1;
    left_forward = 1;
    right_reverse = 1;
    right_forward = 1;
}

void RunMotor(void)
{
    gpio_control(GPIO0, left_reverse);
    gpio_control(GPIO1, left_forward);
    gpio_control(GPIO9, right_reverse);
    gpio_control(GPIO10, right_forward);
    hi_udelay(20);
}

void timer1_callback(unsigned int arg)
{
    IoTGpioGetInputVal(GPIO11, &trace_detection);
    if (!((left_reverse = 1) && (left_forward = 0)))
    {
        IoTGpioGetInputVal(GPIO11, &trace_detection);
        if (trace_detection == 1)
        {
            left_reverse = 0;
            left_forward = 1;
            printf("left forward \r\n");
        }
    }

    if (!((right_reverse = 1) && (right_forward = 0)))
    {
        IoTGpioGetInputVal(GPIO12, &trace_detection);
        if (trace_detection == 1)
        {
            right_reverse = 0;
            right_forward = 1;
            printf("right forward \r\n");
        }
    }

    if ((!((left_reverse = 1) && (left_forward = 0))) && (!((right_reverse = 1) && (right_forward = 0))))
    {
        GoForward();
    }

    IoTGpioGetInputVal(GPIO11, &trace_detection_left);
    IoTGpioGetInputVal(GPIO12, &trace_detection_right);
    if (trace_detection_right == 0 && trace_detection_left == 1)
    {
        TurnLeft();
    }
    if (trace_detection_right == 1 && trace_detection_left == 0)
    {
        TurnRight();
    }
}

void Trace_Follow(void)
{  
    unsigned int timer1;
    hi_timer_create(&timer1);
    hi_timer_start(timer1, HI_TIMER_TYPE_PERIOD, 1, timer1_callback, 0);
    GoForward();
    RunMotor();
    while (1) {
        GoForward();
        RunMotor();
        if (g_car_status != CAR_TRACE_STATUS) {
            break;
        }
    }
    hi_timer_delete(timer1);
}