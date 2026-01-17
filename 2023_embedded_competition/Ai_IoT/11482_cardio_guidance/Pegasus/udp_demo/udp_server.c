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

#include "wifi_softap.h"
#include "hi_uart.h"
#include "iot_uart.h"

#define INVAILD_SOCKET (-1)
#define FREE_CPU_TIME_20MS (20)
#define INVALID_VALUE "202.202.202.202"

#define NATIVE_IP_ADDRESS_HOT "192.168.5.1" // 用户查找本地IP后需要进行修改
#define NATIVE_IP_ADDRESS_WIFI "192.168.43.3"

#define WECHAT_MSG_LIGHT_ON "_light_on"
#define WECHAT_MSG_LIGHT_OFF "_light_off"
#define DEVICE_MSG_LIGHT_ON "device_light_on"
#define DEVICE_MSG_LIGHT_OFF "device_light_off"
#define WECHAT_MSG_UNLOAD_PAGE "UnoladPage"
#define RECV_DATA_FLAG_OTHER (2)
#define HOST_PORT (5566)
#define DEVICE_PORT (6655)

#define UDP_RECV_LEN (255)

int link_mode = 0;

typedef void (*FnMsgCallBack)(hi_gpio_value val);

typedef struct FunctionCallback
{
    hi_bool stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack msgCallBack;
} FunctionCallback;
FunctionCallback g_gfnCallback;

void DeviceConfigInit(hi_gpio_value val)
{
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO);
    hi_gpio_set_dir(HI_GPIO_IDX_9, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(HI_GPIO_IDX_9, val);
}

int DeviceMsgCallback(FnMsgCallBack msgCallBack)
{
    g_gfnCallback.msgCallBack = msgCallBack;
    return 0;
}

void WeChatControlDeviceMsg(hi_gpio_value val)
{
    DeviceConfigInit(val);
}

int UdpTransportInit(struct sockaddr_in serAddr, struct sockaddr_in remoteAddr)
{
    int sServer = socket(AF_INET, SOCK_DGRAM, 0);
    if (sServer == INVAILD_SOCKET)
    {
        printf("create server socket failed\r\n");
        close(sServer);
    }
    // 本地主机ip和端口号
    serAddr.sin_family = AF_INET;
    serAddr.sin_port = htons(HOST_PORT);
    // if (link_mode)
    // {
    //     printf("%s \n", NATIVE_IP_ADDRESS_HOT);
    //     serAddr.sin_addr.s_addr = inet_addr(NATIVE_IP_ADDRESS_HOT);
    // }
    // else
    // {
    printf("%s \n", NATIVE_IP_ADDRESS_WIFI);

    serAddr.sin_addr.s_addr = inet_addr(NATIVE_IP_ADDRESS_WIFI);
    // }
    while (bind(sServer, (struct sockaddr *)&serAddr, sizeof(serAddr)) == -1)
    {
        printf("bind socket failed\r\n");
        close(sServer);
    }
    // 对方ip和端口号
    remoteAddr.sin_family = AF_INET;
    remoteAddr.sin_port = htons(DEVICE_PORT);
    serAddr.sin_addr.s_addr = htons(INADDR_ANY);

    return sServer;
}

typedef struct SendData
{
    unsigned char start_flag;
    unsigned char mode;
    unsigned char type;
} SendData;

typedef struct ReceiveData
{
    unsigned char start_flag;
    unsigned char count;
} ReceiveData;

#define UART_BUFF_SIZE 10

typedef struct sendWechatData
{
    float temp;
    float humi;
    float count;
} sendWechatData;

float humi, temp;
struct sockaddr_in serAddr = {0};
struct sockaddr_in remoteAddr = {0};
int sServer = 0;
int addrLen = 0;
int is_udp_setup = 0;
SendData data;
sendWechatData sendwechatdata;
int len = 0;
int no_receive_count = 120;

