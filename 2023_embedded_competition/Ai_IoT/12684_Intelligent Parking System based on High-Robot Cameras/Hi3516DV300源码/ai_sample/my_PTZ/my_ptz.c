#include<stdio.h>
#include <stdlib.h>
#include<sys/socket.h>
#include<netinet/in.h>
#include<arpa/inet.h>
#include<netinet/in.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#include "common.h"
#include "uart.h"
#include "tcp_client.h"
#include "my_ptz.h"


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

int UartFd = 0;

/**
  * @name: TCP_Send_Device_Init
  * @description: 发送初始化信息
  * @note:
  * @param sockfd : socket 套接字
  * @param device_id : 设备号
  * @return -2 超时 -1/0 发送失败 1 发送成功
  */
static int TCP_Send_Device_Init(int sockfd, int device_id)
{
    char init_str[BUFFER_SIZE] = "";
    int ret = 0;

    init_str[0] = BUFF_FRAME_HEADER_1;
    init_str[1] = BUFF_FRAME_HEADER_2;
    init_str[2] = BUFF_FRAME_LEN >> 8 & 0xff;
    init_str[3] = BUFF_FRAME_LEN & 0xff;

    init_str[4] = 0x10;
    init_str[5] = 0x02;

    init_str[6] = device_id;
    init_str[7] = 0x00;
    init_str[8] = 0x00;
    init_str[9] = 0x00;
    init_str[10] = 0x00;

    init_str[11] = BUFF_FRAME_TAIL_1;
    init_str[12] = BUFF_FRAME_TAIL_2;
    
    ret = socket_client_send(sockfd,init_str,BUFF_FRAME_LEN,10);
    if(ret <= 0)
        SAMPLE_PRT("InitSTR Send faild: %d\n", ret);

    return ret;
}

/**
  * @name: TCP_Recv_Device_Init
  * @description: 接收初始化结果
  * @note:
  * @param sockfd : socket 套接字
  * @return -2 超时 -1 接收失败 0 初始化失败 1 初始化成功
  */
static int TCP_Recv_Device_Init(int sockfd)
{
    char *recv_str;
    Data_Struct recv_data;
    int ret = 0;
    int len = 0;
    
    len = socket_client_recv(sockfd,&recv_str,BUFFER_SIZE,-1);
    if(len <= 0)
    {
        if (len == -2)
        {
            SAMPLE_PRT("web_recv timeout: %d\n", ret);
            return -2;
        }
        else if (len == -1)
        {
            SAMPLE_PRT("web_recv error: %d\n", ret);
            return -1;
        }
        else if (len == 0)
        {
            SAMPLE_PRT("web_recv disconnect: %d\n", ret);
            return -1;
        }
    }

    recv_data.date_length = recv_str[2] << 8 | recv_str[3];
    if (recv_data.date_length == len )
    {
        if ((recv_str[0]&0xff) == BUFF_FRAME_HEADER_1 && (recv_str[1]&0xff) == BUFF_FRAME_HEADER_2 && (recv_str[len-2]&0xff) == BUFF_FRAME_TAIL_1 && (recv_str[len-1]&0xff) == BUFF_FRAME_TAIL_2)
        {
            recv_data.data_type = recv_str[4];
            if (recv_data.data_type == 0x11)
            {
                recv_data.data_cmd = recv_str[5];

                if (recv_data.data_cmd == 0x02)
                {
                    memcpy(recv_data.data_content,recv_str+6,BUFF_CONTENT_LEN);

                    if (recv_data.data_content[0] == 0x01)
                    {
                        SAMPLE_PRT("Init Success\n");
                        return 1;
                    }
                    else
                    {
                        SAMPLE_PRT("Init Faild\n");
                        return 0;
                    }
                }
                else
                {
                    SAMPLE_PRT("Recv CMD error:%d\n",recv_data.data_cmd);
                    return -1;
                }  
            }
            else
            {
                SAMPLE_PRT("Recv TYPE error:%d\n",recv_data.data_type);
                return -1;
            }
        }
        else
        {
            SAMPLE_PRT("Recv Check error:%02x,%02x,%02x,%02x\n",recv_str[0]&0xff,recv_str[1]&0xff,recv_str[len-2]&0xff,recv_str[len-1]&0xff);
            return -1;
        }
    }
    else
    {
        SAMPLE_PRT("Recv Length error:%d\n",len);
        return -1;
    }
}

/**
  * @name: UART_Send_PTZ_Init
  * @description: 发送云台初始化信息
  * @note:
  * @param uartfd : 串口文件描述符
  * @param angle_horizontal : 云台水平方向初始位置
  * @param angle_vertical : 云台垂直方向初始位置
  * @return -1/0 发送失败 1 发送成功
  */
