/*
 * @Author: 
 * @Date: 2025-05-04 19:06:29
 * @brief: UDP任务 与小程序通信
 * @LastEditTime: 2025-07-09 22:23:21
 * @FilePath: \hi3861\src\vendor\pzkj\pz_hi3861\demo\smart_glasses\application\UDP_Task.c
 */

#include "UDP_Task.h"
#include "GPS_Task.h"//引入GPS消息队列的ID导出

osThreadId_t UDP_Task_ID; //任务ID

//WIFI连接信息
#define WIFI_SSID "UDP_test"
#define WIFI_PAWD "12345678"

//UDP服务器信息
#define UDP_SERVER_IP "192.168.118.134"
#define UDP_SERVER_PORT 8000

/**
 * @brief  
 * @note   
 * @retval None
 */
void UDP_Task(void)
{
    int socket_fd = 0;
    int result;

    // 服务器的地址信息
    struct sockaddr_in send_addr;
    socklen_t addr_length = sizeof(send_addr);
    char recvBuf[256];
    char sendBuf[256];

    // 连接Wifi
    WiFi_connectHotspots(WIFI_SSID, WIFI_PAWD);

    // 创建socket
    if ((socket_fd = socket(AF_INET, SOCK_DGRAM, 0)) == -1) 
    {
        printf("create socket failed!\r\n");
        return;
    }

    // 初始化预连接的服务端地址
    send_addr.sin_family = AF_INET;                        // IPV4
    send_addr.sin_port = htons(UDP_SERVER_PORT);           // 远端服务器的端口号
    send_addr.sin_addr.s_addr = inet_addr(UDP_SERVER_IP); // 远端服务器的IP地址
    addr_length = sizeof(send_addr);

    // 发送数据到服务远端测试
    result = sendto(socket_fd, "UDP send Test\r\n", strlen("UDP send Test\r\n"), 0,
                    (struct sockaddr *)&send_addr, addr_length);
    if (result) 
    {
        printf("UDP send test ok!\r\n");
    }

    while (1) 
    {
        memset_s(recvBuf, sizeof(recvBuf), 0, sizeof(recvBuf));
        memset_s(sendBuf, sizeof(sendBuf), 0, sizeof(sendBuf));

        // 发送数据到服务远端

        // 从GPS消息队列获取并发送到UDP网络
        uint8_t GPS_data[8]={0,0,0,0,0,0,0,0};
        osStatus_t msgStatus;
        msgStatus = osMessageQueueGet(GPS_Queue_ID, &GPS_data, 0, 0);
        if (msgStatus == osOK){

            /*********test*********/
            printf("queue get ok!\r\n");
            printf("纬度: %d° %02d.%02d' %s\n", 
                       GPS_data[0], GPS_data[1], (GPS_data[2] * 10 + GPS_data[3]), 
                       GPS_data[4] == 0 ? "北" : "南");
            printf("经度: %d° %02d' %s\n", 
                       GPS_data[5], GPS_data[6], 
                       GPS_data[7] == 0 ? "东" : "西");


            result = sendto(socket_fd, GPS_data, sizeof(GPS_data), 0, (struct sockaddr *)&send_addr, addr_length);
        }
        else printf("%d\r\n",msgStatus);
        // 接收服务端返回的字符串
        result = recvfrom(socket_fd, recvBuf, sizeof(recvBuf), MSG_DONTWAIT, (struct sockaddr *)&send_addr, &addr_length);
        if (result > 0) 
        {
            if (result) 
            {
                // 接收服务端返回的字符串

                // //test  暂时是重新发送接收到的
                printf("recvData:%s\r\n", recvBuf);
                // result = sendto(socket_fd, recvBuf, sizeof(recvBuf), 0, (struct sockaddr *)&send_addr, addr_length);
                // if (result) 
                // {
                //     printf("result: %d, sendData:%s\r\n", result, recvBuf);
                // }
            }
        }
        //1s 发送一次数据
        delay_ms(1000);
    }

    // 关闭这个 socket
    printf("error and close socket!\r\n");
    closesocket(socket_fd);
}  

void UDP_Task_run(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "wifiTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 2048*10;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    UDP_Task_ID = osThreadNew((osThreadFunc_t)UDP_Task, NULL, &taskOptions); // 创建任务
    if (UDP_Task_ID != NULL)
    {
        printf("ID = %d, UDP_Task_ID Create OK!\n", UDP_Task_ID);
    }
}
