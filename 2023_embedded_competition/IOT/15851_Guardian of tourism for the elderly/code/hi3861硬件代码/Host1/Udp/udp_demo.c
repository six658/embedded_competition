#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <netdb.h>

#include "hi_uart.h"

#include "cmsis_os2.h"
#include "ohos_init.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"
#include "lwip/sockets.h"
#include "configwifi.h"

#define UDP_PROT 50003
#define gps_msg "{\"services\":[{\"service_id\":\"GPS\",\"properties\":{\"Name\":\"%s\",\"Longitude\":\"%s\",\"Latitude\":\"%s\",\"Height\":\"%s\",\"Hr\":\"%s\",\"Spo2\":\"%s\"}}]}"

int sock_fd;
struct sockaddr_in server_addr, client_addr;
socklen_t addr_length;
char user[10];
char name1[50] = "suxiaoge";
char name2[50] = "zhengziming";
char high1[10];
char high2[10];
char lat1[10];
char lat2[10];
char lon1[10];
char lon2[10];
char Hr1[10];
char Hr2[10];
char Sp1[10];
char Sp2[10];
char ispee1[10];
char ispee2[10];
char flagepee1[20];
char flagepee2[20];
void tomyjson(char *rule, char *p1, char *p2, char *p3, char *p4, char *p5, char *p6)
{
    char *ret = NULL;
    int len;
    len = strlen(rule);
    if (p6)
        len += strlen(p6) + strlen(p5) + strlen(p4) + strlen(p3) + strlen(p2) + strlen(p1);
    else if (p5)
        len += strlen(p5) + strlen(p4) + strlen(p3) + strlen(p2) + strlen(p1);
    else if (p4)
        len += strlen(p4) + strlen(p3) + strlen(p2) + strlen(p1);
    else if (p3)
        len += strlen(p3) + strlen(p2) + strlen(p1);
    else if (p2)
        len += strlen(p2) + strlen(p1);
    else if (p1)
        len += strlen(p1);
    ret = malloc(len);
    if (ret != NULL)
    {
        (void)snprintf_s(ret, len, len, rule, p1, p2, p3, p4, p5, p6);
        hi_uart_write(HI_UART_IDX_1, ret, strlen(ret));
        printf("%s\n", ret);
        printf("\n");
    }
    free(ret);
}

