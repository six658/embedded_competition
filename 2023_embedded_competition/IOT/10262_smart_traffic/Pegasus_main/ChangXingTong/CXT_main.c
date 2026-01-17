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

#include "keyboard2.h"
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

// tcp接入允许控制(accept())
// 1--》开启对于线程  0--》关闭对于线程  如果全为0 ，则只进行主函数
int allow_1 = 1;    // 开启1号红绿灯路口
int allow_2 = 1;    // 2号
int allow_3 = 1;    // 3号
int allow_4 = 1;    // 4号
int allow_5 = 1;    // 5号红绿灯中央
int allow_send = 1; // tcp_send

//***
ssize_t retval = 0;
int backlog = 5;
int connfd = -1;
int connfd2 = -1;
int connfd3 = -1;
int connfd4 = -1;
int connfd5 = -1;

//设置线程接收标志用于tcp_send线程，这样就不需要在tcp_send线程中加入延时产生累计误差
int tcp_one_label=0;
int tcp_two_label=0;
int tcp_three_label=0;
int tcp_four_label=0;

// 设置线程标志
int thread_label = 0;

//
char request[128] = "1,0,0,0,0,0,0,0,0,";
char request2[128] = "2,0,0,0,0,0,0,0,0,";
char request3[128] = "3,0,0,0,0,0,0,0,0,";
char request4[128] = "4,0,0,0,0,0,0,0,0,";
char request5[128] = "5,0,0,0,0,0,0,0,0,0,0,0,0,0";

//自动调控功能相关参数
int auto_order=0;
int road1[5]={0};
int road2[5]={0};
int road3[5]={0};
int road4[5]={0};
int road5[5]={0};
int road6[5]={0};
int road7[5]={0};
int road8[5]={0};
char road1_lights_traffic_3[256] = "20,07,20,07,10,17,10,17,";
char road2_lights_traffic_4[256] = "20,07,20,07,10,17,10,17,";
char road3_lights_traffic_2[256] = "10,17,10,17,20,07,20,07,";
char road4_lights_traffic_3[256] = "10,17,10,17,20,07,20,07,";
char road5_lights_traffic_1[256] = "20,07,20,07,10,17,10,17,";
char road6_lights_traffic_2[256] = "20,07,20,07,10,17,10,17,";
char road7_lights_traffic_4[256] = "10,17,10,17,20,07,20,07,";
char road8_lights_traffic_1[256] = "10,17,10,17,20,07,20,07,";

//***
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



void tcp_send(char *arg)
{
    //此线程的等待时间取决于红绿灯更换时间----》1s

    
    printf("进入tcp_send\n");
    while (1)
    {
        char result[150] = {0};
        strcpy(result, "222");
        strcat(result, request);
        strcat(result, request2);
        strcat(result, request3);
        strcat(result, request4);
        printf("%s\r\n", result);
        IoTUartWrite(HI_UART_IDX_1, result, strlen(result));
        osDelay(100);
    }
    
}
//自动调控模式的相应算法
void auto_juge()
{
    if(road1[0]>=3 && road1[1]>=3 && road1_label==0)
    {
        road1_label=1;
        send(traffic_3,road1_lights_traffic_3, strlen(road1_lights_traffic_3), 0);
        road1[0]=0;
        road1[1]=0;
    }
    if(road2[0]>=3 && road2[1]>=3 && road2_label==0)
    {
        road2_label=1;
        send(traffic_4,road2_lights_traffic_4, strlen(road2_lights_traffic_4), 0);
        road2[0]=0;
        road2[1]=0;
    }
    if(road3[0]>=3 && road3[1]>=3 && road3_label==0)
    {
        road3_label=1;
        send(traffic_2,road3_lights_traffic_2, strlen(road3_lights_traffic_2), 0);
        road3[0]=0;
        road3[1]=0;
    }
    if(road4[0]>=3 && road4[1]>=3 && road4_label==0) 
    {
        road4_label=1;
        send(traffic_3,road4_lights_traffic_3, strlen(road4_lights_traffic_3), 0);    
        road4[0]=0;
        road4[1]=0;
    }
    if(road5[0]>=3 && road5[1]>=3 && road5_label==0)
    {
        road5_label=1;
        send(traffic_1,road5_lights_traffic_1, strlen(road5_lights_traffic_1), 0);
        road5[0]=0;
        road5[1]=0;
    }
    if(road6[0]>=3 && road6[1]>=3 && road6_label==0)
    {
        road6_label=1;
        send(traffic_2,road6_lights_traffic_2, strlen(road6_lights_traffic_2), 0);
        road6[0]=0;
        road6[1]=0;
    }
    if(road7[0]>=3 && road7[1]>=3 && road7_label==0)
    {
        road7_label=1;
        send(traffic_4,road7_lights_traffic_4, strlen(road7_lights_traffic_4), 0);
        road7[0]=0;
        road7[1]=0;
    }
    if(road8[0]>=3 && road8[1]>=3 && road8_label==0)
    {
        road8_label=1;
        send(traffic_1,road8_lights_traffic_1, strlen(road8_lights_traffic_1), 0);
        road8[0]=0;
        road8[1]=0;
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
        tcp_one_label=1;
        strcpy(request, tcp_one_message);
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
        tcp_two_label=1;
        strcpy(request2, tcp_two_message);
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
        tcp_three_label=1;
        strcpy(request3, tcp_three_message);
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
        tcp_four_label=1;
        strcpy(request4, tcp_four_message);
        printf("client4:recv request{%s} from client done!\r\n", request4);
    }

do_disconnect:
    sleep(DELAY_1S);
    close(traffic_4);
    sleep(DELAY_1S); // for debug
}

