/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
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
 * limitations under the License.
 */

#include <stdio.h>
#include <stdlib.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "iot_gpio_ex.h"
#include "iot_watchdog.h"
#include "hi_time.h"
#include"iot_gpio_ex.h"
#define  COUNT   10
#define  FREQ_TIME    20000


unsigned int leftrightposition; //上下舵机当前位置
unsigned int leftrightpositionSet; //上下舵机目标位置
unsigned int updownposition; //左右舵机当前位置
unsigned int updownpositionSet; //左右舵机目标位置
unsigned int positionInc = 5; //舵机转到目标位置的每一步的递增量
unsigned int time = 1000;

void updownSetAngle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE1);
    hi_udelay(duty);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7, IOT_GPIO_VALUE0);
    hi_udelay(time - duty);
}   
void leftrightSetAngle(unsigned int duty)
{
    unsigned int time = FREQ_TIME;

    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE1);
    hi_udelay(duty);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_6, IOT_GPIO_VALUE0);
    hi_udelay(time - duty);
}   
// // 这个函数在时间不为0时，并不直接改变舵机位置，而是设置一些变量和标志让一个一直循环的线程来改变
// void left_setPosition(unsigned int pos){//设定舵机目标位置，和从当前位置转到目标位置的时间
//     positionSet = position+(100/9)*pos;
//     if (positionSet > 2500){
//         positionSet= 2500;
//     }else if (positionSet < 500){
//         positionSet= 500;
//     }
//     while (1){
//         SetAngle(position); 
//         TaskMsleep(10);
//         position+=positionInc;
//         if(position>=positionSet){
//             break;
//         }
//         }
//     position = positionSet; //当前位置设为目标位置
//     TaskMsleep(time);
//     }
// void right_setPosition(unsigned int pos){//设定舵机目标位置，和从当前位置转到目标位置的时间
//     positionSet = position-(100/9)*pos;
//     if (positionSet > 2500){
//         positionSet= 2500;
//     }else if (positionSet < 500){
//         positionSet= 500;
//     }
//     while (1){
//         SetAngle(position); 
//         TaskMsleep(10);
//         position-=positionInc;
//         if(position<=positionSet){
//             break;
//         }
//     }
//     position = positionSet; //当前位置设为目标位置
//     TaskMsleep(time);
//     }
void leftrightsetPosition(unsigned int pos){//设定舵机目标位置，和从当前位置转到目标位置的时间
    leftrightpositionSet = pos;
    if (leftrightpositionSet > 2500){
        leftrightpositionSet= 2500;
    }else if (leftrightpositionSet < 500){
        leftrightpositionSet= 500;
    }
    while (1){
        if(leftrightposition>leftrightpositionSet){
            leftrightSetAngle(leftrightposition);  
            TaskMsleep(10);
            leftrightposition-=positionInc;
            if(leftrightposition<=leftrightpositionSet){
                break;
            }
        }else{
            leftrightSetAngle(leftrightposition); 
            TaskMsleep(10);
            leftrightposition+=positionInc;
            if(leftrightposition>=leftrightpositionSet){
                break;
            }
         }
    }
    leftrightposition = leftrightpositionSet; //当前位置设为目标位置
    TaskMsleep(time);
    }
void updownsetPosition(unsigned int pos){//设定舵机目标位置，和从当前位置转到目标位置的时间
    updownpositionSet = pos;
    if (updownpositionSet > 2500){
        updownpositionSet= 2500;
    }else if (updownpositionSet < 500){
        updownpositionSet= 500;
    }
    while (1){
        if(updownposition>updownpositionSet){
            updownSetAngle(updownposition);  
            TaskMsleep(10);
            updownposition-=positionInc;
            if(updownposition<=updownpositionSet){
                break;
            }
        }else{
            updownSetAngle(updownposition); 
            TaskMsleep(10);
            updownposition+=positionInc;
            if(updownposition>=updownpositionSet){
                break;
            }
         }
    }
    updownposition = updownposition; //当前位置设为目标位置
    TaskMsleep(time);
    }

void S92RInit(void){
    unsigned int a=IoTGpioInit(IOT_IO_NAME_GPIO_6);
    // printf("%d\n",a);
    unsigned int b=IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_2_GPIO);
    // printf("%d\n",b);
    unsigned int c=IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    // printf("%d\n",c);
    unsigned int d=IoTGpioInit(IOT_IO_NAME_GPIO_7);
    unsigned int e=IoSetFunc(IOT_IO_NAME_GPIO_7, IOT_IO_FUNC_GPIO_2_GPIO);
    unsigned int f=IoTGpioSetDir(IOT_IO_NAME_GPIO_7, IOT_GPIO_DIR_OUT);
}