void *UdpServerDemo(const char *param)
{

    static int recvDataFlag = -1;
    char *sendData = NULL;

    (char *)(param);
    printf(" This Pegasus udp server demo\r\n");
    sServer = UdpTransportInit(serAddr, remoteAddr);

    addrLen = sizeof(remoteAddr);
    char recvData[UDP_RECV_LEN] = {0};

    is_udp_setup = 1;

    while (1)
    {
        /* 255长度 */
        int recvLen = recvfrom(sServer, recvData, UDP_RECV_LEN, 0, (struct sockaddr *)&remoteAddr, (socklen_t *)&addrLen);
        if (recvLen)
        {
            printf("Received data:%s\r\n", recvData);

            char *temp_pointer = strstr(recvData, "\"mode\":");

            if (temp_pointer != NULL)
            {
                data.mode = temp_pointer[7] - '0';
                char *temp_pointer_2 = strstr(temp_pointer, "\"type\":");
                printf("type: %s", temp_pointer_2);
                if (temp_pointer_2 != NULL)
                {
                    data.type = temp_pointer_2[7] - '0';
                }
            }
            IoTGpioSetOutputVal(9, 0);
            no_receive_count = 0;
        }
        hi_sleep(FREE_CPU_TIME_20MS);
    }
    close(sServer);
    return NULL;
}

int serial_no_receive = 0;

void *UdpSendDemo(const char *param)
{
    data.start_flag = '!';
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};

    while (1)
    {
        no_receive_count++;
        if (no_receive_count >= 3)
        {
            IoTGpioSetOutputVal(9, 1);
            data.mode = 0;
            data.type = 0;
        }
        serial_no_receive++;
        // 通过UART1 发送数据 Send data through UART1
        IoTUartWrite(HI_UART_IDX_1, (unsigned char *)(&data), sizeof(SendData));
        printf("%d %d\r\n", data.mode, data.type);
        printf("write serial data \n\r");

        if (is_udp_setup)
        {
            SHT20_ReadData(&temp, &humi);
            printf("%f  %f \n", temp, humi);
            sendwechatdata.temp = temp;
            sendwechatdata.humi = humi;
            sendwechatdata.count = (float)uartReadBuff[1];
            if (serial_no_receive >= 3)
            {
                sendwechatdata.count = 0;
            }
            sendto(sServer, (void *)(&sendwechatdata), sizeof(sendwechatdata), 0, (struct sockaddr *)&remoteAddr, addrLen);
            printf("send data");
        }

        // 通过UART1 接收数据 Receive data through UART1
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0)
        {
            printf("!!!!!!!!!!!!!!!!!!!!!!! \n");
        }
        if (len > 0 && uartReadBuff[0] == '!')
        {
            serial_no_receive = 0;
            // 把接收到的数据打印出来 Print the received data
            printf("Uart Read Data is: %x \r\n", uartReadBuff[1]);
        }

        hi_sleep(600);
    }
}

#define UDP_TASK_STACKSIZE 0x1000
#define UDP_TASK_PRIOR 27
#define UDP_TASK_NAME "UDP_demo"

void UDPTransport(int mode)
{
    osThreadAttr_t attr;
#ifdef CONFIG_WIFI_AP_MODULE
    if (HiWifiStartSoftap() != 0)
    {
        printf("open softap failure\n");
        return;
    }
    printf("open softap ok\n");
#elif defined(CONFIG_WIFI_STA_MODULE)
    /* start wifi sta module */
    // WifiStaModule();
#endif
    link_mode = mode;

    attr.name = "udp demo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = UDP_TASK_STACKSIZE;
    attr.priority = UDP_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)UdpServerDemo, NULL, &attr) == NULL)
    {
        printf("[UDP] Failed to create udp demo!\n");
    }

    attr.name = "udp send demo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = UDP_TASK_STACKSIZE;
    attr.priority = 29;

    if (osThreadNew((osThreadFunc_t)UdpSendDemo, NULL, &attr) == NULL)
    {
        printf("[UDP] Failed to create udp send demo!\n");
    }
}

// SYS_RUN(UDPTransport);