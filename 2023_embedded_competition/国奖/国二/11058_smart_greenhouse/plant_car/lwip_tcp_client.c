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
#include "lwip/sockets.h"
#include "net_demo.h"

int sockfd;
ssize_t retval;
int connfd;

void wifi_init(const char* host, unsigned short port)
{
    sockfd = socket(AF_INET, SOCK_STREAM, 0); // TCP socket

    struct sockaddr_in serverAddr = {0};
    serverAddr.sin_family = AF_INET;  // AF_INET表示IPv4协议
    serverAddr.sin_port = htons(port);  // 端口号，从主机字节序转为网络字节序
    if (inet_pton(AF_INET, host, &serverAddr.sin_addr) <= 0) {  // 将主机IP地址从“点分十进制”字符串 转化为 标准格式（32位整数）
        printf("inet_pton failed!\r\n");
        lwip_close(sockfd);
    }

    // 尝试和目标主机建立连接，连接成功会返回0 ，失败返回 -1
    if (connect(sockfd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0) {
        printf("connect failed!\r\n");
        lwip_close(sockfd);
    }
    printf("connect to server %s success!\r\n", host);
}

uint16_t tcp_receive(unsigned char* g_request)
{
    // 后续 收、发 都在 表示连接的 socket 上进行；
    retval = recv(connfd, g_request, sizeof(g_request), 0);
    if (retval < 0) {
        printf("recv g_request failed, %ld!\r\n", retval);
        sleep(1);
        lwip_close(connfd);
        sleep(1); // for debug
        lwip_close(sockfd);
    }
    printf("recv g_request{%d} from client done!\r\n", *g_request);
    return retval;
}
uint16_t tcp_send(unsigned char* g_request)
{
    retval = send(connfd, g_request, strlen(g_request), 0);
    if (retval <= 0) {
        printf("send response failed, %ld!\r\n", retval);
        sleep(1);
        lwip_close(connfd);
        sleep(1); // for debug
        lwip_close(sockfd);
    }
    printf("send response{%d} to client done!\r\n",*g_request);
    return retval;
}