void tcp_recv_five(char *arg)
{

    //此线程的等待时间取决于红绿灯中央模块每发送一次的时间
    // traffic_flow的订阅
    while (1)
    {
        char message[128] = {0};
        retval = recvfrom(sockfd_udp, message, sizeof(message), 0, (struct sockaddr *)&clientAddr_udp, &clientAddrLen_udp);
        if (retval < 0)
        {
            printf("recvfrom failed, %ld!\r\n", retval);
        }
        //开启导航功能后，实时获取nav_label参数
        if(auto_label==1 && (message[21]-'0'==1)){
        printf("自动调控正在运行\n");
        road1[auto_order]=message[3]-'0';
        road2[auto_order]=message[5]-'0';
        road3[auto_order]=message[7]-'0';
        road4[auto_order]=message[9]-'0';
        road5[auto_order]=message[11]-'0';
        road6[auto_order]=message[13]-'0';
        road7[auto_order]=message[15]-'0';
        road8[auto_order]=message[17]-'0';
        auto_order+=1;
        if(auto_order==2)auto_order=0;
        auto_juge();
        }
        char get_label = message[19];
        if(get_label != ',')nav_label = get_label - '0';
        printf("client5 : recv message {%s} %ld done!  nav_label=%d\r\n", message, retval, nav_label);
        printf("peer info: ipaddr = %s, port = %hu\r\n", inet_ntoa(clientAddr_udp.sin_addr), ntohs(clientAddr_udp.sin_port));
        IoTUartWrite(HI_UART_IDX_1, message, strlen(message));

    }
}

osThreadId_t newThread_send(char *name, osThreadFunc_t func, char *arg)
{
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, STACK_SIZE * 3, osPriorityNormal, 0, 0};
    osThreadId_t tid_send = osThreadNew(func, (void *)arg, &attr);
    if (tid_send == NULL)
    {
        printf("[Thread Test] osThreadNew(%s) failed.\r\n", name);
    }
    else
    {
        printf("[Thread Test] osThreadNew(%s) success, thread id: %d.\r\n", name, tid_send);
    }
    return tid_send;
}

