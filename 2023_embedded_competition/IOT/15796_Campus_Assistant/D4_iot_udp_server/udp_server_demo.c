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
#include <string.h>

#include "cmsis_os2.h"
#include "ohos_init.h"

#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "lwip/sockets.h"
#include "wifi_connect.h"

#define TASK_STACK_SIZE (1024 * 10)
#define TASK_DELAY_2S 2
#define CONFIG_WIFI_SSID "Maob_UDP"    // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD "1234567890"  // 要连接的WiFi 热点密码
#define CONFIG_CLIENT_PORT 8888      // 要连接的服务器端口
#define TCP_BACKLOG 10

char recvbuf[512];
char Callbuff[100];

extern int send_time;
extern unsigned char ledflag;
extern unsigned char temp;  	    
extern unsigned char humi;
extern int illum;

static void UDPServerTask(void)
{
    // 在sock_fd 进行监听，在 new_fd 接收新的链接
    int sock_fd, new_fd;

    // 服务端地址信息
    struct sockaddr_in server_sock;

    // 客户端地址信息
    struct sockaddr_in client_sock, *cli_addr;
    int sin_size;

    // 连接Wifi
    WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);

    // 创建socket
    if ((sock_fd = socket(AF_INET, SOCK_DGRAM, 0)) == -1) {
        perror("socket is error\r\n");
        return;
    }

    bzero(&server_sock, sizeof(server_sock));
    server_sock.sin_family = AF_INET;
    server_sock.sin_addr.s_addr = htonl(INADDR_ANY);
    server_sock.sin_port = htons(CONFIG_CLIENT_PORT);

    // 调用bind函数绑定socket和地址
    if (bind(sock_fd, (struct sockaddr *)&server_sock, sizeof(struct sockaddr)) == -1) {
        return;
    }

    // 调用accept函数从队列中
    while (1) {
        sin_size = sizeof(struct sockaddr_in);

        // 处理目标
        ssize_t ret;

        while (1) {
            memset_s(recvbuf, sizeof(recvbuf), 0, sizeof(recvbuf));
            if ((ret = recvfrom(sock_fd, recvbuf,sizeof(recvbuf),0,(struct sockaddr *)&client_sock, (socklen_t *)&sin_size)) == -1) {
                printf("recv error \r\n");
            }
            if (strcmp(recvbuf, "update") == 0){
                send_time = 100;
            }
            printf("recv :%s\r\n", recvbuf);
            sprintf(Callbuff,"Temp:%d\r\nHumi:%d%%\r\nIllu:%dLx",temp,humi,illum);
            if ((ret = sendto(sock_fd, Callbuff, strlen(Callbuff) + 1, 0,(struct sockaddr *)&client_sock,sizeof(client_sock))) == -1) {
                perror("send : ");
            }
        }
        close(new_fd);
    }
}

static void UDPServerDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "UDPServerTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASK_STACK_SIZE;
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)UDPServerTask, NULL, &attr) == NULL) {
        printf("[UDPServerDemo] Failed to create UDPServerTask!\n");
    }
}

APP_FEATURE_INIT(UDPServerDemo);
