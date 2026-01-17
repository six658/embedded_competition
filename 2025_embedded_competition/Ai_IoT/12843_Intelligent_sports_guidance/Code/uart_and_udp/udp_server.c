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

#include "lwip/netifapi.h"

#include <hi_io.h>
#include <hi_gpio.h>
#include <hi_task.h>
#include <hi_watchdog.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "udp_config.h"

#include <string.h>
#include <errno.h>
#include <stdlib.h>
#include <stdio.h>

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

#define U_SLEEP_TIME   20000
#define UART_BUFF_SIZE 100

#define INVAILD_SOCKET          (-1)
#define FREE_CPU_TIME_20MS      (20)
#define INVALID_VALUE           "202.202.202.202"

#define NATIVE_IP_ADDRESS       "172.20.10.6" // 用户查找本地IP后需要进行修改
#define IPHONE_IP_ADDRESS       "172.20.10.1"
#define WECHAT_MSG_LIGHT_ON     "_light_on"
#define WECHAT_MSG_LIGHT_OFF    "_light_off"
#define DEVICE_MSG_LIGHT_ON     "device_light_on"
#define DEVICE_MSG_LIGHT_OFF    "device_light_off"
#define WECHAT_MSG_UNLOAD_PAGE  "UnoladPage"
#define RECV_DATA_FLAG_OTHER    (2)
#define HOST_PORT               (5566)
#define DEVICE_PORT             (6655)

#define UDP_RECV_LEN (255)

struct sockaddr_in serAddr = {0};
struct sockaddr_in remoteAddr = {0};
int sServer_ex = 0;

typedef void (*FnMsgCallBack)(hi_gpio_value val);

typedef struct FunctionCallback {
    hi_bool stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack msgCallBack;
} FunctionCallback;
FunctionCallback g_gfnCallback;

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
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}

void DeviceConfigInit(hi_gpio_value val)
{
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO);
    hi_gpio_set_dir(HI_GPIO_IDX_9, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(HI_GPIO_IDX_9, val);
}

int  DeviceMsgCallback(FnMsgCallBack msgCallBack)
{
    g_gfnCallback.msgCallBack = msgCallBack;
    return 0;
}

void WeChatControlDeviceMsg(hi_gpio_value val)
{
    DeviceConfigInit(val);
}

int UdpTransportInit(struct sockaddr_in *serAddr, struct sockaddr_in *remoteAddr)
{
    int sServer = socket(AF_INET, SOCK_DGRAM, 0);
    if (sServer == INVAILD_SOCKET) {
        return -1; // 直接返回错误
    }
    // 本地主机ip和端口号
    (*serAddr).sin_family = AF_INET;
    (*serAddr).sin_port = htons(HOST_PORT);
    (*serAddr).sin_addr.s_addr = inet_addr(NATIVE_IP_ADDRESS);
	printf("sServer:%d\r\n", sServer);
    hi_sleep(100);
    if (bind(sServer, (struct sockaddr*)serAddr, sizeof(*serAddr)) == -1) {
        printf("bind socket failed\r\n");
        close(sServer);
    }
    // 对方ip和端口号
    (*remoteAddr).sin_family = AF_INET;
    (*remoteAddr).sin_port = htons(DEVICE_PORT);
    (*remoteAddr).sin_addr.s_addr = inet_addr(IPHONE_IP_ADDRESS);

    return sServer;
}

void* UartAndUdp1()
{
    static int recvDataFlag = -1;
    char *sendData = NULL;
    int addrLen = sizeof(remoteAddr);
    
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};

    while (1) {
        char recvData[UDP_RECV_LEN] = {0};
        /* 255长度 */
        int recvLen = recvfrom(sServer_ex, recvData, UDP_RECV_LEN, 0, (struct sockaddr*)(&remoteAddr), (socklen_t*)(&addrLen));
        if (recvLen) {
            if (strstr(inet_ntoa((remoteAddr).sin_addr), INVALID_VALUE) == NULL) {
                printf("A connection was received:%s\r\n", inet_ntoa((remoteAddr).sin_addr));
                printf("Received data:%s\r\n", recvData);

                IoTUartWrite(HI_UART_IDX_1, (unsigned char*)recvData, strlen(recvData));
            }
        }
        sendData = "RS";
        sendto(sServer_ex, sendData, strlen(sendData), 0, (struct sockaddr*)(&remoteAddr), addrLen);
        hi_sleep(FREE_CPU_TIME_20MS);
    }
    close(sServer_ex);
    return NULL;
}

void* UartAndUdp2()
{
    static int recvDataFlag = -1;
    char *sendData = NULL;
    int addrLen = sizeof(remoteAddr);
    char recvData[UDP_RECV_LEN] = {0};

    uint32_t len = 0;

    while (1) {
        unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
        // printf("What's this data: %d\n", len);
        if (len > 0) {
            printf("Uart Read Data is: %s \r\n", uartReadBuff);
            sendto(sServer_ex, uartReadBuff, len, 0, (struct sockaddr*)(&remoteAddr), addrLen);
        }
        usleep(U_SLEEP_TIME);
    }
    return NULL;
}

#define UDP_TASK_STACKSIZE  0x1000
#define UDP_TASK_PRIOR 27

static void UartAndUdp(void)
{
    osThreadAttr_t attr1;
    osThreadAttr_t attr2;
    IoTWatchDogDisable();
#ifdef CONFIG_WIFI_AP_MODULE
    if (hi_wifi_start_softap() != 0) {
        printf("open softap failure\n");
        return;
    }
    printf("open softap ok\n");
#elif defined(CONFIG_WIFI_STA_MODULE)
    /* start wifi sta module */
    WifiStaModule();
#endif

    int sServer = 0;
    sServer = UdpTransportInit(&serAddr, &remoteAddr);
    sServer_ex = sServer;

    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    Uart1Config();

    attr1.name = "uart_and_udp_1";
    attr1.attr_bits = 0U;
    attr1.cb_mem = NULL;
    attr1.cb_size = 0U;
    attr1.stack_mem = NULL;
    attr1.stack_size = UDP_TASK_STACKSIZE + 5*1024;
    attr1.priority = UDP_TASK_PRIOR - 1;

    if (osThreadNew((osThreadFunc_t)UartAndUdp1, NULL, &attr1) == NULL) {
        printf("Falied to create 1!\n");
    }

    attr2.name = "uart_and_udp_2";
    attr2.attr_bits = 0U;
    attr2.cb_mem = NULL;
    attr2.cb_size = 0U;
    attr2.stack_mem = NULL;
    attr2.stack_size = UDP_TASK_STACKSIZE + 5*1024; // 任务栈大小*1024 stack size 5*1024
    attr2.priority = UDP_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)UartAndUdp2, NULL, &attr2) == NULL) {
        printf("Falied to create 2!!\n");
    }
}

SYS_RUN(UartAndUdp);