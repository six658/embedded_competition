/*
 * Copyright (C) 2022 HiHope Open Source Organization .
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 *
 * limitations under the License.
 */
#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "iot_pwm.h"
#include "hi_pwm.h"
#include "hi_gpio.h"
#include "iot_log.h"
#include "publicshare.h"
#include "sg90.h"
#define GPIO0 0
#define GPIO1 1
#define GPIO2 2
#define GPIO3 3
#define GPIO4 4
#define GPIO5 5
#define GPIO6 6
#define GPIO7 7
#define GPIO8 8
#define GPIO9 9
#define GPIO10 10
#define GPIO11 11
#define GPIO12 12
#define GPIO14 14
#define GPIO13 13
#define COUNT 10
#define GPIOFUNC 0
#define PWM_FREQ_FREQUENCY  (60000)
// #define M42_SUBSCRIBE_MM "m42howmm"
// #define M42_SUBSCRIBE_stop "0"  //42步进电机停止
// #define M42_SUBSCRIBE_forward "1"  //步进电机前传
// #define M42_SUBSCRIBE_behind "2"  //步进电机后传
// int c42_code;

static int carmode123=-1;
static int c42state123=-1;
 static int clearnstate=-1;
static int clearn_zorss=-1;
static long long gettime_old;
static long long gettiem_now;
void gpio_control (unsigned int  gpio, IotGpioValue value)
{
    // hi_io_set_func(gpio, GPIOFUNC);
    // IoTGpioSetDir(gpio, IOT_GPIO_DIR_OUT);
    // IoTGpioSetOutputVal(gpio, value);
    hi_io_set_func(gpio, 0);
    hi_gpio_set_dir(gpio, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(gpio, value);
}
void car_stop(void)
{
    gpio_control(GPIO2, IOT_GPIO_VALUE0);
    gpio_control(GPIO8, IOT_GPIO_VALUE0);
    gpio_control(GPIO11, IOT_GPIO_VALUE0);
    gpio_control(GPIO12, IOT_GPIO_VALUE0);
}
void c42_run(IotGpioValue value6,IotGpioValue value7,IotGpioValue value9,IotGpioValue value10)
{
    gpio_control(GPIO6, value6);
    gpio_control(GPIO7, value7);
    gpio_control(GPIO9, value9);
    gpio_control(GPIO10, value10);
}
void clearn_run(IotGpioValue value9,IotGpioValue value10)
{
    gpio_control(GPIO9, value9);
    gpio_control(GPIO10, value10);
}
void carstr_zzzrun(IotGpioValue value11,IotGpioValue value12,IotGpioValue value13,IotGpioValue value14)
{
    gpio_control(GPIO2, value11);
    gpio_control(GPIO8, value12);
    gpio_control(GPIO11, value13);
    gpio_control(GPIO12, value14);
}
void c42_stop()
{

    gpio_control(GPIO6, IOT_GPIO_VALUE0);
    gpio_control(GPIO7, IOT_GPIO_VALUE0);
    gpio_control(GPIO9, IOT_GPIO_VALUE0);
    gpio_control(GPIO10, IOT_GPIO_VALUE0);
}

void testwhereturn(unsigned int B42_state)
{
    // printf("%d",(unsigned int)B42_state);
    unsigned int x=0;
    if(B42_state==2)
    {
     for (x=0;x<8;x++)
    {
        switch(x)
        {
            case 0 :
            {
                c42_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);

            }break;
            case 1 :
            {
                c42_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
            }break;
            case 2 :
            {
                c42_run(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
            }break;
            case 3 :
            {
               c42_run(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0);
            }break;
            case 4 :
            {
                c42_run(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
            }break;
            case 5 :
            {
                c42_run(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0);
            }break;
            case 6 :
            {
                c42_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0);
            }break;
            case 7 :
            {
               c42_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
            }break;
          
        }
          hi_sleep(1);
    } 
    }
    else if(B42_state==1)
    {
       for (x=0;x<8;x++)
    {
        switch(x)
        {
          case 7 :
            {
                c42_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);

            }break;
            case 6 :
            {
                c42_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
            }break;
            case 5 :
            {
                c42_run(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
            }break;
            case 4 :
            {
               c42_run(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0);
            }break;
            case 3 :
            {
                c42_run(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
            }break;
            case 2 :
            {
                c42_run(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0);
            }break;
            case 1 :
            {
                c42_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0);
            }break;
            case 0 :
            {
               c42_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
            }break;

        }
          hi_sleep(1);
    }
    }
     else if(B42_state==0)
    {

        c42_stop();
    }
}

void carsgogoogovoid()
{
    carstr_zzzrun(IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0);
}
void carstopvoid()
{
    carstr_zzzrun(IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0);
}
void carleft()
{
    carstr_zzzrun(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0);
}
void carright()
{
    carstr_zzzrun(IOT_GPIO_VALUE0,IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
}
void carbehind()
{
    carstr_zzzrun(IOT_GPIO_VALUE1,IOT_GPIO_VALUE0,IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
}
void clearn_startt()
{
    clearn_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE1);
}
void clearn_stop()
{
    clearn_run(IOT_GPIO_VALUE0,IOT_GPIO_VALUE0);
}
// void vdsadasdd()
// {
//     g_ligthStatus=g_ligthStatus1;
//     if(g_ligthStatus== HI_TRUE)
//     wechatControlDeviceMsg(HI_GPIO_VALUE0);
//     else 
//     wechatControlDeviceMsg(HI_GPIO_VALUE1);
// }

// static void DemoMsgRcvCallBack(int qos, const char *topic, const char *payload)
// {
//     // IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
//     // /* 云端下发命令后，板端的操作处理 */
//     // if (strstr(payload, "light") != NULL) {
//     //      wechatControlDeviceMsg(HI_GPIO_VALUE1);
//     //         g_ligthStatus = HI_FALSE;
//     //     } else {
//     //         wechatControlDeviceMsg(HI_GPIO_VALUE0);
//     //         g_ligthStatus = HI_TRUE;
//     // }
//     // if(strstr(payload, "forwardd")!=NULL){
//     //     car_mode=1;
//     // }else if(strstr(payload, "lefft")!=NULL){
//     //     car_mode=2;
//     // }else if(strstr(payload, "rightt")!=NULL){
//     //     car_mode=3;
//     // }else if(strstr(payload, "behindd")!=NULL){
//     //     car_mode=4;
//     // }else if(strstr(payload, "stopcar")!=NULL){
//     //     car_mode=0;
//     // }

//     // if(strstr(payload, "bigg")!=NULL){
//     //     c42_statre=1;
//     // }else if(strstr(payload, "smalll")!=NULL){
//     //     c42_statre=2;
//     // }else if(strstr(payload, "stopfour")!=NULL){
//     //     c42_statre=0;
//     // }
//     // // if(strstr(payload,"forwardd"))
//     return HI_NULL;
// }
// void c42_eunn(void)
// {
//     testwhereturn(c42_statre);
// }
// void car_run(void)
// {
//     if(car_mode==0){
//         carstopvoid();
//     }else if(car_mode==1){
//         carsgogoogovoid();
//     }else if(car_mode==2){
//         carleft();
//     }else if(car_mode==3){
//         carright();
//     }else if(car_mode==4){
//         carbehind();
//     }
// }
void car_run(int carmode12)
{ 
    if(carmode12==0){
        car_stop();
    }else if(carmode12==1){ //前 1是
        
       carsgogoogovoid(); //前进
    }else if(carmode12==2){//左
        carleft(); //左转
    }else if(carmode12==3){ //右
        
        carright(); //右转
    }else if(carmode12==4){//后
     carbehind();  //后退
         
    }else if(carmode12==5){
        car_stop();
    }
    // printf("the carmode123 is %d",carmode12);
}
static void *Car_Task1(const char *arg)
{

    // carstopvoid();
    // c42_stop();
    long long timejiange;
    c42_stop();
    car_stop();
    clearn_stop();
    while(1)
    {
        car_run(carmode123);
        // c42_eunn();
        testwhereturn(c42state123);
        // if (osMutexAcquire(mutex, 100))  {
        //     // 读取共享数据项
            carmode123=sharedadada.car_mode0;
            c42state123=sharedadada.c42_statre0;
            clearnstate=sharedadada.clearn_mode;
            clearn_zorss=sharedadada.clearn_zors;
            gettime_old=sharedadada.get_time_old;
        // if(clearn_zorss==1 )
        // {
        //     gettiem_now=hi_get_us();
        //     timejiange = gettiem_now - gettime_old;
        //     if((gettiem_now - gettime_old)<=3000000){
        //         clearnstate=1;
        //     printf("the gettiem_now is %lld,\n,the gettiem_now is %lld\n,and the jiange is %lld,",gettiem_now,gettime_old,timejiange);
        //         clearn_startt();
        //     }else{
        //         // clearn_stop();
        //         clearn_zorss=0;
        //         clearnstate=0;
        //     }
        //     clearn_startt();
        // } 
        if(clearnstate){
            clearn_startt();
        }else if(clearnstate==0){
            clearn_stop();
            clearn_zorss=0;
        }
        // if(uart_flag==1)
        //     {
        //         uart_flag=0;
        //         Uart1GpioInit();
        //         Uart1taurus();
        //     }
        //     ledtaurus = IoTUartRead(HI_UART_IDX_1, uartbufftaurus, UART_BUFF_SIZE);
        //     if(ledtaurus>0){
        //         if (strstr(uartbufftaurus, "OK") != NULL){
        //             quexian_num++;
        //         } is

        //     }
        //     // 释放互斥锁
        //     osMutexRelease(mutex);
        // }
        // osDelay(30);
        // osMutexDelete(mutex);
        // printf("%d  %d  %d",carmode123,c42state123,clearnstate);
        // printf("%d  %d  %d",carmode123,c42state123,clearnstate);
        TaskMsleep(1);
    }
}
static void Car_Entry1(void)
{
    osThreadAttr_t attr;

    attr.name = "Car_Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024;
    attr.priority = 25;

    if(osThreadNew((osThreadFunc_t)Car_Task1, NULL, &attr) == NULL)
    {
        // printf(" [Car_Entry] Falied to create Car_Task! \n");
    }
}

SYS_RUN(Car_Entry1);