static int UART_Send_PTZ_Init(int uartfd, int angle_horizontal, int angle_vertical)
{
    char init_str[BUFFER_SIZE] = "";
    int ret = 0;

    init_str[0] = BUFF_FRAME_HEADER_1;
    init_str[1] = BUFF_FRAME_HEADER_2;

    init_str[2] = BUFF_FRAME_LEN >> 8 & 0xff;
    init_str[3] = BUFF_FRAME_LEN & 0xff;

    init_str[4] = 0x21;
    init_str[5] = 0x04;

    init_str[6] = angle_horizontal >> 8 & 0xff;
    init_str[7] = angle_horizontal & 0xff;
    init_str[8] = angle_vertical >> 8 & 0xff;
    init_str[9] = angle_vertical & 0xff;
    init_str[10] = 0x00;

    init_str[11] = BUFF_FRAME_TAIL_1;
    init_str[12] = BUFF_FRAME_TAIL_2;
    
    ret = UartSend(uartfd, init_str, BUFF_FRAME_LEN);
    if(ret <= 0)
        SAMPLE_PRT("InitSTR Send faild: %d\n", ret);

    return ret;
}

/**
  * @name: UART_Recv_PTZ_Init
  * @description: 接收云台初始化结果
  * @note:
  * @param uartfd : 串口文件描述符
  * @return -2 超时 -1 接收失败 0 初始化失败 1 初始化成功
  */
static int UART_Recv_PTZ_Init(int uartfd)
{
    char *recv_str;
    Data_Struct recv_data;

    int ret = 0;
    int len = 0;    

    len = UartRead(uartfd, &recv_str, BUFFER_SIZE, -1); /* 1000 :time out */
    
    if(len <= 0)
    {
        if (len == -2)
        {
            SAMPLE_PRT("UartRead timeout: %d\n", ret);
            return -2;
        }
        else if (len == -1)
        {
            SAMPLE_PRT("UartRead error: %d\n", ret);
            return -1;
        }
        else if (len == 0)
        {
            SAMPLE_PRT("UartRead disconnect: %d\n", ret);
            return -1;
        }
    }
    
    recv_data.date_length = recv_str[2] << 8 | recv_str[3];
    if (recv_data.date_length == len )
    {
        if ((recv_str[0]&0xff) == BUFF_FRAME_HEADER_1 && (recv_str[1]&0xff) == BUFF_FRAME_HEADER_2 && (recv_str[len-2]&0xff) == BUFF_FRAME_TAIL_1 && (recv_str[len-1]&0xff) == BUFF_FRAME_TAIL_2)
        {
            recv_data.data_type = recv_str[4];
            if (recv_data.data_type == 0x20)
            {
                recv_data.data_cmd = recv_str[5];

                if (recv_data.data_cmd == 0x04)
                {
                    memcpy(recv_data.data_content,recv_str+6,BUFF_CONTENT_LEN);

                    if (recv_data.data_content[0] == 0x01)
                    {
                        SAMPLE_PRT("Uart recv Success\n");
                        return 1;
                    }
                    else
                    {
                        SAMPLE_PRT("Uart recv Faild\n");
                        return 0;
                    }
                }
                else
                {
                    SAMPLE_PRT("Recv CMD error:%d\n",recv_data.data_cmd);
                    return -1;
                }
                    
            }
            else
            {
                SAMPLE_PRT("Recv TYPE error:%d\n",recv_data.data_type);
                return -1;
            }
        }
        else
        {
            SAMPLE_PRT("Recv Check error\n");
            return -1;
        }
    }
    else
    {
        SAMPLE_PRT("Recv Length error:%d\n",len);
        return -1;
    }
}

/**
  * @name: TCP_Reply_PTZ_CMD
  * @description: 返回PTZ控制结果
  * @note:
  * @param sockfd : socket 套接字 
  * @param status ：控制状态
  * @return -2 超时 -1/0 发送错误 1 发送成功 
  */
static int TCP_Reply_PTZ_CMD(int sockfd, int status)
{
    char init_str[BUFFER_SIZE] = "";
    int ret = 0;

    init_str[0] = BUFF_FRAME_HEADER_1;
    init_str[1] = BUFF_FRAME_HEADER_2;
    init_str[2] = BUFF_FRAME_LEN >> 8 & 0xff;
    init_str[3] = BUFF_FRAME_LEN & 0xff;

    init_str[4] = 0x10;
    init_str[5] = 0x03;

    init_str[6] = status;
    init_str[7] = 0x00;
    init_str[8] = 0x00;
    init_str[9] = 0x00;
    init_str[10] = 0x00;

    init_str[11] = BUFF_FRAME_TAIL_1;
    init_str[12] = BUFF_FRAME_TAIL_2;
    
    ret = socket_client_send(sockfd,init_str,BUFF_FRAME_LEN,10);
    if(ret <= 0)
        SAMPLE_PRT("InitSTR Send faild: %d\n", ret);

    return ret;
}

