#include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <unistd.h>

#include "lwip/sockets.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_errno.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"
#include "NetConnection_parameters.h"

#define NUM 1
#define STACK_SIZE 1024
#define QUEUE_SIZE 10
typedef struct {
    osThreadId_t thread_id;
    char message_string[50];
} message_entry;
osMessageQueueId_t queue_id;

char g_request[50] = "HellowWorld";
char g_response[50] = "HellowWorld";

//消息队列，支持两种操作：
// 1.查看当前消息队列中最早的一条消息
// 2.删除当前消息队列中最早的一条消息

// 查看当前消息队列中最早的一条消息


// 删除当前消息队列中最早的一条消息


//下面的函数扔给一个线程来运行，负责接收消息，并把收到的消息（一个一个字符串）放进消息队列

//local_ip是本机的ip地址，local_port是接收消息的端口号
void Test_TCP_MessageReceive(unsigned short port, const char* host)
{
    (void) host;

    int backlog = 1;
    int sockfd = socket(AF_INET, SOCK_STREAM, 0); // TCP socket
    struct sockaddr_in clientAddr = {0};
    socklen_t clientAddrLen = sizeof(clientAddr);
    struct sockaddr_in serverAddr = {0};

    // AF_INET represents IPv4
    serverAddr.sin_family = AF_INET;
     // port number transformation
    serverAddr.sin_port = htons(port);
    //allow client to connect with werver
    serverAddr.sin_addr.s_addr = htonl(INADDR_ANY); 

    bind(sockfd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)); 
    listen(sockfd, backlog); 
    int connfd = accept(sockfd, (struct sockaddr *)&clientAddr, &clientAddrLen);
    // receive message
    ssize_t retval = recv(connfd, g_request, sizeof(g_request), 0);

    g_request[retval] = '\0';
    printf("recv g_response{%s} %ld from server done!\r\n", g_response, retval);
    lwip_close(sockfd);

}

//向ip地址为dst_ip的主机发送消息，消息发送到dst_port端口中，发送的字符串是msg
void Task_TCp_MessageSend(const char *host, unsigned short port)
{
    int sockfd = socket(AF_INET, SOCK_STREAM, 0); // TCP socket
    struct sockaddr_in serverAddr = {0};
    // AF_INET represents IPv4
    serverAddr.sin_family = AF_INET;
    // port number transformation
    serverAddr.sin_port = htons(port);
    // IP transformation
    if (inet_pton(AF_INET, host, &serverAddr.sin_addr) <= 0)
        lwip_close(sockfd);
    // Try a connection
    if (connect(sockfd, (struct sockaddr *)&serverAddr, sizeof(serverAddr)) < 0)
        lwip_close(sockfd);
    // After successful connection, send message
    ssize_t retval = send(sockfd, g_request, sizeof(g_request), 0);
    if (retval < 0)
        lwip_close(sockfd);
        
    // end
    lwip_close(sockfd);
}

//这是共识算法的核心逻辑，由汪一奇完成，下面这段代码需要调用send_msg()、get()、pop()这三个函数
void Task_MainBody()
{

}

//运行共识算法
//ip_address是当前小车的开发板的ip地址，port是接收消息的端口号
void Thread_MessageReceive(int ip_address,int port)
{
    osThreadAttr_t attr2_MessageReceive;

    attr2_MessageReceive.name = "Task_MessageReceive";
    attr2_MessageReceive.attr_bits = 0U;
    attr2_MessageReceive.cb_mem = NULL;
    attr2_MessageReceive.cb_size = 0U;
    attr2_MessageReceive.stack_mem = NULL;
    attr2_MessageReceive.stack_size = 10240; 
    attr2_MessageReceive.priority = 24;
    if (osThreadNew(Test_TCP_MessageReceive, NULL, &attr2_MessageReceive) == NULL) printf("Error: failed to creat thread MessageReceive\n");
    else printf("Success: creat MessageReceive");
}

void Thread_MessageSend(int ip_address,int port)
{
    osThreadAttr_t attr3_MessageSend;

    attr3_MessageSend.name = "Task_MessageSend";
    attr3_MessageSend.attr_bits = 0U;
    attr3_MessageSend.cb_mem = NULL;
    attr3_MessageSend.cb_size = 0U;
    attr3_MessageSend.stack_mem = NULL;
    attr3_MessageSend.stack_size = 10240; /* 堆栈大小为10240 */
    attr3_MessageSend.priority = 24;

    if (osThreadNew(Task_MainBody, NULL, &attr3_MessageSend.priority) == NULL) printf("Error: failed to creat thread MessageSend\n");
    else printf("Success: creat MessageSend");
}
