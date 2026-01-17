/*
    L298N 电机驱动相关接口
    右面：ENB GPIO6 PWM3 IN3:GPIO3, IN4: GPIO4
    左面：ENA GPIO2 PWM2 IN1:GPIO1, IN2: GPIO0
*/
/*
  0 在起点未接收货物 
  1 运输中，货物在车上 
  2 运输中，货物不在车上
  3 到终点，货物在车上
  5 返程
  6 脱离轨道
*/
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "iot_pwm.h"
#include "measure.h"

#define IOT_PWM_PORT_PWM2   2
#define IOT_PWM_PORT_PWM3   3
#define IOT_FREQ            65535
#define IOT_DUTY            58//60可以；50特殊值（但是动力不足）；不能低于58（58是最慢了）

int car_state=0;

// PWM取值：分频系数[1, 65535] PWM value: frequency division coefficient [1, 65535]
void car_forword(void)
{
 //   car_stop();
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, IOT_GPIO_VALUE1);
    IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_3, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_4, IOT_GPIO_VALUE0);
    IoTPwmStart(IOT_PWM_PORT_PWM2, IOT_DUTY, IOT_FREQ);
}

void car_backword(void)
{
 //   car_stop();
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, IOT_GPIO_VALUE0);
    IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_3, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_4, IOT_GPIO_VALUE1);
    IoTPwmStart(IOT_PWM_PORT_PWM2, IOT_DUTY, IOT_FREQ);
}

void car_stop(void)
{
 //   car_stop();
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, IOT_GPIO_VALUE0);
    IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_3, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_4, IOT_GPIO_VALUE0);
    IoTPwmStart(IOT_PWM_PORT_PWM2, IOT_DUTY, IOT_FREQ);
}

void car_turn_right(void){
   // car_stop();
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, IOT_GPIO_VALUE1);
    IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_3, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_4, IOT_GPIO_VALUE1);
    IoTPwmStart(IOT_PWM_PORT_PWM2, IOT_DUTY, IOT_FREQ);
}

void car_turn_left(void){
  //  car_stop();
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, IOT_GPIO_VALUE0);
    IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_3, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_4, IOT_GPIO_VALUE0);
    IoTPwmStart(IOT_PWM_PORT_PWM2, IOT_DUTY, IOT_FREQ);
}

void car_turn_around(void){
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, IOT_GPIO_VALUE1);
    IoTPwmStart(IOT_PWM_PORT_PWM3, 80, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_3, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_4, IOT_GPIO_VALUE1);
    IoTPwmStart(IOT_PWM_PORT_PWM2, 80, IOT_FREQ);
    osDelay(40);//35
}

void new_car_turn_around(void){
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, IOT_GPIO_VALUE1);
    IoTPwmStart(IOT_PWM_PORT_PWM3, 80, IOT_FREQ);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_3, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_4, IOT_GPIO_VALUE1);
    IoTPwmStart(IOT_PWM_PORT_PWM2, 80, IOT_FREQ);
    osDelay(45);//35
}

