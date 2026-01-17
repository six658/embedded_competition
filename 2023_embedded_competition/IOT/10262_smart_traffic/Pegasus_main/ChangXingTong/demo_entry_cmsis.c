/*
 * Copyright (C) 2021 HiHope Open Source Organization .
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
 *
 * limitations under the License.
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "net_demo.h"
#include "net_params.h"
#include "wifi_connecter.h"

#include "wifi_hotspot.h"
#include "lwip/netifapi.h"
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

#include "wifi_device.h"
#include "lwip/api_shell.h"

#define UART_BUFF_SIZE 100
#define U_SLEEP_TIME 100000
#define STACK_SIZE (1024 * 4)
#define DELAY_TICKS_10 (10)
#define DELAY_TICKS_100 (100)
#define AP_SSID "P_Hi3861"
#define AP_SKEY "123456789"
#define IDX_0 0
#define IDX_1 1
#define IDX_2 2
#define IDX_3 3
#define IDX_4 4
#define IDX_5 5
#define DELAY_TICKS_10 (10)
#define DELAY_TICKS_100 (100)
#define COUNTER (60)
#define CH_NUM (7)
#define DELAY_1S (1)

//***
ssize_t retval = 0;
int backlog = 128;
int connfd = -1;
int connfd2 = -1;
int connfd3 = -1;
int connfd4 = -1;
int connfd5 = -1;

int traffic_1 = -1;
int traffic_2 = -1;
int traffic_3 = -1;
int traffic_4 = -1;
int traffic_5 = -1;

struct sockaddr_in clientAddr = {0};
socklen_t clientAddrLen = sizeof(clientAddr);
struct sockaddr_in clientAddr2 = {0};
socklen_t clientAddrLen2 = sizeof(clientAddr2);
struct sockaddr_in clientAddr3 = {0};
socklen_t clientAddrLen3 = sizeof(clientAddr3);
struct sockaddr_in clientAddr4 = {0};
socklen_t clientAddrLen4 = sizeof(clientAddr4);
struct sockaddr_in clientAddr5 = {0};
socklen_t clientAddrLen5 = sizeof(clientAddr5);
struct sockaddr_in serverAddr = {0};
//***
int sockfd = 0;

//
char request[128] = "";
char request2[128] = "";
char request3[128] = "";
char request4[128] = "";
char request5[128] = "";
static volatile int g_hotspotStarted = 0;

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
    // D0->RX  D1->TX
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

// tcp thread start
void tcp_recv_one(char *arg)
{
    char tcp_one_message[128] = "";
    static int count = 0;
    printf("%s\r\n", arg);
    osThreadId_t tid = osThreadGetId();
    printf("[Thread Test] threadTest osThreadGetId, thread id:%p\r\n", tid);
    while (1)
    {
        memset(tcp_one_message, 0, sizeof(tcp_one_message));
        retval = recv(traffic_1, tcp_one_message, sizeof(tcp_one_message), 0);
        if (retval < 0)
        {
            printf("recv request failed, %ld!\r\n", retval);
            goto do_disconnect;
        }
        strcpy(request, tcp_one_message);
        /*
        char result[25] =" ";
        strcpy(result,"222");
        strcat(result,request);
        IoTUartWrite(HI_UART_IDX_1, result , sizeof(result));
        */
        printf("client1:recv request{%s} from client done!\r\n", request);
    }

do_disconnect:
    sleep(DELAY_1S);
    close(traffic_1);
}

void tcp_recv_two(char *arg)
{
    char tcp_two_message[128] = "";
    static int count = 0;
    printf("%s\r\n", arg);
    osThreadId_t tid2 = osThreadGetId();
    printf("[Thread Test] threadTest osThreadGetId, thread id:%p\r\n", tid2);
    while (1)
    {
        memset(tcp_two_message, 0, sizeof(tcp_two_message));
        retval = recv(traffic_2, tcp_two_message, sizeof(tcp_two_message), 0);
        if (retval < 0)
        {
            printf("recv request failed, %ld!\r\n", retval);
            goto do_disconnect;
        }
        strcpy(request2, tcp_two_message);
        /*
        char result[35] =" ";
        strcpy(result,"222");
        strcat(result,request2);
        IoTUartWrite(HI_UART_IDX_1, result , sizeof(result));
        */
        printf("client2:recv request{%s} from client done!\r\n", request2);
    }

do_disconnect:
    sleep(DELAY_1S);
    close(traffic_2);
    sleep(DELAY_1S); // for debug
}