void UDPServerTask(void)
{
    char recvdata[200];
    memset(recvdata, 0, sizeof(recvdata));

    // 创建socket
    if ((sock_fd = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP)) == -1)
    {
        perror("创建socket失败！\r\n");
        exit(1);
    }

    // 绑定服务端地址
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(UDP_PROT);
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    if (bind(sock_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) == -1)
    {
        perror("绑定socket失败！\r\n");
        exit(1);
    }

    addr_length = sizeof(client_addr);

    while (1)
    {
        // 接收客户端数据
        int recv_result = recvfrom(sock_fd, recvdata, sizeof(recvdata), 0, (struct sockaddr *)&client_addr, &addr_length);
        if (recv_result < 70)
        {
            printf("接收到客户端数据：%s\n", recvdata);

            // 解析接收到的数据，处理业务逻辑
            strncpy(user, recvdata, 6);
            user[6] = '\0';
            printf("user: %s\n", user);
            // if (strcmp(slave, "Slave1") == 0)
            // {
            //     strcpy(name1, name);
            // }
            // else if (strcmp(slave, "Slave2") == 0)
            // {
            //     strcpy(name2, name);
            // }

            if (strcmp(user, "Slave1") == 0)
            {
                char *high_start = strstr(recvdata, "high:") + 5;
                char *lat_start = strstr(recvdata, "lat:") + 4;
                char *lon_start = strstr(recvdata, "lon:") + 4;
                char *hr_start = strstr(recvdata, "Hr:") + 3;
                char *sp_start = strstr(recvdata, "Spo2:") + 5;
                char *ispee_start = strstr(recvdata,"ispee:")+6;

                if (high_start && lat_start && lon_start && hr_start && sp_start && ispee_start)
                {
                    char *high_end = strstr(high_start, " ");
                    char *lat_end = strstr(lat_start, " ");
                    char *lon_end = strstr(lon_start, " ");
                    char *hr_end = strstr(hr_start, " ");
                    char *sp_end = strstr(sp_start, " ");
                    char *ispee_end = strstr(ispee_start," ");
                    
                    if (high_end && lat_end && lon_end && hr_end && sp_end && ispee_end)
                    {
                        strncpy(high1, high_start, high_end - high_start);
                        high1[high_end - high_start] = '\0';

                        strncpy(lat1, lat_start, lat_end - lat_start);
                        lat1[lat_end - lat_start] = '\0';

                        strncpy(lon1, lon_start, lon_end - lon_start);
                        lon1[lon_end - lon_start] = '\0';

                        strncpy(Hr1, hr_start, hr_end - hr_start);
                        Hr1[hr_end - hr_start] = '\0';

                        strncpy(Sp1, sp_start, sp_end - sp_start);
                        Sp1[sp_end - sp_start] = '\0';

                        strncpy(ispee1,ispee_start,ispee_end-ispee_start);
                        ispee1[ispee_end - ispee_start] = '\0';

                        printf("High1: %s ", high1);
                        printf("Lat1: %s ", lat1);
                        printf("Lon1: %s ", lon1);
                        printf("Hr1: %s ", Hr1);
                        printf("Sp1: %s\n", Sp1);
                        printf("ispee1:%s\n",ispee1);
                        tomyjson(gps_msg, name1, lon1, lat1, high1, Hr1, Sp1);
                        printf("\n");

                        char replyMsg[] = "Received data from Slave1";
                        sendto(sock_fd, replyMsg, sizeof(replyMsg), 0, (struct sockaddr *)&client_addr, addr_length);
                        printf("已发送回复消息给Slave1\n");
                    }
                }
            }
            else if (strcmp(user, "Slave2") == 0)
            {
                char *high_start = strstr(recvdata, "high:") + 5;
                char *lat_start = strstr(recvdata, "lat:") + 4;
                char *lon_start = strstr(recvdata, "lon:") + 4;
                char *hr_start = strstr(recvdata, "Hr:") + 3;
                char *sp_start = strstr(recvdata, "Spo2:") + 5;
                char *ispee_start = strstr(recvdata,"ispee:")+6;

                if (high_start && lat_start && lon_start && hr_start && sp_start && ispee_start)
                {
                    char *high_end = strstr(high_start, " ");
                    char *lat_end = strstr(lat_start, " ");
                    char *lon_end = strstr(lon_start, " ");
                    char *hr_end = strstr(hr_start, " ");
                    char *sp_end = strstr(sp_start, " ");
                    char *ispee_end = strstr(ispee_start," ");

                    if (high_end && lat_end && lon_end && hr_end && sp_end && ispee_end)
                    {
                        strncpy(high2, high_start, high_end - high_start);
                        high2[high_end - high_start] = '\0';

                        strncpy(lat2, lat_start, lat_end - lat_start);
                        lat2[lat_end - lat_start] = '\0';

                        strncpy(lon2, lon_start, lon_end - lon_start);
                        lon2[lon_end - lon_start] = '\0';

                        strncpy(Hr2, hr_start, hr_end - hr_start);
                        Hr2[hr_end - hr_start] = '\0';

                        strncpy(Sp2, sp_start, sp_end - sp_start);
                        Sp2[sp_end - sp_start] = '\0';

                        strncpy(ispee2,ispee_start,ispee_end-ispee_start);
                        ispee2[ispee_end - ispee_start] = '\0';

                        printf("High2: %s\n", high2);
                        printf("Lat2: %s\n", lat2);
                        printf("Lon2: %s\n", lon2);
                        printf("Hr2: %s\n", Hr2);
                        printf("Sp02: %s\n", Sp2);
                        printf("ispee2:%s\n",ispee2);
                        tomyjson(gps_msg, name2, lon2, lat2, high2, Hr2, Sp2);
                        printf("\n");

                        char replyMsg[] = "Received data from Slave2";
                        sendto(sock_fd, replyMsg, sizeof(replyMsg), 0, (struct sockaddr *)&client_addr, addr_length);
                        printf("已发送回复消息给Slave2\n");
                    }
                }
            }
        }
        else if(recv_result > 70)
        {
            printf("接收到客户端数据：%s\n", recvdata);

            // 解析接收到的数据，处理业务逻辑
            strncpy(user, recvdata, 6);
            user[6] = '\0';
            printf("user: %s\n", user);
            // if (strcmp(slave, "Slave1") == 0)
            // {
            //     strcpy(name1, name);
            // }
            // else if (strcmp(slave, "Slave2") == 0)
            // {
            //     strcpy(name2, name);
            // }

            if (strcmp(user, "Slave1") == 0)
            {
                char *high_start = strstr(recvdata, "high:") + 5;
                char *lat_start = strstr(recvdata, "lat:") + 4;
                char *lon_start = strstr(recvdata, "lon:") + 4;
                char *hr_start = strstr(recvdata, "Hr:") + 3;
                char *sp_start = strstr(recvdata, "Spo2:") + 5;
                char *ispee_start = strstr(recvdata,"ispee:")+6;
                char *flagepee_start = strstr(recvdata,"flagepee:")+9;

                if (high_start && lat_start && lon_start && hr_start && sp_start && ispee_start && flagepee_start)
                {
                    char *high_end = strstr(high_start, " ");
                    char *lat_end = strstr(lat_start, " ");
                    char *lon_end = strstr(lon_start, " ");
                    char *hr_end = strstr(hr_start, " ");
                    char *sp_end = strstr(sp_start, " ");
                    char *ispee_end = strstr(ispee_start," ");
                    char *flagepee_end = strstr(flagepee_start," ");


                    if (high_end && lat_end && lon_end && hr_end && sp_end && ispee_end && flagepee_end)
                    {
                        strncpy(high1, high_start, high_end - high_start);
                        high1[high_end - high_start] = '\0';

                        strncpy(lat1, lat_start, lat_end - lat_start);
                        lat1[lat_end - lat_start] = '\0';

                        strncpy(lon1, lon_start, lon_end - lon_start);
                        lon1[lon_end - lon_start] = '\0';

                        strncpy(Hr1, hr_start, hr_end - hr_start);
                        Hr1[hr_end - hr_start] = '\0';

                        strncpy(Sp1, sp_start, sp_end - sp_start);
                        Sp1[sp_end - sp_start] = '\0';

                        strncpy(ispee1,ispee_start,ispee_end-ispee_start);
                        ispee1[ispee_end - ispee_start] = '\0';

                        strncpy(flagepee1,flagepee_start,flagepee_end-flagepee_start);
                        flagepee1[flagepee_end - flagepee_start] = '\0';

                        printf("High1: %s ", high1);
                        printf("Lat1: %s ", lat1);
                        printf("Lon1: %s ", lon1);
                        printf("Hr1: %s ", Hr1);
                        printf("Sp1: %s\n", Sp1);
                        printf("ispee1:%s\n",ispee1);
                        printf("flagepee1:%s\n",flagepee1);
                        tomyjson(gps_msg, name1, lon1, lat1, high1, Hr1, Sp1);
                        printf("\n");

                        char replyMsg[] = "Received data from Slave1";
                        sendto(sock_fd, replyMsg, sizeof(replyMsg), 0, (struct sockaddr *)&client_addr, addr_length);
                        printf("已发送回复消息给Slave1\n");
                    }
                }
            }
            else if (strcmp(user, "Slave2") == 0)
            {
                char *high_start = strstr(recvdata, "high:") + 5;
                char *lat_start = strstr(recvdata, "lat:") + 4;
                char *lon_start = strstr(recvdata, "lon:") + 4;
                char *hr_start = strstr(recvdata, "Hr:") + 3;
                char *sp_start = strstr(recvdata, "Spo2:") + 5;
                char *ispee_start = strstr(recvdata,"ispee:")+6;
                char *flagepee_start = strstr(recvdata,"flagepee:")+9;
                if (high_start && lat_start && lon_start && hr_start && sp_start && ispee_start && flagepee_start)
                {
                    char *high_end = strstr(high_start, " ");
                    char *lat_end = strstr(lat_start, " ");
                    char *lon_end = strstr(lon_start, " ");
                    char *hr_end = strstr(hr_start, " ");
                    char *sp_end = strstr(sp_start, " ");
                    char *ispee_end = strstr(ispee_start," ");
                    char *flagepee_end = strstr(flagepee_start," ");
                    if (high_end && lat_end && lon_end && hr_end && sp_end && ispee_end && flagepee_end)
                    {
                        strncpy(high2, high_start, high_end - high_start);
                        high2[high_end - high_start] = '\0';

                        strncpy(lat2, lat_start, lat_end - lat_start);
                        lat2[lat_end - lat_start] = '\0';

                        strncpy(lon2, lon_start, lon_end - lon_start);
                        lon2[lon_end - lon_start] = '\0';

                        strncpy(Hr2, hr_start, hr_end - hr_start);
                        Hr2[hr_end - hr_start] = '\0';

                        strncpy(Sp2, sp_start, sp_end - sp_start);
                        Sp2[sp_end - sp_start] = '\0';

                        strncpy(ispee2,ispee_start,ispee_end-ispee_start);
                        ispee2[ispee_end - ispee_start] = '\0';
                        
                        strncpy(flagepee2,flagepee_start,flagepee_end-flagepee_start);
                        flagepee2[flagepee_end - flagepee_start] = '\0';

                        printf("High2: %s\n", high2);
                        printf("Lat2: %s\n", lat2);
                        printf("Lon2: %s\n", lon2);
                        printf("Hr2: %s\n", Hr2);
                        printf("Sp02: %s\n", Sp2);
                        printf("ispee2:%s\n",ispee2);
                        printf("flagepee2:%s\n",flagepee2);
                        tomyjson(gps_msg, name2, lon2, lat2, high2, Hr2, Sp2);
                        printf("\n");

                        char replyMsg[] = "Received data from Slave2";
                        sendto(sock_fd, replyMsg, sizeof(replyMsg), 0, (struct sockaddr *)&client_addr, addr_length);
                        printf("已发送回复消息给Slave2\n");
                    }
                }
            }
        }

        else
        {
            printf("接收数据失败！\n");
        }

        // 线程休眠一段时间
        usleep(1000000); // 休眠10秒
    }

    // 关闭socket连接
    close(sock_fd);
}
