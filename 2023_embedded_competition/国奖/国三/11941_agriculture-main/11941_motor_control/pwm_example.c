/*
 * Copyright (c) 2020 Nanjing Xiaoxiongpai Intelligent Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <stdbool.h>
#include <unistd.h>

#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_pwm.h"
#include "ohos_init.h"


#define BUTTON_F1_GPIO 11
#define BUTTON_F2_GPIO 12
#define THREAD_STACK_SIZE (1024 * 4)
#define THREAD_PRIO 25

#define PWM_CHANGE_TIMES 100
#define PWM_FREQ 40000
#define PWM_DELAY_10US 10

int mode = 1, step = 0;
bool F1_ON=0, F2_ON=0;

static void motor1_forward(void)
{
    IoTGpioSetOutputVal(1, 1);
    IoTGpioSetOutputVal(2, 0);
}
static void motor1_back(void)
{
    IoTGpioSetOutputVal(1, 0);
    IoTGpioSetOutputVal(2, 1);
}
static void motor2_forward(void)
{
    IoTGpioSetOutputVal(3, 1);
    IoTGpioSetOutputVal(5, 0);
}
static void motor2_back(void)
{
    IoTGpioSetOutputVal(3, 0);
    IoTGpioSetOutputVal(5, 1);
}
static void motor_stop(void)
{
    IoTGpioSetOutputVal(1, 1);
    IoTGpioSetOutputVal(2, 1);
    IoTGpioSetOutputVal(3, 1);
    IoTGpioSetOutputVal(5, 1);
}

static void F1Pressed(char *arg)
{
    (void)arg;
    F1_ON=1;
    printf("F1_ON\n");
}

static void F2Pressed(char *arg)
{
    (void)arg;
    F2_ON=1;
    printf("F2_ON\n");
}

/**
 * @brief pwm task output PWM with different duty cycle
 *
 */

void WHEEL_GPIO_INIT(void)
{
     // init gpio of LED
    IoTGpioInit(1);
    // set the GPIO_2 multiplexing function to PWM
    IoTGpioSetFunc(1, IOT_GPIO_FUNC_GPIO_1_GPIO);
    // set GPIO_2 is output mode
    IoTGpioSetDir(1, IOT_GPIO_DIR_OUT);

    // init gpio of LED
    IoTGpioInit(2);
    // set the GPIO_2 multiplexing function to PWM
    IoTGpioSetFunc(2, IOT_GPIO_FUNC_GPIO_2_GPIO);
    // set GPIO_2 is output mode
    IoTGpioSetDir(2, IOT_GPIO_DIR_OUT);

     // init gpio of LED
    IoTGpioInit(3);
    // set the GPIO_2 multiplexing function to PWM
    IoTGpioSetFunc(3, IOT_GPIO_FUNC_GPIO_3_GPIO);
    // set GPIO_2 is output mode
    IoTGpioSetDir(3, IOT_GPIO_DIR_OUT);

    // init gpio of LED
    IoTGpioInit(5);
    // set the GPIO_2 multiplexing function to PWM
    IoTGpioSetFunc(5, IOT_GPIO_FUNC_GPIO_5_GPIO);
    // set GPIO_2 is output mode
    IoTGpioSetDir(5, IOT_GPIO_DIR_OUT);
}

void ButtonSet(void)
{
    IoTGpioInit(BUTTON_F1_GPIO);
    IoTGpioSetFunc(BUTTON_F1_GPIO, IOT_GPIO_FUNC_GPIO_11_GPIO);
    IoTGpioSetDir(BUTTON_F1_GPIO, IOT_GPIO_DIR_IN);
    IoTGpioSetPull(BUTTON_F1_GPIO, IOT_GPIO_PULL_UP);
    IoTGpioRegisterIsrFunc(BUTTON_F1_GPIO, IOT_INT_TYPE_EDGE, IOT_GPIO_EDGE_FALL_LEVEL_LOW, F1Pressed, NULL);

    IoTGpioInit(BUTTON_F2_GPIO);
    IoTGpioSetFunc(BUTTON_F2_GPIO, IOT_GPIO_FUNC_GPIO_12_GPIO);
    IoTGpioSetDir(BUTTON_F2_GPIO, IOT_GPIO_DIR_IN);
    IoTGpioSetPull(BUTTON_F2_GPIO, IOT_GPIO_PULL_UP);
    IoTGpioRegisterIsrFunc(BUTTON_F2_GPIO, IOT_INT_TYPE_EDGE, IOT_GPIO_EDGE_FALL_LEVEL_LOW, F2Pressed, NULL);

}

void ButtonFunc(void)
{
    int t;
    if(F1_ON){
        if(mode==1){
            motor1_forward();
            motor2_forward();
            msleep(250);
            motor_stop();
            mode = 2;
        }
        else if(mode==2){
            motor1_back();
            motor2_back();
            msleep(250);
            //motor_stop();
            mode = 1;
        }
        F1_ON=0;
    }
    if(F2_ON){
        if(step==2)
            step*=-1;
        if(step>=0){
            motor1_forward();
            motor2_back();
            msleep(250);
            motor_stop();
            step++;
        }
        else{
            motor1_back();
            motor2_forward();
            msleep(250);
            motor_stop();
            step++;
        }
        F2_ON=0;
    }
}

static void PwmTask(void)
{
    WHEEL_GPIO_INIT();
    ButtonSet();
    while(1){
        ButtonFunc();
        sleep(1);
    }
    // while(1){
    //     motor1_forward();
    //     sleep(2);
    //     motor1_back();
    //     sleep(2);
    // }
}

/**
 * @brief Main Entry of the Pwm Example
 *
 */
static void PwmExampleEntry(void)
{
    osThreadAttr_t attr;

    attr.name = "PwmTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = THREAD_STACK_SIZE;
    attr.priority = THREAD_PRIO;

    if (osThreadNew((osThreadFunc_t)PwmTask, NULL, &attr) == NULL) {
        printf("Failed to create PwmTask!\n");
    }
}

APP_FEATURE_INIT(PwmExampleEntry);