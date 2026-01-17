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
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"
#include "DHT_demo.h"
#include "rgb.h"
#include "ttsmall.h"
#include "door.h"
#include "person.h"
#include "hi_io.h" 
#include "hi_uart.h"
#include "hi_types_base.h"
#include "humi.h"


#define UART_TASK_STACK_SIZE 1024 * 8
//#define UART_TASK_PRIO 25
#define UART_BUFF_SIZE 1000


hi_u8 Mrobot[20] = {0};
int ID = 0;
char datas[5];

 //温湿度部分**********2
  unsigned  char Temp;
  unsigned char Humi;

  //**************rgb
  char  Rgb_state;  // 20睡眠  21阅读  22照明    3开灯  4休息模式   5关灯
  //*******comunicate****control
  char Fan_state;   //open--1  close--2
  char Door_state;  //open--6   close--7
  char HuM_state;   //open--10   close--11
  char Person_state;//open--8  close--9
  osThreadId_t PWM_ID;

static void SpeakerCtrMRobot(void)
{
    switch (ID)
    {
    case 5:
    {
       Rgb_state=5;
        return;
    }
    case 4:
    {
        Rgb_state=4;
        return;
    }
    case 3:
    {
        Rgb_state=3;
        return;
    }
    case 1:
    {
        Fan_state=1;
        return;
    }
    case 2:
    {
        Fan_state=2;
        return;
    }
    case 6:
    {
        Door_state=6;
        return;
    }
    case 7:
    {
        Door_state=7;
        return;
    }
    case 10:
    {
        HuM_state=10;
        return;
    }
    case 11:
    {
        HuM_state=11;
        return;
    }
    case 8:
    {
        Person_state=8;
        return;
    }
    case 9:
    {
        Person_state=9;
        return;
    }
    default:
    {
        return;
    }
    }
}

void UART_Task(void)
{

    int ret;
    while (1)
    {
        
        ret = hi_uart_read_timeout(HI_UART_IDX_1, Mrobot, sizeof(Mrobot), 1000); //限时读取 防堵塞(Mrobot, 5);
        printf("ret bluetooth read:  %d \n", ret);
        printf("udp recv data is \" %s \".\n\r", Mrobot);

        ID = atoi((char *)Mrobot);
         printf("udp recv data is \" %d \".\n\r",ID);                        
       // printf("ret bluetooth read:  %s \n", Mrobot[2]);
        // printf("sut032mrobot:%0x \n", sut032mrobot);
        if (ID != 0)
        {
            SpeakerCtrMRobot();
        }
        memset(Mrobot, 0, sizeof(Mrobot));
        osDelay(200);
    }
}  

void UART_WR_TASK(void){

     WifiIotUartAttribute uart_attr = {
        //baud_rate: 9600
        .baudRate = 9600,

        //data_bits: 8bits
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };

    //Initialize uart driver
    UartInit(WIFI_IOT_UART_IDX_1, &uart_attr, NULL);
     datas[0]=0xA5;
     datas[4]=0x5A;
     datas[1]=33;
     datas[2]=44;
    while(1){
         DHT11_Read_Data(&Temp, &Humi);
         datas[1]=Temp;
         datas[2]=Humi;
         datas[3]=datas[1]+datas[2];
         UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)datas, strlen(datas));
         osDelay(100);
    }
    

}



static void MY_TASK(void)
{
    GpioInit();
    osThreadAttr_t attr;

    attr.name = "UART_Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024*2;
    attr.priority = 25;

    if (osThreadNew((osThreadFunc_t)UART_Task, NULL, &attr) == NULL)
    {
        printf("[ADCExample] Falied to create UART_Task!\n");
    }
    // attr.name="DHTTask";
    // attr.priority = 24;
    // attr.stack_size =1024*6;
    //  if (osThreadNew((osThreadFunc_t)DHTTask, NULL, &attr) == NULL)
    // {
    //     printf("[ADCExample] Falied to create DHT_Task!\n");
    // }

    attr.name="TTS_TASK";
    attr.priority = 24;
    attr.stack_size = 1024;
    PWM_ID=osThreadNew((osThreadFunc_t)TTS_TASK, NULL, &attr);
     if (PWM_ID == NULL)
    {
        printf("[ADCExample] Falied to create PWM_Task!\n");
    }

    attr.name="HUMI_TASK";
    attr.priority = 24;
    attr.stack_size = 1024;
    
     if (osThreadNew((osThreadFunc_t)HUMI_TASK, NULL, &attr) == NULL)
    {
        printf("[ADCExample] Falied to create PWM_Task!\n");
    }

     attr.name="PWMTask";
    attr.priority = 24;
    attr.stack_size =1024*2;
     if (osThreadNew((osThreadFunc_t)PWMTask, NULL, &attr) == NULL)
    {
        printf("[ADCExample] Falied to create DHT_Task!\n");
    }

       attr.name="Sg92RTask";
       attr.priority = 25;
       attr.stack_size =1024*5;
     if (osThreadNew((osThreadFunc_t)Sg92RTask, NULL, &attr) == NULL)
    {
        printf("[ADCExample] Falied to create DHT_Task!\n");
    }
    
       attr.name="PERSON_TASK";
       attr.priority = 24;
       attr.stack_size =1024*2;
     if (osThreadNew((osThreadFunc_t)PERSON_TASK, NULL, &attr) == NULL)
    {
        printf("[ADCExample] Falied to create DHT_Task!\n");
    }

    attr.name="UART_WR_TASK";
    attr.priority = 24;
    attr.stack_size =1024;
     if (osThreadNew((osThreadFunc_t)UART_WR_TASK, NULL, &attr) == NULL)
    {
        printf("[ADCExample] Falied to create DHT_Task!\n");
    }

   
}

APP_FEATURE_INIT(MY_TASK);