osThreadId_t newThread(char *name, osThreadFunc_t func, char *arg)
{
    osThreadAttr_t attr = {
        name, 0, NULL, 0, NULL, STACK_SIZE * 3, osPriorityNormal, 0, 0};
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
        name, 0, NULL, 0, NULL, STACK_SIZE * 3, osPriorityNormal, 0, 0};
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
        name, 0, NULL, 0, NULL, STACK_SIZE * 3, osPriorityNormal, 0, 0};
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
        name, 0, NULL, 0, NULL, STACK_SIZE * 3, osPriorityNormal, 0, 0};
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
    initoledi2c();
    coverpage();
    WifiDeviceConfig config = {0};

    // 准备AP的配置参数
    strcpy_s(config.ssid, WIFI_MAX_SSID_LEN, PARAM_HOTSPOT_SSID);
    strcpy_s(config.preSharedKey, WIFI_MAX_KEY_LEN, PARAM_HOTSPOT_PSK);
    config.securityType = PARAM_HOTSPOT_TYPE;

    osDelay(DELAY_TICKS_10);

    int netId = ConnectToHotspot(&config);

    // 开启tcp服务端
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

    retval = listen(sockfd, 10); // 开始监听
    if (retval < 0)
    {
        printf("listen failed!\r\n");
        goto do_cleanup;
    }
    printf("listen with %d backlog success!\r\n", 10);
    // tcp服务端开始监听

    // 开始定义udp服务端
    sockfd_udp = socket(AF_INET, SOCK_DGRAM, 0); // UDP socket
    retval = bind(sockfd_udp, (struct sockaddr *)&serverAddr, sizeof(serverAddr));
    if (retval < 0)
    {
        printf("bind failed, %ld!\r\n", retval);
        goto do_cleanup;
    }
    printf("bind to port %hu success!\r\n", 5678);

    // 接受客户端连接，成功会返回一个表示连接的 socket ， clientAddr 参数将会携带客户端主机和端口信息 ；失败返回 -1
    // 此后的 收、发 都在 表示连接的 socket 上进行；之后 sockfd 依然可以继续接受其他客户端的连接，
    //  UNIX系统上经典的并发模型是“每个连接一个进程”——创建子进程处理连接，父进程继续接受其他客户端的连接
    //  鸿蒙liteos-a内核之上，可以使用UNIX的“每个连接一个进程”的并发模型
    //     liteos-m内核之上，可以使用“每个连接一个线程”的并发模型

    // 1号红绿灯路口
    if (allow_1 == 1)
    {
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
            printf("traffic_1 == %d 第一个接入Pegasus主控\n", connfd);
        }
        else if (check_message[0] == '2')
        {
            traffic_2 = connfd;
            printf("traffic_2 == %d 第一个接入Pegasus主控\n", connfd);
        }
        else if (check_message[0] == '3')
        {
            traffic_3 = connfd;
            printf("traffic_3 == %d 第一个接入Pegasus主控\n", connfd);
        }
        else if (check_message[0] == '4')
        {
            traffic_4 = connfd;
            printf("traffic_4 == %d 第一个接入Pegasus主控\n", connfd);
        }
        else if (check_message[0] == '5')
        {
            traffic_5 = connfd;
            printf("traffic_5 == %d 第一个接入Pegasus主控\n", connfd);
        }
        memset(check_message, 0, sizeof(check_message));
    }
    // 2号红绿灯路口

    if (allow_2 == 1)
    {
        connfd2 = accept(sockfd, (struct sockaddr *)&clientAddr2, &clientAddrLen2);
        if (connfd2 < 0)
        {
            printf("accept failed, %d, %d\r\n", connfd2, errno);
            goto do_cleanup;
        }
        printf("accept success, connfd = %d!\r\n", connfd2);
        printf("client addr info: host = %s, port = %hu\r\n", inet_ntoa(clientAddr2.sin_addr), ntohs(clientAddr2.sin_port));
        char check_message[5] = "";
        retval = recv(connfd2, check_message, sizeof(check_message), 0);
        if (retval < 0)
        {
            printf("recv request failed, %ld!\r\n", retval);
        }

        // 判断接收确定路口编号
        if (check_message[0] == '1')
        {
            traffic_1 = connfd2;
            printf("traffic_1 == %d 第二个接入Pegasus主控\n", connfd2);
        }
        else if (check_message[0] == '2')
        {
            traffic_2 = connfd2;
            printf("traffic_2 == %d 第二个接入Pegasus主控\n", connfd2);
        }
        else if (check_message[0] == '3')
        {
            traffic_3 = connfd2;
            printf("traffic_3 == %d 第二个接入Pegasus主控\n", connfd2);
        }
        else if (check_message[0] == '4')
        {
            traffic_4 = connfd2;
            printf("traffic_4 == %d 第二个接入Pegasus主控\n", connfd2);
        }
        else if (check_message[0] == '5')
        {
            traffic_5 = connfd2;
            printf("traffic_5 == %d 第二个接入Pegasus主控\n", connfd2);
        }
        memset(check_message, 0, sizeof(check_message));
    }
    // 3号红绿灯路口
    if (allow_3 == 1)
    {
        connfd3 = accept(sockfd, (struct sockaddr *)&clientAddr3, &clientAddrLen3);
        if (connfd3 < 0)
        {
            printf("accept failed, %d, %d\r\n", connfd3, errno);
            goto do_cleanup;
        }
        printf("accept success, connfd = %d!\r\n", connfd3);
        printf("client addr info: host = %s, port = %hu\r\n", inet_ntoa(clientAddr3.sin_addr), ntohs(clientAddr3.sin_port));
        char check_message[5] = "";
        retval = recv(connfd3, check_message, sizeof(check_message), 0);
        if (retval < 0)
        {
            printf("recv request failed, %ld!\r\n", retval);
        }

        // 判断接收确定路口编号
        if (check_message[0] == '1')
        {
            traffic_1 = connfd3;
            printf("traffic_1 == %d 第三个接入Pegasus主控\n", connfd3);
        }
        else if (check_message[0] == '2')
        {
            traffic_2 = connfd3;
            printf("traffic_2 == %d 第三个接入Pegasus主控\n", connfd3);
        }
        else if (check_message[0] == '3')
        {
            traffic_3 = connfd3;
            printf("traffic_3 == %d 第三个接入Pegasus主控\n", connfd3);
        }
        else if (check_message[0] == '4')
        {
            traffic_4 = connfd3;
            printf("traffic_4 == %d 第三个接入Pegasus主控\n", connfd3);
        }
        else if (check_message[0] == '5')
        {
            traffic_5 = connfd3;
            printf("traffic_5 == %d 第三个接入Pegasus主控\n", connfd3);
        }
        memset(check_message, 0, sizeof(check_message));
    }
    // 4号红绿灯路口

    if (allow_4 == 1)
    {
        connfd4 = accept(sockfd, (struct sockaddr *)&clientAddr4, &clientAddrLen4);
        if (connfd4 < 0)
        {
            printf("accept failed, %d, %d\r\n", connfd4, errno);
            goto do_cleanup;
        }
        printf("accept success, connfd = %d!\r\n", connfd4);
        printf("client addr info: host = %s, port = %hu\r\n", inet_ntoa(clientAddr4.sin_addr), ntohs(clientAddr4.sin_port));

        char check_message[5] = "";
        retval = recv(connfd4, check_message, sizeof(check_message), 0);
        if (retval < 0)
        {
            printf("recv request failed, %ld!\r\n", retval);
        }

        // 判断接收确定路口编号
        if (check_message[0] == '1')
        {
            traffic_1 = connfd4;
            printf("traffic_1 == %d 第四个接入Pegasus主控\n", connfd4);
        }
        else if (check_message[0] == '2')
        {
            traffic_2 = connfd4;
            printf("traffic_2 == %d 第四个接入Pegasus主控\n", connfd4);
        }
        else if (check_message[0] == '3')
        {
            traffic_3 = connfd4;
            printf("traffic_3 == %d 第四个接入Pegasus主控\n", connfd4);
        }
        else if (check_message[0] == '4')
        {
            traffic_4 = connfd4;
            printf("traffic_4 == %d 第四个接入Pegasus主控\n", connfd4);
        }
        else if (check_message[0] == '5')
        {
            traffic_5 = connfd4;
            printf("traffic_5 == %d 第四个接入Pegasus主控\n", connfd4);
        }
        memset(check_message, 0, sizeof(check_message));
    }

    // 开启各个线程工作

    if (traffic_1 > 0)
    {
        osThreadId_t tid = newThread("tcp_recv_one", tcp_recv_one, "This is a test thread 1.");
        printf("开启1号红绿灯路口线程\n");
    }
    if (traffic_2 > 0)
    {
        osThreadId_t tid2 = newThread2("tcp_recv_two", tcp_recv_two, "This is a test thread 2.");
        printf("开启2号红绿灯路口线程\n");
    }
    if (traffic_3 > 0)
    {
        osThreadId_t tid3 = newThread3("tcp_recv_three", tcp_recv_three, "This is a test thread 3.");
        printf("开启3号红绿灯路口线程\n");
    }
    if (traffic_4 > 0)
    {
        osThreadId_t tid4 = newThread4("tcp_recv_four", tcp_recv_four, "This is a test thread 4.");
        printf("开启4号红绿灯路口线程\n");
    }

    char *message1 = "ACK";
    char *message2 = "ACK";
    char *message3 = "ACK";
    char *message4 = "ACK";
    char *message5 = "ACK";
    // 1号红绿灯路口确认
    if (allow_1 == 1)
    {
        retval = send(traffic_1, message1, strlen(message1), 0);
        if (retval <= 0)
        {
            printf("send response failed, %ld!\r\n", retval);
            goto do_disconnect_1;
        }
    }
    // 2号红绿灯路口确认
    if (allow_2 == 1)
    {
        retval = send(traffic_2, message2, strlen(message2), 0);
        if (retval <= 0)
        {
            printf("send response failed, %ld!\r\n", retval);
            goto do_disconnect_2;
        }
    }
    // 3号红绿灯路口确认
    if (allow_3 == 1)
    {
        retval = send(traffic_3, message3, strlen(message3), 0);
        if (retval <= 0)
        {
            printf("send response failed, %ld!\r\n", retval);
            goto do_disconnect_3;
        }
    }
    // 4号红绿灯路口确认
    if (allow_4 == 1)
    {
        retval = send(traffic_4, message4, strlen(message4), 0);
        if (retval <= 0)
        {
            printf("send response failed, %ld!\r\n", retval);
            goto do_disconnect_4;
        }
    }


    if (allow_5 > 0)
    {
        osThreadId_t tid5 = newThread5("tcp_recv_five", tcp_recv_five, "This is a test thread 5.");
        printf("开启5号红绿灯中央线程\n");
    }
    
    if (allow_send == 1)
    {
        osThreadId_t tid_send = newThread_send("tcp_send", tcp_send, "This is a test thread --->tcp_send.");
    }
    // main while loop
    while (1)
    {
        // 畅行通控制器控制函数由此进入
        wholefunc();
    }

