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

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include "lwip/sockets.h"
#include "net_demo.h"
// custome
#include "uart_ex.h"
#include "lwip_tcp_ex_server.h"
#include "app_demo_iot.h"
#include "robot_sg90_ex.h"

#define MAX_LEN 128
char g_request[MAX_LEN] = "Hello,I am Server";
char g_send[MAX_LEN] = "";
int epoch;
int Tcprobotstatus = -1;
int TcpRobot5 = -1;
int TcpRobot6 = -1;
int TcpRobot7 = -1;
int TcpRobot9 = -1;
int TcpRobot10 = -1;
int TcpRobot8= -1;
int TcpRobot11 = -1;
void TcpServerTest(unsigned short port)
{
    int backlog = 1;
    int sockfd = socket(AF_INET, SOCK_STREAM, 0); // TCP socket

    struct sockaddr_in clientAddr = {0};
    socklen_t clientAddrLen = sizeof(clientAddr);
    struct sockaddr_in serverAddr = {0};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);  // 端口号，从主机字节序转为网络字节序
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY); // 允许任意主机接入， 0.0.0.0

    ssize_t retval = bind(sockfd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)); // 绑定端口
    if (retval < 0) {
        printf("bind failed, %ld!\r\n", retval);
        printf("do_cleanup...\r\n");
        lwip_close(sockfd);
    }
    printf("bind to port success!\r\n");

    retval = listen(sockfd, backlog); // 开始监听
    if (retval < 0) {
        printf("listen failed!\r\n");
        printf("do_cleanup...\r\n");
        lwip_close(sockfd);
    }
    printf("listen with %d backlog success!\r\n", backlog);


    // 接受客户端连接，成功会返回一个表示连接的 socket ， clientAddr 参数将会携带客户端主机和端口信息 ；失败返回 -1
    // 此后的 收、发 都在 表示连接的 socket 上进行；之后 sockfd 依然可以继续接受其他客户端的连接，
    //  UNIX系统上经典的并发模型是“每个连接一个进程”——创建子进程处理连接，父进程继续接受其他客户端的连接
    //  鸿蒙liteos-a内核之上，可以使用UNIX的“每个连接一个进程”的并发模型
    //     liteos-m内核之上，可以使用“每个连接一个线程”的并发模型
    int tankDataArray[30]; // 假设数组大小为12
    while (1)
    {
        int connfd = accept(sockfd, (struct sockaddr *)&clientAddr, &clientAddrLen);
        if (connfd < 0) {
            // printf("accept failed, %d, %d\r\n", connfd, errno);
            printf("do_cleanup...\r\n");
            lwip_close (sockfd);
            break;
        }
        printf("accept success, connfd = %d!\r\n", connfd);
        printf("client addr info: host = %s, port = %d\r\n", inet_ntoa(clientAddr.sin_addr), ntohs(clientAddr.sin_port));

        // 后续收发都在表示连接的socket上进行；
        while (1)
        {
            epoch++;
            retval = recv(connfd, g_request, sizeof(g_request), 0); // 接收客户端发来的数据
            if (retval < 0) {
                printf("recv g_request failed, %ld!\r\n", retval);
                sleep(1);
                lwip_close(connfd);
                sleep(1); // for debug
                lwip_close(sockfd);
                break;
            }
            printf("\n g_request[0] is: %c\n", g_request[0]);
            // 通过上位机下放指令来控制机器人机械臂启动和停止  这些机械臂的运动,均是建立在机器人启动的基础上的。
            if (g_request[0] == '0')
            {
                Tcprobotstatus = 0;
                robotstatus = Tcprobotstatus;
            }
            else {
                Tcprobotstatus = robotstatus;
            }
            
            if (g_request[0] == '1' && g_request[1] != '0' && g_request[1] != '1') // 这里需要避免后面的机械臂控制冲突
            {
                Tcprobotstatus = 1;
                robotstatus = Tcprobotstatus;
            }
            else {
                Tcprobotstatus = robotstatus;
            }
            // 通过上位机下放指令来调节机器人的机械臂
            if (g_request[0] == '6')
            {
                // 6号机械臂运动
                TcpRobot6 = 1;
            }
            if (g_request[0] == '7')
            {
                // 7号机械臂运动
                TcpRobot7 = 1;
            }
            if (g_request[0] == '9')
            {
                // 9号机械臂运动
                TcpRobot9= 1;
            }
            if (g_request[0] == '1' && g_request[1] == '0')
            {
                // 10号机械臂运动
                TcpRobot10 = 1;
            }
            if (g_request[0] == '8')
            {
                // 8号机械臂运动
                TcpRobot8 = 1;
            }
            if (g_request[0] == '1' && g_request[1] == '1')
            {
                // 11号机械臂运动
                TcpRobot11 = 1;
            }
            printf("recv g_request{%s} from client done!\r\n", g_request);
            // 设置数组元素的值(接收检测信息)
            tankDataArray[0] = (int)tankflag;
            // tankDataArray[0].tankControlflag = 'B';
            tankDataArray[1] = x_min/256;
            tankDataArray[2] = x_min%256;

            tankDataArray[3] = y_min/256;
            tankDataArray[4] = y_min%256;

            tankDataArray[5] = x_max/256;
            tankDataArray[6] = x_max%256;

            tankDataArray[7] = y_max/256;
            tankDataArray[8] = y_max%256;

            tankDataArray[9] = (int)uart_status;

            tankDataArray[10] = record/256;
            tankDataArray[11] = record%256;

            tankDataArray[12] = goodAppleCount/256;
            tankDataArray[13] = goodAppleCount%256;

            tankDataArray[14] = badAppleCount/256;
            tankDataArray[15] = badAppleCount%256;

            tankDataArray[16] = Tcprobotstatus;

            tankDataArray[17] = huangAppleBigCount/256;
            tankDataArray[18] = huangAppleBigCount%256;

            tankDataArray[19] = huangAppleSmallCount/256;
            tankDataArray[20] = huangAppleSmallCount%256;

            tankDataArray[21] = hongAppleBigCount/256;
            tankDataArray[22] = hongAppleBigCount%256;


            tankDataArray[23] = hongAppleSmallCount/256;
            tankDataArray[24] = hongAppleSmallCount%256;

            tankDataArray[25] = guoAppleBigCount/256;
            tankDataArray[26] = guoAppleBigCount%256;

            tankDataArray[27] = guoAppleSmallCount/256;
            tankDataArray[28] = guoAppleSmallCount%256;

            

             
            // 发送数据
            retval = send(connfd, &(tankDataArray[0]), sizeof(tankDataArray), 0);
            if (retval <= 0) {
                printf("send response failed, %ld!\r\n", retval);
                sleep(1);
                lwip_close(connfd);
                sleep(1); // for debug
                lwip_close(sockfd);
                break;
            }
            printf("send response{%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d} to client done!===%d ===\r\n", 
                    tankDataArray[0], 
                    tankDataArray[1]*256+tankDataArray[2], tankDataArray[3]*256+tankDataArray[4], 
                    tankDataArray[5]*256+tankDataArray[6], tankDataArray[7]*256+tankDataArray[8], 
                    tankDataArray[9],                      tankDataArray[10]*256+tankDataArray[11],
                    tankDataArray[12]*256+tankDataArray[13], tankDataArray[14]*256+tankDataArray[15],
                    tankDataArray[16],
                    tankDataArray[17]*256+tankDataArray[18], tankDataArray[19]*256+tankDataArray[20],
                    tankDataArray[21]*256+tankDataArray[22], tankDataArray[23]*256+tankDataArray[24],
                    tankDataArray[25]*256+tankDataArray[26], tankDataArray[27]*256+tankDataArray[28],
                    epoch);
        }
    }
}
void NetDemoTest(unsigned short port, const char* host)
{
    (void) host;
    printf("TcpServerTest start\r\n");
    printf("I will listen on \r\n");
    TcpServerTest(port);
    printf("TcpServerTest done!\r\n");
}
