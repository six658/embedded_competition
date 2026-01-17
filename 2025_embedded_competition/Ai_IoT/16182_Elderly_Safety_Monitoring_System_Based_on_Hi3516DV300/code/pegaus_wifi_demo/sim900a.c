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

#include "hi_types.h"
#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "sim900a.h"
#include "app_demo_mq2.h"
#include "app_demo_aht20.h"
#include "hi_io.h"
#include "hi_gpio.h"

uint32_t len = 0;
char uartReadBuff[UART_BUFF_SIZE] = {0};
uint8_t ef[2] = {0x10,0x0D};
// const char *data = "ATD19555714106;\r\n";
// const char *data = "ATD15137989196;\r\n";
//拨打电话
const char* tel ="ATD19561378542;\r\n";//拨打电话
// const char* tel ="ATD15137989196;\r\n";//拨打电话
//发送短信
const char* volte ="AT+CAVIMS=1\r\n";//使能 VoLTE
const char* Mode ="AT+CMGF=1\r\n";//短信模式
const char* GSM ="AT+CSCS=\"GSM\"\r\n";//GSM模式
const char* Gettel ="AT+CSCA?\r\n";//获取短信中心号码
const char* Modex ="AT+CSMP=17,167,0,241\r\n";//配置模式 240：显示在终端 241：正常短信
const char* Pho ="AT+CMGS=\"ATD19561378542\"\r\n";//目标号码
// const char* Pho ="AT+CMGS=\"ATD15137989196\"\r\n";//目标号码
const char* Mess ="HELP ME!!!\r\n";//短信内容
uint8_t ctrl_z_command[] = {0x1A};



char sim_call(void)
{
    memset(uartReadBuff, 0, sizeof(uartReadBuff));
    IoTUartWrite(HI_UART_IDX_1, (unsigned char *)volte, strlen(volte));
    hi_udelay(100000);
    
    memset(uartReadBuff, 0, sizeof(uartReadBuff));
    IoTUartWrite(HI_UART_IDX_1, (unsigned char *)tel, strlen(tel));
    hi_udelay(100000);
    if (strcmp(uartReadBuff, "OK")){
        return 1;
    }
        
}
char sim_send_message(void)
{
    memset(uartReadBuff, 0, sizeof(uartReadBuff));
    IoTUartWrite(HI_UART_IDX_1, (unsigned char *)Mode, strlen(Mode));
    hi_udelay(100000);
     if (strcmp(uartReadBuff, "OK")){
        IoTUartWrite(HI_UART_IDX_1,"Mode\r\n", strlen("Mode\r\n"));
        return 1;
     }

    memset(uartReadBuff, 0, sizeof(uartReadBuff));
    IoTUartWrite(HI_UART_IDX_1, (unsigned char *)GSM, strlen(GSM));
    hi_udelay(100000);
     if (strcmp(uartReadBuff, "OK")){
        IoTUartWrite(HI_UART_IDX_1,"GSM\r\n", strlen("GSM\r\n"));
        return 2;
     }
         

    memset(uartReadBuff, 0, sizeof(uartReadBuff));
    IoTUartWrite(HI_UART_IDX_1, (unsigned char *)Gettel, strlen(Gettel));
    hi_udelay(100000);
     if (strcmp(uartReadBuff, "OK")){
        IoTUartWrite(HI_UART_IDX_1,"Gettel\r\n", strlen("Gettel\r\n"));
        return 3;
     }

    memset(uartReadBuff, 0, sizeof(uartReadBuff));
    IoTUartWrite(HI_UART_IDX_1, (unsigned char *)Modex, strlen(Modex));
    hi_udelay(100000);
     if (strcmp(uartReadBuff, "OK")){
        IoTUartWrite(HI_UART_IDX_1,"Modex\r\n", strlen("Modex\r\n"));
         return 4;
     }

    memset(uartReadBuff, 0, sizeof(uartReadBuff));
    IoTUartWrite(HI_UART_IDX_1, (unsigned char *)Pho, strlen(Pho));
    hi_udelay(100000);
     if (strcmp(uartReadBuff, "OK")){
        IoTUartWrite(HI_UART_IDX_1,"Pho\r\n", strlen("Pho\r\n"));
         return 5;
     }

    memset(uartReadBuff, 0, sizeof(uartReadBuff));
    IoTUartWrite(HI_UART_IDX_1, (unsigned char *)Mess, strlen(Mess));
    hi_udelay(100000);
     if (strcmp(uartReadBuff, "OK")){
        IoTUartWrite(HI_UART_IDX_1,"Mess\r\n", strlen("Mess\r\n"));
        return 5;
     }

    // 发送Ctrl+Z命令,完成短信发送
    IoTUartWrite(HI_UART_IDX_1, ctrl_z_command, strlen(ctrl_z_command));
    hi_udelay(100000);
    hi_udelay(100000);
    hi_udelay(100000);
}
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
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS)
    {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return; 
    }
}
void beep_init(void)
{
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(HI_IO_NAME_GPIO_9, HI_IO_PULL_UP);                   // 设置GPIO上拉
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO);                   // 设置IO为GPIO功能
    hi_gpio_set_dir(HI_IO_NAME_GPIO_9, HI_GPIO_DIR_OUT);                // 设置GPIO为输出模式
    hi_gpio_set_ouput_val(HI_IO_NAME_GPIO_9,1);
}

uint32_t Status_posture = 0;//姿态标志位
void UartTask(void)
{
    unsigned char ReadBuff[UART_BUFF_SIZE] = {0};
    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    Uart1Config();
    
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    uint32_t len2 = 0;
    uint32_t ret ;
    while (1)
    {
        beep_init();//BEEP初始化
        memset(ReadBuff, 0, sizeof(ReadBuff));
        len2 = IoTUartRead(HI_UART_IDX_1,ReadBuff,16);
        hi_udelay(100000);
        if(strstr(ReadBuff,"down") != NULL){
            //IoTUartWrite(HI_UART_IDX_1,"down\r\n", strlen("down\r\n"));
            memset(ReadBuff, 0, sizeof(ReadBuff));
            //IoTUartWrite(HI_UART_IDX_1,"hello\r\n", strlen("hello\r\n"));
            ret = sim_call();
            Status_posture = 1;
            hi_gpio_set_ouput_val(HI_IO_NAME_GPIO_9,0);//蜂鸣器报警
            hi_udelay(1000000);
            memset(ReadBuff, 0, sizeof(ReadBuff));
            if(ret != 1){
                IoTUartWrite(HI_UART_IDX_1,"call failed\r\n", strlen("call failed\r\n"));
            }
            memset(ReadBuff, 0, sizeof(ReadBuff));
        }else{
            Status_posture = 0;
            hi_gpio_set_ouput_val(HI_IO_NAME_GPIO_9,1);//蜂鸣器关闭
            IoTUartWrite(HI_UART_IDX_1,"hello\r\n", strlen("hello\r\n"));
            memset(ReadBuff, 0, sizeof(ReadBuff));
        }
        memset(ReadBuff, 0, sizeof(ReadBuff));
        usleep(U_SLEEP_TIME);
    }
}

uint8_t sim900a_chr2hex(uint8_t chr)
{
    if (chr >= '0' && chr <= '9')
        return chr - '0';
    if (chr >= 'A' && chr <= 'F')
        return (chr - 'A' + 10);
    if (chr >= 'a' && chr <= 'f')
        return (chr - 'a' + 10);
    return 0;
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
    attr.priority = 27;

    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr) == NULL)
    {
        printf("[UartTask] Failed to create UartTask!\n");
    }
}

APP_FEATURE_INIT(UartExampleEntry);
