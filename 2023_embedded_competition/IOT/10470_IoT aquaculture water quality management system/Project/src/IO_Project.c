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
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "temperature.h"
#include "IO_Project.h"
TIME_RUN TIME;
unsigned int delay_min = 0;
unsigned int delay_sec = 0;
int end_stage1 = 0;

extern unsigned int TM_MIN;//系统时间
extern unsigned int TM_SEC;//系统时间
extern unsigned int tm_sec;
int delay_i = 0;

int switch1 =0;
int switch2 =0;
int switch3 =0;
int switch4 =0;
int switch5 =0;
int switch6 =0;

void test_01(void);
void motor_switch(void);
void Motor_Start(int id);
void Motor_Stop(int id);

void IOTask(void)
{
    //初始化GPIO
    GpioInit();

    //设置GPIO_2的复用功能为普通GPIO
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_12, WIFI_IOT_IO_FUNC_GPIO_12_GPIO);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_13, WIFI_IOT_IO_FUNC_GPIO_13_GPIO);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_IO_FUNC_GPIO_14_GPIO);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_IO_FUNC_GPIO_7_GPIO);

    //设置GPIO_2为输出模式
    GpioSetDir(WIFI_IOT_GPIO_IDX_8, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir(WIFI_IOT_GPIO_IDX_12, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir(WIFI_IOT_GPIO_IDX_2, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir(WIFI_IOT_GPIO_IDX_13, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir(WIFI_IOT_GPIO_IDX_14, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir(WIFI_IOT_GPIO_IDX_7, WIFI_IOT_GPIO_DIR_OUT);

}

void test_01(void)
{
    switch1 = 0;switch2 = 0;switch3 = 0;switch4 = 0;switch5 = 0;switch6 = 0;
    motor_switch();
    usleep(3000000);
    switch1 = 1;switch2 = 0;switch3 = 0;switch4 = 0;switch5 = 0;switch6 = 0;
    motor_switch();
    usleep(3000000);
    switch1 = 0;switch2 = 1;switch3 = 0;switch4 = 0;switch5 = 0;switch6 = 0;
    motor_switch();
    usleep(3000000);
    switch1 = 0;switch2 = 0;switch3 = 1;switch4 = 0;switch5 = 0;switch6 = 0;
    motor_switch();
    usleep(3000000);
    switch1 = 0;switch2 = 0;switch3 = 0;switch4 = 1;switch5 = 0;switch6 = 0;
    motor_switch();
    usleep(3000000);
    switch1 = 0;switch2 = 0;switch3 = 0;switch4 = 0;switch5 = 1;switch6 = 0;
    motor_switch();
    usleep(3000000);
    switch1 = 0;switch2 = 0;switch3 = 0;switch4 = 0;switch5 = 0;switch6 = 1;
    motor_switch();
    usleep(3000000);
}

void motor_switch(void)
{
    int switch_values[] = {switch1, switch2, switch3, switch4, switch5, switch6};
    int i;
    for (i = 0; i < 6; i++) {
        if (switch_values[i]) {
            Motor_Start(i + 1);
        } else {
            Motor_Stop(i + 1);
        }
    }
}

void motor_on_stage(int id)
{
    switch (id)
    {
    case 1:
        switch1 = 1;
        break;
    case 2:
        switch2 = 1;
        break;
    case 3:
        switch3 = 1;
        break;
    case 4:
        switch4 = 1;
        break;
    case 5:
        switch5 = 1;
        break;
    case 6:
        switch6 = 1;
        break;          
    }
}

void motor_off_stage(int id)
{
    switch (id)
    {
    case 1:
        switch1 = 0;
        break;
    case 2:
        switch2 = 0;
        break;
    case 3:
        switch3 = 0;
        break;
    case 4:
        switch4 = 0;
        break;
    case 5:
        switch5 = 0;
        break;
    case 6:
        switch6 = 0;
        break;          
    }
}

void Motor_Start(int id)
{
    switch(id)
    {
        case 1:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_8, 1);break;
        case 2:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_12, 1);break;
        case 3:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 1);break;
        case 4:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_13, 1);break;
        case 5:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_14, 1);break;
        case 6:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_7, 1);break;
        default:break;
    }
}

void Motor_Stop(int id)
{
     switch(id)
    {
        case 1:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_8, 0);break;
        case 2:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_12, 0);break;
        case 3:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_2, 0);break;
        case 4:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_13, 0);break;
        case 5:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_14, 0);break;
        case 6:GpioSetOutputVal(WIFI_IOT_GPIO_IDX_7, 0);break;
        default:break;
    }
}


void Motor_open_time(int id,int time)
{
    delay_sec = time + tm_sec;
    printf("delay_sec %d\n",delay_sec);
    printf("tm_sec %d\n",tm_sec);
    printf("time %d\n",time);
    if(tm_sec <= delay_sec)motor_on_stage(id);
    while(tm_sec <= delay_sec)
    {       
        printf("motor_star\n");
        printf("tm_sec %d\n",tm_sec);
        if(tm_sec > delay_sec)goto stop;
    }
stop:
        motor_off_stage(id);
        printf("motor_stop\n");
        tm_sec = 0;
    printf("offer");
}



