#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <netdb.h>
#include <stdint.h>

#include "cmsis_os2.h"
#include "ohos_init.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"
#include "lwip/sockets.h"

#include "sta_mode.h"
#include "uart2.h"
#include "uart_control.h"
#include "mymain0.h"



#define UDP_PROT 50003

int ispee = 0;
int flagepee = 0;
// 在sock_fd 进行监听，在 new_fd 接收新的链接
int sock_fd;
struct sockaddr_in send_addr;
socklen_t addr_length;

void UDPClientTask(void)
{
    char sendBuf[1024];
    memset(sendBuf, 0, sizeof(sendBuf));

    // 创建socket
    if ((sock_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == -1)
    {
        perror("create socket failed!\r\n");
        exit(1);
    }

    // 初始化预连接的服务端地址
    memset(&send_addr, 0, sizeof(send_addr));
    send_addr.sin_family = AF_INET;
    send_addr.sin_port = htons(UDP_PROT);
    send_addr.sin_addr.s_addr = inet_addr("192.168.10.1");
    addr_length = sizeof(send_addr);

    while (1)
    {
        if (startudp == 1)
        {   
            osStatus_t mutex1_status;
            mutex1_status = osMutexAcquire(mutex1, osWaitForever);
            if (mutex1_status == osOK)
            {   
                if(flagepee != 0)
                {
                    // 将高度、纬度和经度合并在一起
                    printf("udpispee:%d\n",ispee);
                    sprintf(sendBuf, "Slave1:high:%.2f lat:%.4f lon:%.4f Hr:%u Spo2:%u ispee:%d flagepee:%d ", g_height, latitude, longitude, dis_hr, dis_spo2, ispee, flagepee);
                    // 发送数据到远程服务端
                    int send_result = sendto(sock_fd, sendBuf, strlen(sendBuf), 0, (struct sockaddr *)&send_addr, addr_length);

                    if (send_result > 0)
                    {
                        printf("发送数据成功flagepee:%d!\n",flagepee);
                        printf("data:%s\n", sendBuf);
                        printf("长度为：%d\n",strlen(sendBuf));
                    }
                    else
                    {
                        printf("发送数据失败！\n");
                    }
                    osMutexRelease(mutex1);
                }
                else{
                    // 将高度、纬度和经度合并在一起
                    printf("udpispee:%d\n",ispee);
                    sprintf(sendBuf, "Slave1:high:%.2f lat:%.4f lon:%.4f Hr:%u Spo2:%u ispee:%d ", g_height, latitude, longitude, dis_hr, dis_spo2, ispee);
                    // 发送数据到远程服务端
                    int send_result = sendto(sock_fd, sendBuf, strlen(sendBuf), 0, (struct sockaddr *)&send_addr, addr_length);

                    if (send_result > 0)
                    {
                        printf("发送数据成功flagepee:%d!\n",flagepee);
                        printf("data:%s\n", sendBuf);
                        printf("长度为：%d\n",strlen(sendBuf));
                    }
                    else
                    {
                        printf("发送数据失败！\n");
                    }
                    osMutexRelease(mutex1);
                }
            }
            else
            {
                printf("获取锁失败！！\n");
            }
        }
        else
        {
            printf("请连接WiFi\n");
        }

        // 线程休眠一段时间
        usleep(4000000); // 休眠40秒
    }

    // 关闭socket连接
    close(sock_fd);
}