void car_tracking(void){ 
    IotGpioValue valueL = IOT_GPIO_VALUE0;
    IotGpioValue valueC = IOT_GPIO_VALUE0;
    IotGpioValue valueR = IOT_GPIO_VALUE0;
    IoTGpioGetInputVal(IOT_IO_NAME_GPIO_10,&valueL);
    IoTGpioGetInputVal(IOT_IO_NAME_GPIO_5,&valueC);
    IoTGpioGetInputVal(IOT_IO_NAME_GPIO_11,&valueR);
    if(car_state == 5){
        if(valueL==IOT_GPIO_VALUE0 && valueC==IOT_GPIO_VALUE1 && valueR==IOT_GPIO_VALUE0){
            car_forword();
        }
        if((valueL==IOT_GPIO_VALUE1 && valueC==IOT_GPIO_VALUE1 && valueR==IOT_GPIO_VALUE0)||(valueL==IOT_GPIO_VALUE1 && valueC==IOT_GPIO_VALUE0 && valueR==IOT_GPIO_VALUE0)){
            car_turn_left();
        }
        if((valueL==IOT_GPIO_VALUE0 && valueC==IOT_GPIO_VALUE1 && valueR==IOT_GPIO_VALUE1)||(valueL==IOT_GPIO_VALUE0 && valueC==IOT_GPIO_VALUE0 && valueR==IOT_GPIO_VALUE1)){
            car_turn_right();
        }
        if(valueL==IOT_GPIO_VALUE0 && valueC==IOT_GPIO_VALUE0 && valueR==IOT_GPIO_VALUE0){
            car_stop();
        }
        if(valueL==IOT_GPIO_VALUE1 && valueC==IOT_GPIO_VALUE1 && valueR==IOT_GPIO_VALUE1){
            car_stop();
            car_state = 0; 
            new_car_turn_around();
            car_stop();
        }
        }
    else{
        float distance = GetDistance();
        if(valueL==IOT_GPIO_VALUE0 && valueC==IOT_GPIO_VALUE1 && valueR==IOT_GPIO_VALUE0){ 
                car_forword();
                car_state = 1;
            
        }
        if((valueL==IOT_GPIO_VALUE1 && valueC==IOT_GPIO_VALUE1 && valueR==IOT_GPIO_VALUE0)||(valueL==IOT_GPIO_VALUE1 && valueC==IOT_GPIO_VALUE0 && valueR==IOT_GPIO_VALUE0)){

                car_state = 1;
            car_turn_left();
            
        }
        if((valueL==IOT_GPIO_VALUE0 && valueC==IOT_GPIO_VALUE1 && valueR==IOT_GPIO_VALUE1)||(valueL==IOT_GPIO_VALUE0 && valueC==IOT_GPIO_VALUE0 && valueR==IOT_GPIO_VALUE1)){
               car_state = 1;
            car_turn_right(); 
        }
        if(valueL==IOT_GPIO_VALUE0 && valueC==IOT_GPIO_VALUE0 && valueR==IOT_GPIO_VALUE0){
            car_state = 6;
            car_stop();
        }
        if(valueL==IOT_GPIO_VALUE1 && valueC==IOT_GPIO_VALUE1 && valueR==IOT_GPIO_VALUE1 && car_state != 0){
            car_state = 3;
            car_stop();
        }
        if(distance>=10){      
        if(car_state == 3){
            car_state = 5;
            car_turn_around();
            car_stop();
        }
        else{
            car_stop();
            if(car_state == 0){
                car_state = 0;
            }
            if(car_state == 1){
                car_state = 2;
            }
        }
        }
        osDelay(2);
    }
}

void L298NInit(void)
{
    // 左电机初始化 
    IoTGpioInit(IOT_IO_NAME_GPIO_4);
    IoTGpioInit(IOT_IO_NAME_GPIO_3);
    IoTGpioInit(IOT_IO_NAME_GPIO_6);

    // 右电机初始化 
    IoTGpioInit(IOT_IO_NAME_GPIO_2);
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);

    // 设置GPIO0、1、3、4的管脚复用关系为IO输出 
    IoSetFunc(IOT_IO_NAME_GPIO_4, IOT_IO_FUNC_GPIO_4_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_3, IOT_IO_FUNC_GPIO_3_GPIO); 
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_GPIO);

    // 设置GPIO2、6的管脚复用关系为PWM输出
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_PWM3_OUT);
    IoSetFunc(IOT_IO_NAME_GPIO_2, IOT_IO_FUNC_GPIO_2_PWM2_OUT);

    // 所有GPIO方向设置为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_3, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_4, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_2, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_0, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_1, IOT_GPIO_DIR_OUT);

    // 初始化PWM2、3
    IoTPwmInit(IOT_PWM_PORT_PWM3);
    IoTPwmInit(IOT_PWM_PORT_PWM2);
}