void tcp_recv_three(char *arg)
{
    char tcp_three_message[128] = "";
    static int count = 0;
    printf("%s\r\n", arg);
    osThreadId_t tid3 = osThreadGetId();
    printf("[Thread Test] threadTest osThreadGetId, thread id:%p\r\n", tid3);
    while (1)
    {
        memset(tcp_three_message, 0, sizeof(tcp_three_message));
        retval = recv(traffic_3, tcp_three_message, sizeof(tcp_three_message), 0);
        if (retval < 0)
        {
            printf("recv request failed, %ld!\r\n", retval);
            goto do_disconnect;
        }
        strcpy(request3, tcp_three_message);
        /*
        char result[35] =" ";
        strcpy(result,"222");
        strcat(result,request3);
        IoTUartWrite(HI_UART_IDX_1, result , sizeof(result));
        */
        printf("client3:recv request{%s} from client done!\r\n", request3);
    }

do_disconnect:
    sleep(DELAY_1S);
    close(traffic_3);
    sleep(DELAY_1S); // for debug
}

void tcp_recv_four(char *arg)
{
    char tcp_four_message[128] = "";
    static int count = 0;
    printf("%s\r\n", arg);
    osThreadId_t tid4 = osThreadGetId();
    printf("[Thread Test] threadTest osThreadGetId, thread id:%p\r\n", tid4);
    while (1)
    {
        memset(tcp_four_message, 0, sizeof(tcp_four_message));
        retval = recv(traffic_4, tcp_four_message, sizeof(tcp_four_message), 0);
        if (retval < 0)
        {
            printf("recv request failed, %ld!\r\n", retval);
            goto do_disconnect;
        }
        strcpy(request4, tcp_four_message);
        /*
        char result[] =" ";

        strcpy(result,"222");
        strcat(result,request4);
        IoTUartWrite(HI_UART_IDX_1, result , sizeof(result));
        */
        printf("client4:recv request{%s} from client done!\r\n", request4);
    }

do_disconnect:
    sleep(DELAY_1S);
    close(traffic_4);
    sleep(DELAY_1S); // for debug
}

void tcp_recv_five(char *arg)
{
    static int count = 0;
    printf("%s\r\n", arg);
    osThreadId_t tid5 = osThreadGetId();
    printf("[Thread Test] threadTest osThreadGetId, thread id:%p\r\n", tid5);
    while (1)
    {

        memset(request5, 0, sizeof(request5));
        retval = recv(traffic_5, request5, sizeof(request5), 0);
        if (retval < 0)
        {
            printf("recv request failed, %ld!\r\n", retval);
            goto do_disconnect;
        }
        IoTUartWrite(HI_UART_IDX_1, request5, sizeof(request5));
        printf("client5:recv request{%s} from client done!\r\n", request5);
    }

do_disconnect:
    sleep(DELAY_1S);
    close(traffic_5);
}

osThreadId_t newThread(char *name, osThreadFunc_t func, char *arg)
{
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, STACK_SIZE * 4, osPriorityNormal, 0, 0};
    osThreadId_t tid = osThreadNew(func, (void *)arg, &attr);
    if (tid == NULL)
    {
        printf("[Thread Test] osThreadNew(%s) failed.\r\n", name);
    }
    else
    {
        printf("[Thread Test] osThreadNew(%s) success, thread id: %d.\r\n", name, tid);
    }
    return tid;
}

osThreadId_t newThread2(char *name, osThreadFunc_t func, char *arg)
{
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, STACK_SIZE * 4, osPriorityNormal, 0, 0};
    osThreadId_t tid2 = osThreadNew(func, (void *)arg, &attr);
    if (tid2 == NULL)
    {
        printf("[Thread Test] osThreadNew(%s) failed.\r\n", name);
    }
    else
    {
        printf("[Thread Test] osThreadNew(%s) success, thread id: %d.\r\n", name, tid2);
    }
    return tid2;
}

osThreadId_t newThread3(char *name, osThreadFunc_t func, char *arg)
{
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, STACK_SIZE * 4, osPriorityNormal, 0, 0};
    osThreadId_t tid3 = osThreadNew(func, (void *)arg, &attr);
    if (tid3 == NULL)
    {
        printf("[Thread Test] osThreadNew(%s) failed.\r\n", name);
    }
    else
    {
        printf("[Thread Test] osThreadNew(%s) success, thread id: %d.\r\n", name, tid3);
    }
    return tid3;
}

