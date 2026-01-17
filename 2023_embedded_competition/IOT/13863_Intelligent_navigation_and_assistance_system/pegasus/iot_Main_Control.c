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

#include<hi_task.h>
#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"

#define UART_BUFF_SIZE 100
#define U_SLEEP_TIME   100000

// extern void test(char *arr);

void Uart0GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_13);
    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_UART0_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_14);
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_UART0_RXD);
}
void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO6的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO5的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}
void Uart2GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO11的管脚复用关系为UART2_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO12的管脚复用关系为UART2_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
}

void Uart0Config(void)
{
    uint32_t ret;
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_0, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart0 Falied Error No : %d\n", ret);
        return;
    }
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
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
void Uart2Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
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

unsigned char Get_Cur_Buff()
{
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    const char *data = "AT+COLOR\r\n";
    IoTUartWrite(HI_UART_IDX_2, (unsigned char*)data, strlen(data));
    int len=IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE);
    if(len)return uartReadBuff;
    else return 0;
}




// 主函数
//     包含Uart1:书号RFID读取
//         Uart2:RGB获取

//         GPIO:电机1/2控制，








static void Task(void)
{
     
    const char *data1 = "AT\r\n";
    IoTUartWrite(HI_UART_IDX_2, (unsigned char*)data1, strlen(data1));
    const char *data = "AT+COLOR\r\n";
    uint32_t count = 0;
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    unsigned char uartReadBuff2[UART_BUFF_SIZE] = {0};
    int len2=0;

    // Uart0GpioInit();
    // Uart0Config();


    // 对UART2的一些初始化
    Uart1GpioInit();
    // 对UART2参数的一些配置
    Uart1Config();

    // 对UART2的一些初始化
    Uart2GpioInit();
    // 对UART2参数的一些配置
    Uart2Config();

    while (1) {
        // 清空字符串
        memset(uartReadBuff,0,sizeof(unsigned char)*UART_BUFF_SIZE);
        memset(uartReadBuff2,0,sizeof(unsigned char)*UART_BUFF_SIZE);
        // TCS230读取指令
        IoTUartWrite(HI_UART_IDX_2, (unsigned char*)data, strlen(data));


        // 通过UART1 接收数据 Receive data through UART1
        pwm_init();
        len = IoTUartRead(HI_UART_IDX_2,uartReadBuff,UART_BUFF_SIZE);
        len2= IoTUartRead(HI_UART_IDX_1,uartReadBuff2,UART_BUFF_SIZE);
        // printf("Run Uart!");
        if (len > 0) {//颜色获取部分及小车行驶部分
            Get_RGB(uartReadBuff);
            int R=Get_RGB_R();
            int G=Get_RGB_G();
            int B=Get_RGB_B();
            // 小车控制部分
            shortest_pass(R,G,B); 
        }
        if (len2 > 0) {//书号读取部分(借书) RFID读到后先调用set_BookNo
            set_BookNo(uartReadBuff2);
            int status=Borrowed(Get_BookNo());
            printf("Uartborrow:%d\n",status);
            
            IotPublishSample1(status);
            // printf("%d\n",Get_BookNo());
            // printf("%s",uartReadBuff2);
        }
        hi_sleep(150);//RGB单元需要延时至少150ms才能读出有效信息
    }
}




void Entry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 5 * 1024; // 任务栈大小*1024 stack size 5*1024
    attr.priority = osPriorityNormal+2;

    if (osThreadNew((osThreadFunc_t)Task, NULL, &attr) == NULL) {
        printf("[Task] Failed to create Task!\n");
    }
}

APP_FEATURE_INIT(Entry);