do_disconnect_1:
    sleep(DELAY_1S);
    close(traffic_1);
    sleep(DELAY_1S); // for debug

do_disconnect_2:
    sleep(DELAY_1S);
    close(traffic_2);
    sleep(DELAY_1S); // for debug

do_disconnect_3:
    sleep(DELAY_1S);
    close(traffic_3);
    sleep(DELAY_1S); // for debug

do_disconnect_4:
    sleep(DELAY_1S);
    close(traffic_4);
    sleep(DELAY_1S); // for debug

do_cleanup:
    printf("do_cleanup...\r\n");
    close(sockfd);
    // NetDemoTest(PARAM_SERVER_PORT, PARAM_SERVER_ADDR);
}

static void NetDemoEntry(void)
{
    osThreadAttr_t attr;

    //下面用于矩阵键盘的引脚定义！！！
    IoTGpioInit(9);
    IoTGpioInit(11);
    IoTGpioInit(12);
    IoTGpioInit(5);
    IoTGpioInit(6);
    IoTGpioInit(8);
    IoTGpioInit(7);
    IoTGpioInit(2);

    IoTGpioSetDir(9, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(11, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(12, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(5, IOT_GPIO_DIR_IN);

    hi_io_set_pull(9, GPIO_HIGH);
    hi_io_set_pull(11, GPIO_HIGH);
    hi_io_set_pull(12, GPIO_HIGH);
    hi_io_set_pull(5, GPIO_HIGH);

    IoTGpioSetDir(6, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(8, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(7, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(2, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(6, 0);
    IoTGpioSetOutputVal(8, 0);
    IoTGpioSetOutputVal(7, 0);
    IoTGpioSetOutputVal(2, 0);

    attr.name = "NetDemoTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = STACK_SIZE * 2;
    attr.priority = osPriorityNormal;

    if (osThreadNew(NetDemoTask, NULL, &attr) == NULL)
    {
        printf("[NetDemoEntry] Falied to create NetDemoTask!\n");
    }
}

SYS_RUN(NetDemoEntry);