/**
  * @name: Uart_PTZ_Control
  * @description: 使用串口控制云台
  * @note:
  * @param uartfd : 串口文件描述符 
  * @param angle_horizontal : 云台水平方向初始位置
  * @param angle_vertical : 云台垂直方向初始位置
  * @return -2 超时 -1 接收失败 0 控制错误 1 控制成功
  */
static int Uart_PTZ_Control(int uartfd, int angle_horizontal, int angle_vertical)
{
    int ret = 0;
    int len = 0;
    Data_Struct recv_data;

    char uartSendBuff[BUFFER_SIZE] = {0};
    
    uartSendBuff[0] = BUFF_FRAME_HEADER_1;
    uartSendBuff[1] = BUFF_FRAME_HEADER_2;
    uartSendBuff[2] = BUFF_FRAME_LEN >> 8 & 0xff;
    uartSendBuff[3] = BUFF_FRAME_LEN & 0xff;

    uartSendBuff[4] = 0x21;
    uartSendBuff[5] = 0x05;

    uartSendBuff[6] = angle_horizontal >> 8 & 0xff;
    uartSendBuff[7] = angle_horizontal & 0xff;
    uartSendBuff[8] = angle_vertical >> 8 & 0xff;
    uartSendBuff[9] = angle_vertical & 0xff;
    uartSendBuff[10] = 0x00;

    uartSendBuff[11] = BUFF_FRAME_TAIL_1;
    uartSendBuff[12] = BUFF_FRAME_TAIL_2;

    ret = UartSend(uartfd, (unsigned char*)uartSendBuff, BUFF_FRAME_LEN);
    
    char *uartReadBuff = NULL;
    len = UartRead(uartfd, &uartReadBuff, BUFFER_SIZE, -1); /* 1000 :time out */    

    if(len <= 0)
    {
        if (len == -2)
        {
            SAMPLE_PRT("Uart_read timeout: %d\n", ret);
            return -2;
        }
        else if (len == -1)
        {
            SAMPLE_PRT("Uart_read error: %d\n", ret);
            return -1;
        }
        else if (len == 0)
        {
            SAMPLE_PRT("Uart_read disconnect: %d\n", ret);
            return -1;
        }

    }

    recv_data.date_length = uartReadBuff[2] << 8 | uartReadBuff[3];
    if (recv_data.date_length == len )
    {
        if ((uartReadBuff[0]&0xff) == BUFF_FRAME_HEADER_1 && (uartReadBuff[1]&0xff) == BUFF_FRAME_HEADER_2 && (uartReadBuff[len-2]&0xff) == BUFF_FRAME_TAIL_1 && (uartReadBuff[len-1]&0xff) == BUFF_FRAME_TAIL_2)
        {
            recv_data.data_type = uartReadBuff[4];
            if (recv_data.data_type == 0x20)
            {
                recv_data.data_cmd = uartReadBuff[5];

                if (recv_data.data_cmd == 0x05)
                {
                    memcpy(recv_data.data_content,uartReadBuff+6,BUFF_CONTENT_LEN);

                    if (recv_data.data_content[0] == 0x01)
                    {
                        SAMPLE_PRT("Uart recv Success\n");
                        return 1;
                    }
                    else
                    {
                        SAMPLE_PRT("Uart recv Faild\n");
                        return 0;
                    }
                }
                else
                {
                    SAMPLE_PRT("Recv CMD error:%d\n",recv_data.data_cmd);
                    return -1;
                }
                    
            }
            else
            {
                SAMPLE_PRT("Recv TYPE error:%d\n",recv_data.data_type);
                return -1;
            }
        }
        else
        {
            SAMPLE_PRT("Recv Check error\n");
            return -1;
        }
    }
    else
    {
        SAMPLE_PRT("Recv Length error:%d\n",recv_data.date_length);
        return -1;
    }
}

/**
  * @name: TCP_Recv_PTZ_CMD
  * @description: 接收PTZ控制命令
  * @note:
  * @param sockfd : socket 套接字
  * @return -2 超时 -1 接收失败 0 控制错误 1 接收成功
  */
