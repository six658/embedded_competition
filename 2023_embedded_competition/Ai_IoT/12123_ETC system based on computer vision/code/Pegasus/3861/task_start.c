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
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "hi_io.h"
#include "hi_adc.h"
#include "app_key.h"
#include "app_oled.h"
#include "hx711.h"
#include "uart.h"
#include "iot_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "ssd1306_oled.h"
int value;
unsigned long Weight_Sw;
unsigned long Weight_Maopi=0;

#define UART_BUFF_SIZE 128
#define U_SLEEP_TIME   100000

unsigned char extractedValues[UART_BUFF_SIZE]; // 创建新数组用于存储提取后的值
#define TASK_STACK  (1024 * 4)
#define IOT_GPIO_IDX_5 5 // for hispark_pegasus
#define IOT_GPIO_IDX_9 9 // for hispark_pegasus

static void *LedCntrolDemo(const char *arg)
{
    (void)arg;
    OledInit();
    firstpage();
    return NULL;
}

static void LedControlTask(void)
{
    osThreadAttr_t attr;

    attr.name = "LedCntrolDemo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024; /* 堆栈大小为1024 */
    attr.priority = osPriorityNormal;
    // 报错
    if (osThreadNew((osThreadFunc_t)LedCntrolDemo, NULL, &attr) == NULL) {
        printf("[LedExample] Failed to create LedTask!\n");
    }
}

SYS_RUN(LedControlTask);

void KEYDemo(const char *arg)
{
    key_init();
    hx711_init();
    int flag=1;
    while(1)
    {
    if(flag==100)
    {
        Weight_Maopi=HX711_Read();
    }
    if(flag>100)
    {    
        Weight_Sw=weighr_value(Weight_Maopi,flag); 
    }
    value=key_value();
    if(value==1)
    {
        second(Weight_Sw,extractedValues);
    }
    flag++;
    }
}


static void StartTask(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "KEYDemo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASK_STACK;
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)KEYDemo, NULL, &attr) == NULL) {
        printf("Falied to create KEYDemo!\n");
    }
}

SYS_RUN(StartTask);

static void UartTask(void)
{
    uint32_t count = 0;
    uint32_t len = 0;
    uint32_t j = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
     uint32_t k = 0;
    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();
    while (1) {
        // 通过UART1 发送数据 Send data through UART1
   //     IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
        // 通过UART1 接收数据 Receive data through UART1
        len = IoTUartRead(1, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0) {
            // 把接收到的数据打印出来 Print the received data
         //   printf("Uart Read Data is: [ %d ] %s \r\n", count, uartReadBuff);
            if (uartReadBuff[0] == '0' || uartReadBuff[0] == '1' || uartReadBuff[0] == '2' ||
                uartReadBuff[0] == '3' || uartReadBuff[0] == '4' || uartReadBuff[0] == '5' ||
                uartReadBuff[0] == '6' || uartReadBuff[0] == '7' || uartReadBuff[0] == '8' ||
                uartReadBuff[0] == '9' || uartReadBuff[0] == 'A' || uartReadBuff[0] == 'B' ||
                uartReadBuff[0] == 'C' || uartReadBuff[0] == 'D' || uartReadBuff[0] == 'E' ||
                uartReadBuff[0] == 'F' || uartReadBuff[0] == 'G' || uartReadBuff[0] == 'H' ||
                uartReadBuff[0] == 'J' || uartReadBuff[0] == 'K' || uartReadBuff[0] == 'L' ||
                uartReadBuff[0] == 'M' || uartReadBuff[0] == 'N' || uartReadBuff[0] == 'P' ||
                uartReadBuff[0] == 'Q' || uartReadBuff[0] == 'R' || uartReadBuff[0] == 'S' ||
                uartReadBuff[0] == 'T' || uartReadBuff[0] == 'U' || uartReadBuff[0] == 'V' ||
                uartReadBuff[0] == 'W' || uartReadBuff[0] == 'X' || uartReadBuff[0] == 'Y' ||
                uartReadBuff[0] == 'Z' || uartReadBuff[0] == 'e' || uartReadBuff[0] == 'l') {
        // 执行操作
            extractedValues[j] = uartReadBuff[0]; // 将满足条件的值存储到新数组中
            j++; // 更新提取后数组的索引
        }
            
        }
        usleep(U_SLEEP_TIME);
    
        count++;
    }
}

void UartExampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "UartTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 5 * 1024; // 任务栈大小*1024 stack size 5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr) == NULL) {
        printf("[UartTask] Failed to create UartTask!\n");
    }
}

APP_FEATURE_INIT(UartExampleEntry);