
#include <stdio.h>
#include <unistd.h>

#include "cmsis_os2.h"
#include "ohos_init.h"

#include "lwip/sockets.h"
#include "wifi_connect.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "E53_IA1.h"

#define TASK_STACK_SIZE (1024 * 8)
#define TASK_PRIO 25
#define MIN_LUX 25
#define MAX_HUM 60
#define MAX_TEMP 30
#define TASK_DELAY_1S 1

#define TASK_STACK_SIZE (1024 * 10)
#define TASK_DELAY_2S 2
//#define CONFIG_WIFI_SSID "TP-LINK_E2C4"    // 要连接的WiFi 热点账号
//#define CONFIG_WIFI_PWD "lyj161124."  // 要连接的WiFi 热点密码
#define CONFIG_CLIENT_PORT 65523     // 要连接的服务器端口
#define TCP_BACKLOG 10

char bbbuf[1024] = {0};
char recvbuf[512];
char *bbuf = "Hello! I'm BearPi-HM_Nano 161124!";

// 声明变量
static void TCPServerTask(void)
{
    // 在sock_fd 进行监听，在 new_fd 接收新的链接
    int sock_fd, new_fd;

    // 服务端地址信息
    struct sockaddr_in server_sock;

    // 客户端地址信息
    struct sockaddr_in client_sock, *cli_addr;
    int sin_size;

    // 连接Wifi
   // WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);

    // 创建socket
    if ((sock_fd = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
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

    // 调用listen函数监听(指定port监听)
    if (listen(sock_fd, TCP_BACKLOG) == -1) {
        return;
    }

    printf("start accept\n");


    int retf;
    E53IA1Data data;

    retf = E53IA1Init();
    // 调用accept函数从队列中
    while (1) {
        sin_size = sizeof(struct sockaddr_in);

        if ((new_fd = accept(sock_fd, (struct sockaddr *)&client_sock, (socklen_t *)&sin_size)) == -1) {
            perror("accept");
            continue;
        }

        cli_addr = malloc(sizeof(struct sockaddr));

        printf("accept addr\r\n");

        if (cli_addr != NULL) {
            int ret;
            if  (ret = memcpy_s(cli_addr, sizeof(struct sockaddr), &client_sock, sizeof(struct sockaddr)) != 0) {
                perror("memcpy is error\r\n");
                return;
            }
        }
        // 处理目标
        ssize_t ret;

        while (1) {

            memset_s(recvbuf, sizeof(recvbuf), 0, sizeof(recvbuf));
            if ((ret = recv(new_fd, recvbuf, sizeof(recvbuf), 0)) == -1) {
                printf("recv error \r\n");
            }

            retf = E53IA1ReadData(&data);

            printf("\r\n *********Lux Value is  %03.0f\r\n", data.Lux);
            printf("\r\n*********Humidity is  %03.0f\r\n", data.Humidity);
            printf("\r\n*********Temperature is  %0.f\r\n", data.Temperature);

            sprintf(bbbuf, "L%03.0f,H%03.0f,T%0.1f", data.Lux,data.Humidity,data.Temperature);//将数据转化为字符串，并格式化输出
            bbuf = bbbuf;

            if ((int)data.Lux < MIN_LUX) {
            LightStatusSet(ON);
        } else {
            LightStatusSet(OFF);
        }

        if (((int)data.Humidity > MAX_HUM) | ((int)data.Temperature > MAX_TEMP)) {
            MotorStatusSet(ON);
        } else {
            MotorStatusSet(OFF);
        }
            usleep(TASK_DELAY_1S);
            printf("recv :%s\r\n", recvbuf);
            sleep(TASK_DELAY_2S);//-------------------------------------不要睡眠
            if ((ret = send(new_fd, bbuf, strlen(bbuf) + 1, 0)) == -1) {
                perror("send : ");
            }
            sleep(TASK_DELAY_2S);//-------------------------------------不要睡眠
        }
        close(new_fd);
    }
}

static void TCPServerDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "TCPServerTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASK_STACK_SIZE;
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)TCPServerTask, NULL, &attr) == NULL) {
        printf("[TCPServerDemo] Failed to create TCPServerTask!\n");
    }
}

APP_FEATURE_INIT(TCPServerDemo);
