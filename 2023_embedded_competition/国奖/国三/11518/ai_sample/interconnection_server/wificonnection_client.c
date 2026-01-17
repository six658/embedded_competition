// client.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "wificonnection_client.h"

int WifiSendInit(void)
{
    int cfd = socket(AF_INET, SOCK_STREAM, 0);
    if (cfd == -1) {
        perror("socket error");
        return -1;
    }

    //连接服务器
    struct sockaddr_in addr;
    addr.sin_family = AF_INET;
    addr.sin_port = htons(555);
    inet_pton(AF_INET, "192.168.5.1", &(addr.sin_addr.s_addr));

    //尝试连接服务器
    int ret = connect(cfd, (struct sockaddr *)&addr, sizeof(addr));
    if (ret == -1) {
        perror("connect");
        exit(0);
        return -1;
    }
    return cfd;
}
int WifiSendRead(int cfd, char *buf)
{
    //发送数据
    int len = strlen(buf);
    int ret = write(cfd, buf, len);
    if (ret == -1) {
        perror("write");
        exit(0);
    }
    return ret;
}
int WifiSendClose(int cfd)
{
    close(cfd);
    return 0;
}
