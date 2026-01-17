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
#include <netdb.h>
#include <string.h>
#include <stdlib.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "wifi_device.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"

#include "lwip/sockets.h"
#include "wifi_connect.h"

//uart2
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"

#define TASK_STACK_SIZE (1024 * 10)
#define TASK_DELAY_10S 10
#define CONFIG_WIFI_SSID            "iQOO"                            // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD             "123456789"                            // 要连接的WiFi 热点密码
#define CONFIG_SERVER_IP            "183.230.40.33"                     // 要连接的服务器IP
#define CONFIG_SERVER_PORT          80                               // 要连接的服务器端口

static const char *send_data = "Hello! I'm BearPi-HM_Nano UDP Client!\r\n";

#include "hi_stdlib.h"
#include "lwip/sockets.h"
#include "lwip/netdb.h"
#include <hi_task.h>
#include "max30102_task.h"


int assistant_client;//作为全局变量，存放连接服务器后的socket号
void link_service(void)
{
    // // 在sock_fd 进行监听，在 new_fd 接收新的链接
    // int sock_fd;
    // 服务器的地址信息
    struct sockaddr_in send_addr;
    socklen_t addr_length = sizeof(send_addr);
    char recvBuf[1024];
    printf("hello socket test\r\n");
    struct sockaddr_in addr = {0};
    int s, r;
    char recv_buf[64];
    addr.sin_family = AF_INET;
    addr.sin_port = PP_HTONS(5000);
    addr.sin_addr.s_addr = inet_addr("192.168.165.111");
    s = socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) {
        return 1;
    }
    printf("... allocated socket\r\n");
    if (( assistant_client= connect(s, (struct sockaddr*)&addr, sizeof(addr)) ) != 0) {
        printf("... socket connect failed errno=%d", errno);
        lwip_close(s);
        return 1;
    }
    printf("... connected\r\n");

    if (lwip_write(assistant_client, "process2:12345", strlen("process2:12345")) < 0) {//发送用户名
        lwip_close(s);
        return 1;
    }
    printf("... socket send success\r\n");
    //lwip_close(s);   //不能使用这个，会直接断开服务器的连接
    // lwip_close(assistant_client);
}


//usrt2有关函数
void Uart2GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO11的管脚复用关系为UART2_TX Set the pin reuse relationship of GPIO0 to UART2_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO12的管脚复用关系为UART2_RX Set the pin reuse relationship of GPIO12 to UART2_ RX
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

static void UDPClientTask(void)
{
    //usart2有关的变量
    const char *data = "Hello OpenHarmony !!!\n";
    uint32_t len = 0;
    unsigned char uartReadBuff[100] = {0};
    int client;//存放连接服务器的sock号

    printf("tianqi test11\r\n");
    IoTWatchDogDisable();

    // 对UART1的一些初始化 Some initialization of UART1
    Uart2GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart2Config();
    // 连接Wifi
    WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);

    link_service();//连接服务器
    OledDemo();//创建max30102任务

    while (1)
    {
        // printf("tianqi test\r\n");
        len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, 100);
        if (len > 0) {
            // 把接收到的数据打印出来 Print the received data
            printf("Uart Read Data is:%s ,len is:%d\r\n",uartReadBuff,len);
            if(strncmp(uartReadBuff,"qiuzhu",6)==0){
                if (lwip_write(assistant_client, "qiuzhu", strlen("qiuzhu")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if(strncmp(uartReadBuff,"get weather",11)==0){
                if (lwip_write(assistant_client, "get weather", strlen("get weather")) < 0) {
                    printf("... socket send failed\r\n");
                }
                printf("... socket send finish\r\n");
            }
            else if (strcmp(uartReadBuff,"music")==0){
                if (lwip_write(assistant_client, "play", strlen("play")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strncmp(uartReadBuff,"music tinzhi",12)==0){
                if (lwip_write(assistant_client, "tingzhi", strlen("tingzhi")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strncmp(uartReadBuff,"luzhi",5)==0){
                if (lwip_write(assistant_client, "voice control luzhi", strlen("voice control luzhi")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strncmp(uartReadBuff,"cha",3)==0){
                if (lwip_write(assistant_client, "voice chaxun", strlen("voice chaxun")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strncmp(uartReadBuff,"previous",8)==0){
                if (lwip_write(assistant_client, "previous voice", strlen("previous voice")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strcmp(uartReadBuff,"next")==0){
                if (lwip_write(assistant_client, "next voice", strlen("next voice")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strncmp(uartReadBuff,"now",3)==0){
                if (lwip_write(assistant_client, "now voice", strlen("now voice")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strncmp(uartReadBuff,"forcast",6)==0){
                if (lwip_write(assistant_client, "weather forcast", strlen("weather forcast")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strncmp(uartReadBuff,"qu yao",6)==0){
                if (lwip_write(assistant_client, "qu yao", strlen("qu yao")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strncmp(uartReadBuff,"next yao",8)==0){
                if (lwip_write(assistant_client, "next yao", strlen("next yao")) < 0) {
                    printf("... socket send failed\r\n");
                }
            }
            else if (strncmp(uartReadBuff,"cheliang",8)==0){
                max30102_measurement();
            }            
            (void)memset_s(uartReadBuff, sizeof(uartReadBuff), 0, sizeof(uartReadBuff));
            len = 0;
        }
        hi_sleep(100);
    }
    
}

static void UDPClientDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "UDPClientTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024 * 10;
    attr.priority = 25;

    if (osThreadNew(UDPClientTask, NULL, &attr) == NULL) {
        printf("[UDPClientDemo] Failed to create UDPClientTask!\n");
    }
    else printf("[UDPClientDemo] hello process\n");//process增加的代码
}

// APP_FEATURE_INIT(UDPClientDemo);
SYS_RUN(UDPClientDemo);