osThreadId_t newThread4(char *name, osThreadFunc_t func, char *arg)
{
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, STACK_SIZE * 4, osPriorityNormal, 0, 0};
    osThreadId_t tid4 = osThreadNew(func, (void *)arg, &attr);
    if (tid4 == NULL)
    {
        printf("[Thread Test] osThreadNew(%s) failed.\r\n", name);
    }
    else
    {
        printf("[Thread Test] osThreadNew(%s) success, thread id: %d.\r\n", name, tid4);
    }
    return tid4;
}

osThreadId_t newThread5(char *name, osThreadFunc_t func, char *arg)
{
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, STACK_SIZE * 4, osPriorityNormal, 0, 0};
    osThreadId_t tid5 = osThreadNew(func, (void *)arg, &attr);
    if (tid5 == NULL)
    {
        printf("[Thread Test] osThreadNew(%s) failed.\r\n", name);
    }
    else
    {
        printf("[Thread Test] osThreadNew(%s) success, thread id: %d.\r\n", name, tid5);
    }
    return tid5;
}

static void NetDemoTask(void)
{
    Uart1GpioInit();
    Uart1Config();

    WifiDeviceConfig config = {0};

    // 准备AP的配置参数
    // strcpy(config.ssid, PARAM_HOTSPOT_SSID);
    // strcpy(config.preSharedKey, PARAM_HOTSPOT_PSK);
    strcpy_s(config.ssid, WIFI_MAX_SSID_LEN, PARAM_HOTSPOT_SSID);
    strcpy_s(config.preSharedKey, WIFI_MAX_KEY_LEN, PARAM_HOTSPOT_PSK);
    config.securityType = PARAM_HOTSPOT_TYPE;

    osDelay(DELAY_TICKS_10);

    int netId = ConnectToHotspot(&config);

    sockfd = socket(AF_INET, SOCK_STREAM, 0); // TCP socket
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(5678);              // 端口号，从主机字节序转为网络字节序
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY); // 允许任意主机接入， 0.0.0.0

    retval = bind(sockfd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)); // 绑定端口
    if (retval < 0)
    {
        printf("bind failed, %ld!\r\n", retval);
        goto do_cleanup;
    }
    printf("bind to port %hu success!\r\n", 5678);

    retval = listen(sockfd, backlog); // 开始监听
    if (retval < 0)
    {
        printf("listen failed!\r\n");
        goto do_cleanup;
    }
    printf("listen with %d backlog success!\r\n", backlog);

    // 接受客户端连接，成功会返回一个表示连接的 socket ， clientAddr 参数将会携带客户端主机和端口信息 ；失败返回 -1
    // 此后的 收、发 都在 表示连接的 socket 上进行；之后 sockfd 依然可以继续接受其他客户端的连接，
    //  UNIX系统上经典的并发模型是“每个连接一个进程”——创建子进程处理连接，父进程继续接受其他客户端的连接
    //  鸿蒙liteos-a内核之上，可以使用UNIX的“每个连接一个进程”的并发模型
    //     liteos-m内核之上，可以使用“每个连接一个线程”的并发模型

    // 1号红绿灯路口
    connfd = accept(sockfd, (struct sockaddr *)&clientAddr, &clientAddrLen);
    if (connfd < 0)
    {
        printf("accept failed, %d, %d\r\n", connfd, errno);
        goto do_cleanup;
    }
    printf("accept success, connfd = %d!\r\n", connfd);
    printf("client addr info: host = %s, port = %hu\r\n", inet_ntoa(clientAddr.sin_addr), ntohs(clientAddr.sin_port));

    char check_message[5] = "";
    retval = recv(connfd, check_message, sizeof(check_message), 0);
    if (retval < 0)
    {
        printf("recv request failed, %ld!\r\n", retval);
    }

    // 判断接收确定路口编号
    if (check_message[0] == '1')
    {
        traffic_1 = connfd;
    }
    else if (check_message[0] == '2')
    {
        traffic_2 = connfd;
    }
    else if (check_message[0] == '3')
    {
        traffic_3 = connfd;
    }
    else if (check_message[0] == '4')
    {
        traffic_4 = connfd;
    }
    else if (check_message[0] == '5')
    {
        traffic_5 = connfd;
    }
    printf("%s=connfd\r\n",check_message);
    memset(check_message, 0, sizeof(check_message));
    
    // 2号红绿灯路口
    connfd2 = accept(sockfd, (struct sockaddr *)&clientAddr2, &clientAddrLen2);
    if (connfd2 < 0)
    {
        printf("accept failed, %d, %d\r\n", connfd2, errno);
        goto do_cleanup;
    }
    printf("accept success, connfd = %d!\r\n", connfd2);
    printf("client addr info: host = %s, port = %hu\r\n", inet_ntoa(clientAddr2.sin_addr), ntohs(clientAddr2.sin_port));

    retval = recv(connfd2, check_message, sizeof(check_message), 0);
    if (retval < 0)
    {
        printf("recv request failed, %ld!\r\n", retval);
    }

    // 判断接收确定路口编号
    if (check_message[0] == '1')
    {
        traffic_1 = connfd2;
    }
    else if (check_message[0] == '2')
    {
        traffic_2 = connfd2;
    }
    else if (check_message[0] == '3')
    {
        traffic_3 = connfd2;
    }
    else if (check_message[0] == '4')
    {
        traffic_4 = connfd2;
    }
        else if (check_message[0] == '5')
    {
        traffic_5 = connfd2;
    }
    printf("%s=connfd2\r\n",check_message);
    memset(check_message, 0, sizeof(check_message));

    // 3号红绿灯路口
    connfd3 = accept(sockfd, (struct sockaddr *)&clientAddr3, &clientAddrLen3);
    if (connfd3 < 0)
    {
        printf("accept failed, %d, %d\r\n", connfd3, errno);
        goto do_cleanup;
    }
    printf("accept success, connfd = %d!\r\n", connfd3);
    printf("client addr info: host = %s, port = %hu\r\n", inet_ntoa(clientAddr3.sin_addr), ntohs(clientAddr3.sin_port));

    retval = recv(connfd3, check_message, sizeof(check_message), 0);
    if (retval < 0)
    {
        printf("recv request failed, %ld!\r\n", retval);
    }

    // 判断接收确定路口编号
    if (check_message[0] == '1')
    {
        traffic_1 = connfd3;
    }
    else if (check_message[0] == '2')
    {
        traffic_2 = connfd3;
    }
    else if (check_message[0] == '3')
    {
        traffic_3 = connfd3;
    }
    else if (check_message[0] == '4')
    {
        traffic_4 = connfd3;
    }
        else if (check_message[0] == '5')
    {
        traffic_5 = connfd3;
    }
    printf("%s=connfd3\r\n",check_message);
    memset(check_message, 0, sizeof(check_message));

    // 4号红绿灯路口
    connfd4 = accept(sockfd, (struct sockaddr *)&clientAddr4, &clientAddrLen4);
    if (connfd4 < 0)
    {
        printf("accept failed, %d, %d\r\n", connfd4, errno);
        goto do_cleanup;
    }
    printf("accept success, connfd = %d!\r\n", connfd4);
    printf("client addr info: host = %s, port = %hu\r\n", inet_ntoa(clientAddr4.sin_addr), ntohs(clientAddr4.sin_port));

    retval = recv(connfd4, check_message, sizeof(check_message), 0);
    if (retval < 0)
    {
        printf("recv request failed, %ld!\r\n", retval);
    }

    // 判断接收确定路口编号
    if (check_message[0] == '1')
    {
        traffic_1 = connfd4;
    }
    else if (check_message[0] == '2')
    {
        traffic_2 = connfd4;
    }
    else if (check_message[0] == '3')
    {
        traffic_3 = connfd4;
    }
    else if (check_message[0] == '4')
    {
        traffic_4 = connfd4;
    }
    else if (check_message[0] == '5')
    {
        traffic_5 = connfd4;
    }
    printf("%s=connfd4\r\n",check_message);
    memset(check_message, 0, sizeof(check_message));
    // 5号红绿灯中央
    /*
    connfd5 = accept(sockfd, (struct sockaddr *)&clientAddr5, &clientAddrLen5);
    if (connfd5 < 0)
    {
        printf("accept failed, %d, %d\r\n", connfd5, errno);
        goto do_cleanup;
    }
    printf("accept success, connfd = %d!\r\n", connfd5);
    printf("client addr info: host = %s, port = %hu\r\n", inet_ntoa(clientAddr5.sin_addr), ntohs(clientAddr5.sin_port));

    retval = recv(connfd5, check_message, sizeof(check_message), 0);
    if (retval < 0)
    {
        printf("recv request failed, %ld!\r\n", retval);
    }

    // 判断接收确定路口编号
    if (check_message[0] == '1')
    {
        traffic_1 = connfd5;
    }
    else if (check_message[0] == '2')
    {
        traffic_2 = connfd5;
    }
    else if (check_message[0] == '3')
    {
        traffic_3 = connfd5;
    }
    else if (check_message[0] == '4')
    {
        traffic_4 = connfd5;
    }
    else if (check_message[0] == '5')
    {
        traffic_5 = connfd5;
    }
    printf("%s=connfd5\r\n",check_message);
    memset(check_message, 0, sizeof(check_message));
*/

    //开启各个线程工作

    osThreadId_t tid = newThread("tcp_recv_one", tcp_recv_one, "This is a test thread 1.");
    osThreadId_t tid2 = newThread2("tcp_recv_two", tcp_recv_two, "This is a test thread 2.");
    osThreadId_t tid3 = newThread3("tcp_recv_three", tcp_recv_three, "This is a test thread 3.");
    osThreadId_t tid4 = newThread4("tcp_recv_four", tcp_recv_four, "This is a test thread 4.");
    //osThreadId_t tid5 = newThread5("tcp_recv_five", tcp_recv_five, "This is a test thread 5.");

    char *message1 = "ACK";
    char *message2 = "ACK";
    char *message3 = "ACK";
    char *message4 = "ACK";
    char *message5 = "ACK";
    //1号红绿灯路口确认
    retval = send(connfd, message1, strlen(message1), 0);
    if (retval <= 0)
    {
        printf("send response failed, %ld!\r\n", retval);
        goto do_disconnect_1;
    }
    //2号红绿灯路口确认
    retval = send(connfd2, message2, strlen(message2), 0);
    if (retval <= 0)
    {
        printf("send response failed, %ld!\r\n", retval);
        goto do_disconnect_2;
    }
    //3号红绿灯路口确认
       retval = send(connfd3, message3, strlen(message3), 0);
       if (retval <= 0)
       {
           printf("send response failed, %ld!\r\n", retval);
           goto do_disconnect_3;
       }
    //4号红绿灯路口确认
       retval = send(connfd4, message4, strlen(message4), 0);
       if (retval <= 0)
       {
           printf("send response failed, %ld!\r\n", retval);
           goto do_disconnect_4;
       }
   
    //5号红绿灯中央确认
    /*
     retval = send(connfd5, message5, strlen(message5), 0);
     if (retval <= 0)
     {
         printf("send response failed, %ld!\r\n", retval);
         goto do_disconnect_3;
     }
     */

    // main while loop
    while (1)
    {

        char result[150] = "";
        strcpy(result, "222");
        strcat(result, request);
        strcat(result, request2);
        strcat(result, request3);
        strcat(result, request4);
        printf("%s\r\n",result);
        IoTUartWrite(HI_UART_IDX_1, result , sizeof(result));
        osDelay(20);

    }

do_disconnect_1:
    sleep(DELAY_1S);
    close(connfd);
    sleep(DELAY_1S); // for debug

do_disconnect_2:
    sleep(DELAY_1S);
    close(connfd2);
    sleep(DELAY_1S); // for debug

do_disconnect_3:
    sleep(DELAY_1S);
    close(connfd3);
    sleep(DELAY_1S); // for debug

do_disconnect_4:
    sleep(DELAY_1S);
    close(connfd4);
    sleep(DELAY_1S); // for debug

do_cleanup:
    printf("do_cleanup...\r\n");
    close(sockfd);
    // NetDemoTest(PARAM_SERVER_PORT, PARAM_SERVER_ADDR);
}

static void NetDemoEntry(void)
{
    osThreadAttr_t attr;

    attr.name = "NetDemoTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = STACK_SIZE;
    attr.priority = osPriorityNormal;

    if (osThreadNew(NetDemoTask, NULL, &attr) == NULL)
    {
        printf("[NetDemoEntry] Falied to create NetDemoTask!\n");
    }
}

SYS_RUN(NetDemoEntry);