static int TCP_Recv_PTZ_CMD(int sockfd)
{
    char *recv_str;
    Data_Struct recv_data;
    int ret = 0;
    int len = 0;
    int device_id = 0;
    int angle_horizontal = 0,angle_vertical = 0;
    
    len = socket_client_recv(sockfd,&recv_str,BUFFER_SIZE,-1);
    if(len <= 0)
    {
        if (len == -2)
        {
            SAMPLE_PRT("web_recv timeout: %d\n", ret);
            return -2;
        }
        else if (len == -1)
        {
            SAMPLE_PRT("web_recv error: %d\n", ret);
            return -1;
        }
        else if (len == 0)
        {
            SAMPLE_PRT("web_recv disconnect: %d\n", ret);
            return -1;
        }

    }

    recv_data.date_length = recv_str[2] << 8 | recv_str[3];
    if (recv_data.date_length == len )
    {
        if ((recv_str[0]&0xff) == BUFF_FRAME_HEADER_1 && (recv_str[1]&0xff) == BUFF_FRAME_HEADER_2 && (recv_str[len-2]&0xff) == BUFF_FRAME_TAIL_1 && (recv_str[len-1]&0xff) == BUFF_FRAME_TAIL_2)
        {
            recv_data.data_type = recv_str[4];
            if (recv_data.data_type == 0x11)
            {
                recv_data.data_cmd = recv_str[5];

                if (recv_data.data_cmd == 0x03)
                {
                    memcpy(recv_data.data_content,recv_str+6,BUFF_CONTENT_LEN);

                    device_id = recv_data.data_content[0];
                    angle_horizontal = recv_data.data_content[1] << 8 | recv_data.data_content[2];
                    angle_vertical = recv_data.data_content[3] << 8 | recv_data.data_content[4];
                    // 使用串口控制设备
                    if (device_id == Device_ID)
                    {
                        ret = Uart_PTZ_Control(UartFd, angle_horizontal, angle_vertical);
                        if (ret < 0)
                        {
                            SAMPLE_PRT("PTZ Device error\n");
                            return 0;
                        }
                        else
                        {
                            SAMPLE_PRT("PTZ_UART_Control Success\n");
                            return 1;
                        }
                    }
                    else
                    {
                        SAMPLE_PRT("PTZ Device error\n");
                        return 0;
                    }
                }
                else
                {
                    SAMPLE_PRT("Recv CMD error:%d\n",recv_data.data_cmd);
                    return -1;
                }
                    
            }
            else
            {
                SAMPLE_PRT("Recv TYPE error:%d\n",recv_data.data_type);
                return -1;
            }
        }
        else
        {
            SAMPLE_PRT("Recv Check error\n");
            return -1;
        }
    }
    else
    {
        SAMPLE_PRT("Recv Length error:%d\n",len);
        return -1;
    }
}

/**
  * @name: Device_Init
  * @description: 设备初始化
  * @note:
  * @param sockfd : socket 套接字
  * @return -2 初始化超时 -1 初始化错误 0 初始化失败 1 初始化成功
  */
int Device_Init(int sockfd)
{
    int ret = 0;
    
    ret = TCP_Send_Device_Init(sockfd,Device_ID);
    if (ret < 0)
    {
        SAMPLE_PRT("TCP_Send_Device_Init Faild\n");
        return ret;
    }

    ret = TCP_Recv_Device_Init(sockfd);
    if (ret <= 0)
    {
        SAMPLE_PRT("TCP_Recv_Device_Init Faild\n");
        return ret;
    }

    // Uart串口初始化
    UartFd = UartOpenInit();
    if (UartFd < 0) {
        SAMPLE_PRT("uart1 open failed\r\n");
        return -1;
    }

    ret = UART_Send_PTZ_Init(UartFd, Init_Angle.horizontal, Init_Angle.vertical);
    if (ret < 0)
    {
        SAMPLE_PRT("UART_Send_PTZ_Init Faild\n");
        return ret;
    }

    ret = UART_Recv_PTZ_Init(UartFd);
    if (ret <= 0)
    {
        SAMPLE_PRT("UART_Recv_PTZ_Init Faild\n");
        return ret;
    }
    
    return 1;
}

/**
  * @name: Device_Uninit
  * @description: 设备去初始化
  * @note:
  * @param sockfd : socket 套接字
  * @return 0 去初始化成功
  */
int Device_Uninit(int sockfd)
{
    close(sockfd);
    UartClose(UartFd);
    SAMPLE_PRT("PTZ Device_Uninit success\n");
    
    return 0;
}

/**
  * @name: PTZ_Control
  * @description: PTZ控制
  * @note:
  * @param sockfd : socket 套接字
  * @return -1 接收错误 0 控制失败 1 控制成功
  */
int PTZ_Control(int sockfd)
{
    int ret = 0;
    int status = 0;
    ret = TCP_Recv_PTZ_CMD(sockfd);
    if(ret < 0)
    {
        SAMPLE_PRT("TCP_Recv_PTZ_CMD Faild\n");
        return -1;
    }
    else if(ret == 0)
    {
        status = 0;
        ret = TCP_Reply_PTZ_CMD(sockfd, status);
        return 0;
    }
    else
    {
        status = 1;
        ret = TCP_Reply_PTZ_CMD(sockfd, status);
        return 1;
    }
    
    return 0;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
