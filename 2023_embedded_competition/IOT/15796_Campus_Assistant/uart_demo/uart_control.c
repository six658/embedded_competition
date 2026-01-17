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
#include <string.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"

#define UART_BUFF_SIZE 100
#define U_SLEEP_TIME   200000

#define butnBACK 1
#define butnUP 2
#define butnOK 3
#define butnLEFT 5
#define butnDOWN 6
#define butnRIGHT 7

extern unsigned char ledflag;
extern unsigned char temp;  	    
extern unsigned char humi;
extern int illum;

extern int user_key_value;

char sensor_data[100];
extern int send_time;
extern int Hour;
extern int Minute;
extern int date;

void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    // 设置GPIO6的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    // 设置GPIO5的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 115200，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 115200, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}

static void UartTask(void)
{
    char data[100];  // 声明字符数组
    uint32_t count = 0;
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();
//    sprintf(sensor_data,"%d:%d:%d:%d:%d:%d!",Hour,Minute,date,temp,humi,illum);
//    IoTUartWrite(HI_UART_IDX_1, (unsigned char*)sensor_data, strlen(sensor_data));
//    printf("Message send out!\n");
    while (1) {
        // 通过UART1 发送数据 Send data through UART1
        switch (user_key_value)
        {
        case butnBACK:
            strcpy(data, "1!");
            IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
            user_key_value = 0;
            break;
        case butnUP:
            strcpy(data, "2!");
            IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
            user_key_value = 0;
            break;
        case butnOK:
            strcpy(data, "3!");
            IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
            user_key_value = 0;
            break;
        case butnLEFT:
            strcpy(data, "5!");
            IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
            user_key_value = 0;
            break;
        case butnDOWN:
            strcpy(data, "6!");
            IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
            user_key_value = 0;
            break;
        case butnRIGHT:
            strcpy(data, "7!");
            IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
            user_key_value = 0;
            break;
        default:
            break;
        }
        if(send_time == 1000 || send_time == 100){
            sprintf(sensor_data,"%d:%d:%d:%d:%d:%d!",Hour,Minute,date,temp,humi,illum);
            IoTUartWrite(HI_UART_IDX_1, (unsigned char*)sensor_data, strlen(sensor_data));
            printf("Message send out!\n");
            send_time = 0;
        }
        usleep(U_SLEEP_TIME);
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
