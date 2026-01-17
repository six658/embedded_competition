
#include <stdio.h>
#include <unistd.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "motor_control.h"

#define R_P  IOT_IO_NAME_GPIO_8
#define L_F  IOT_IO_NAME_GPIO_10
#define L_B  IOT_IO_NAME_GPIO_9
#define L_P  IOT_IO_NAME_GPIO_5
#define R_F  IOT_IO_NAME_GPIO_0
#define R_B  IOT_IO_NAME_GPIO_6

void GA12N20Init(void)
{
    // PWM GPIO1,GPIO2初始化
    IoTGpioInit(R_P);
    IoTGpioInit(L_P);
    IoTGpioInit(L_F);
    IoTGpioInit(L_B);
    IoTGpioInit(R_F);
    IoTGpioInit(R_B);

    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_PWM2_OUT);
    IoSetFunc(IOT_IO_NAME_GPIO_8,  IOT_IO_FUNC_GPIO_8_PWM1_OUT);

    // GPIO10方向设置为输出
    IoTGpioSetDir(R_P, IOT_GPIO_DIR_OUT);
    // GPIO2方向设置为输出
    IoTGpioSetDir(L_P, IOT_GPIO_DIR_OUT);

    IoTGpioSetDir(L_F, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(L_B, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(R_F, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(R_B, IOT_GPIO_DIR_OUT);

    // 初始化PWM2
    IoTPwmInit(1);
    // 初始化PWM3
    IoTPwmInit(2);

}

// PWM取值：[1, 65535]，占空比[0-99]
// void car_backward(uint32_t left_pwm_value, uint32_t right_pwm_value)
// {
//     car_stop();
//     IoTGpioSetOutputVal(L_F, 0);
//     IoTGpioSetOutputVal(L_B, 1);
//     IoTGpioSetOutputVal(R_F, 0);
//     IoTGpioSetOutputVal(R_B, 1);
//     IoTPwmStart(1, right_pwm_value, IOT_FREQ);
//     IoTPwmStart(2, left_pwm_value, IOT_FREQ);
    
// }

// void car_forward(uint32_t left_pwm_value, uint32_t right_pwm_value)
// {
//     car_stop();
//     IoTGpioSetOutputVal(L_F, 1);
//     IoTGpioSetOutputVal(L_B, 0);
//     IoTGpioSetOutputVal(R_F, 1);
//     IoTGpioSetOutputVal(R_B, 0);

//     IoTPwmStart(2, left_pwm_value, IOT_FREQ);
//     IoTPwmStart(1, right_pwm_value, IOT_FREQ);
// }

// void car_left(uint32_t right_pwm_value)
// {
//     car_stop();
//     IoTGpioSetOutputVal(R_F, 1);
//     IoTGpioSetOutputVal(R_B, 0);
//     IoTPwmStart(1, right_pwm_value, IOT_FREQ);
// }

// void car_right(uint32_t left_pwm_value)
// {
//     car_stop();
//     IoTGpioSetOutputVal(L_F, 1);
//     IoTGpioSetOutputVal(L_B, 0);
//     IoTPwmStart(2, left_pwm_value, IOT_FREQ);
// }

// void car_stop(void)
// {
//     IoTPwmStop(1);
//     IoTPwmStop(2);
// }

int ABS(int a)
{
	a = a>0?a:(-a);
	return a;
}

void Motor_Set(int left_pwm_value, int right_pwm_value)
{
    IoTPwmStop(1);
    IoTPwmStop(2);

    if(left_pwm_value < 0) {IoTGpioSetOutputVal(L_F, 0); IoTGpioSetOutputVal(L_B, 1);}
    else {IoTGpioSetOutputVal(L_F, 1); IoTGpioSetOutputVal(L_B, 0);}
    if(right_pwm_value < 0) {IoTGpioSetOutputVal(R_F, 0); IoTGpioSetOutputVal(R_B, 1);}
    else {IoTGpioSetOutputVal(R_F, 1); IoTGpioSetOutputVal(R_B, 0); }

    if(left_pwm_value < -99 || left_pwm_value > 99) {left_pwm_value = 99;}
    if(right_pwm_value < -99 || right_pwm_value > 99) {right_pwm_value = 99;}

    IoTPwmStart(1, ABS(left_pwm_value), IOT_FREQ);
    IoTPwmStart(2, ABS(right_pwm_value), IOT_FREQ);

}