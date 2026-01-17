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
// "IMU_Uart:IMU_control",

// Uart2用来接收IMU数据  Uart1接收小车电机转速  算完发给3516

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

#include "im948_CMD.h"
#include<sys/time.h>

#include"car_CMD.h"

#define UART_BUFF_SIZE 4096      //100
#define U_SLEEP_TIME   100000


unsigned short  data_size;
unsigned char   tmpdata[4096] ;

void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}


void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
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

void Uart2GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO0的管脚复用关系为UART11_TX Set the pin reuse relationship of GPIO0 to UART2_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO1的管脚复用关系为UART12_RX Set the pin reuse relationship of GPIO1 to UART2_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
}

void Uart2Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart2 Falied Error No : %d\n", ret);
        return;
    }
}

static void UartTask(void)
{
    const char *data = "Hello OpenHarmony !!!\n";
    uint32_t count = 0;
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE/4] = {0};

    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();

    while (1) {
        // 通过UART1 发送数据 Send data through UART1
        //IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
        if (1 == send_to_3516)
        {
            send_to_3516 = 0;
            IoTUartWrite(HI_UART_IDX_1, (unsigned char*)g_buf_for_3516, 26+6);
            pause_copy_buf = 0;
        }
        //printf("data_size =  %d \n",data_size);
        // 通过UART1 接收数据 Receive data through UART1
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, 50);
        if (len > 0) {
            // 把接收到的数据打印出来 Print the received data
            //printf("Uart1 Read Data is: [ %d ] %s \r\n", count, uartReadBuff);
            //arDbp_U8_buf("rx: ", "\r\n",
            //               "%02X ",
            //               uartReadBuff, len);
            for(int i=0; i < len ; i++)
            {
                Car_GetPkt(uartReadBuff[i]); // 移植 每收到1字节数据都填入该函数，当抓取到有效的数据包就会回调进入 Cmd_RxUnpack(U8 *buf, U8 DLen) 函数处理
            }
        }
        
        usleep(U_SLEEP_TIME/10);
        count++;
    }
}

static void UartTask2(void)
{
    const char *data = "GOOD AFTERNOON !!!\n";
    uint32_t count = 0;

    // 对UART2的一些初始化 Some initialization of UART2
    Uart2GpioInit();
    // 对UART2参数的一些配置 Some configurations of UART2 parameters
    Uart2Config();
    /**
     * 设置设备参数
     * @param accStill    惯导-静止状态加速度阀值 单位dm/s?
     * @param stillToZero 惯导-静止归零速度(单位cm/s) 0:不归零 255:立即归零
     * @param moveToZero  惯导-动态归零速度(单位cm/s) 0:不归零
     * @param isCompassOn 1=需融合磁场 0=不融合磁场
     * @param barometerFilter 气压计的滤波等级[取值0-3],数值越大越平稳但实时性越差
     * @param reportHz 数据主动上报的传输帧率[取值0-250HZ], 0表示0.5HZ
     * @param gyroFilter    陀螺仪滤波系数[取值0-2],数值越大越平稳但实时性越差
     * @param accFilter     加速计滤波系数[取值0-4],数值越大越平稳但实时性越差
     * @param compassFilter 磁力计滤波系数[取值0-9],数值越大越平稳但实时性越差
     * @param Cmd_ReportTag 功能订阅标识
     */
    Cmd_12(5, 0, 0,  0, 2, 40, 1, 3, 5, 0x00A0); // 1.设置参数
    //Cmd_12(5, 0, 0,  0, 2, 0, 1, 3, 5, 0x0026); // 1.设置参数       
    /*
    //测试用的初始化
    00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 
    00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 
    00 ff 00 ff 49 ff 0b 05 00 00 00 02 00 01 03 05 00 26 12 52 4d
    //上位机例程初始化
    00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 
    00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 
    00 FF 00 FF 49 FF 0B 12 00 FF 00 04 1E 01 03 05 FF 0F 54 4D 
    */
    Cmd_03();//2.唤醒传感器
    /*
    00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 
    00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 FF 00 FF 49 FF 01 03 03 4D
    */
    Cmd_19();//3.开启数据主动上报
    //Cmd_13();// 惯导三维空间位置清零
    Cmd_05();// z轴角归零

    

    while (1) {
        //Cmd_11();// 获取1次订阅的功能数据
        // 通过UART2 接收数据 Receive data through UART1
        data_size = IoTUartRead(HI_UART_IDX_2, tmpdata, 100);  //4096
        if (data_size > 0) {
            // 把接收到的数据打印出来 Print the received data
            //printf("Uart2 Read Data is: [ %d ] %s \r\n", count, tmpdata);
            for(int i=0; i < data_size ; i++)
            {
                Cmd_GetPkt(tmpdata[i]); // 移植 每收到1字节数据都填入该函数，当抓取到有效的数据包就会回调进入 Cmd_RxUnpack(U8 *buf, U8 DLen) 函数处理
            }
        }
        usleep(U_SLEEP_TIME/10);
        count++;
    }
}
/*

*/
int UART2_Write(const unsigned char *buf, int Len)  //只针对IMU的uart2进行串口写操作
{
    //return IoTUartWrite(HI_UART_IDX_2, (unsigned char*)buf, strlen(buf)); //发送串口数据 
    return IoTUartWrite(HI_UART_IDX_2, (unsigned char*)buf, Len); //发送串口数据 
}

void UartExampleEntry(void)
{
    osThreadAttr_t attr1 , attr2;
    IoTWatchDogDisable();

    attr1.name = "UartTask1";
    attr1.attr_bits = 0U;
    attr1.cb_mem = NULL;
    attr1.cb_size = 0U;
    attr1.stack_mem = NULL;
    attr1.stack_size = 4*5 * 1024; // 任务栈大小*1024 stack size 5*1024
    attr1.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr1) == NULL) {
        printf("[UartTask] Failed to create UartTask!\n");
    }

    attr2.name = "UartTask2";
    attr2.attr_bits = 0U;
    attr2.cb_mem = NULL;
    attr2.cb_size = 0U;
    attr2.stack_mem = NULL;
    attr2.stack_size = 4*5 * 1024; // 任务栈大小*1024 stack size 5*1024
    attr2.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)UartTask2, NULL, &attr2) == NULL) {
        printf("[UartTask] Failed to create UartTask!\n");
    }
}

APP_FEATURE_INIT(UartExampleEntry);
