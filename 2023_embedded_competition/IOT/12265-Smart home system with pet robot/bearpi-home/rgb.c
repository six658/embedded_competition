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
#include "wifiiot_pwm.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "blue.h"



#define PWM_TASK_STACK_SIZE 512
#define PWM_TASK_PRIO 25
int Sleep_val[3]={50,50,50};
int Read_val[3]={1500,900,200};
int Normal_val[3]={1500,1500,1500};


int *Rgb_set;

 void PWMTask(void)
{
    //unsigned int i;

    //初始化GPIO
     
    //设置GPIO_2引脚为输出模式
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_9,  WIFI_IOT_IO_FUNC_GPIO_9_PWM0_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_IO_FUNC_GPIO_0_PWM3_OUT );
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_1,  WIFI_IOT_IO_FUNC_GPIO_1_PWM4_OUT);
  

    //初始化PWM2端口
    PwmInit(WIFI_IOT_PWM_PORT_PWM0);
    PwmInit(WIFI_IOT_PWM_PORT_PWM3);
    PwmInit(WIFI_IOT_PWM_PORT_PWM4);

    while (1)
    {
            if(Rgb_state==5){//睡眠模式
                Rgb_set=Sleep_val;
            }else if(Rgb_state==4){
                Rgb_set=Read_val;
            }else if (Rgb_state==3){
                Rgb_set=Normal_val;
            }else{
               // printf("no RGB\r\n");
                Rgb_set=Sleep_val;
            }
            //输出不同占空比的PWM波
           // printf("1pwm\r\n");
            PwmStart(WIFI_IOT_PWM_PORT_PWM0,Rgb_set[2], 4000);   //B
            PwmStart(WIFI_IOT_PWM_PORT_PWM3, Rgb_set[1], 4000);    //G
            PwmStart(WIFI_IOT_PWM_PORT_PWM4, Rgb_set[0], 4000);  //R
           // printf("pwm\r\n");
            //usleep(1000);
            osDelay(10);
            //osThreadSuspend(PWM_ID);//任务挂起

       
    }
}

// static void PWMExampleEntry(void)
// {
//     osThreadAttr_t attr;

//     attr.name = "PWMTask";
//     attr.attr_bits = 0U;
//     attr.cb_mem = NULL;
//     attr.cb_size = 0U;
//     attr.stack_mem = NULL;
//     attr.stack_size = 512;
//     attr.priority = 25;

//     if (osThreadNew((osThreadFunc_t)PWMTask, NULL, &attr) == NULL)
//     {
//         printf("Falied to create PWMTask!\n");
//     }

  
// }

// APP_FEATURE_INIT(PWMExampleEntry);