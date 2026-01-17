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
#include <unistd.h>
#include <string.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"

#define len 128
#define U_SLEEP_TIME   100000

#define FRAME_HEADER_1 0xDE
#define FRAME_HEADER_2 0XDD
#define FRAME_TAIL_1 0xFA
#define FRAME_TAIL_2 0xFB

extern unsigned int leftrightposition; //上下舵机当前位置
extern unsigned int leftrightpositionSet; //上下舵机目标位置
extern unsigned int updownposition; //左右舵机当前位置
extern unsigned int updownpositionSet; //左右舵机目标位置
typedef struct
{
    int date_length;
    char data_type;
    char data_cmd;
    unsigned  char data_content[5];
}Data_Struct;

static unsigned char RcvBuf[len] = {0};
static unsigned char SendBuf[len] = {0};
int isfinish=0;

static int move(unsigned char *cmd_str)
{
    int leftrightangles,updownangles;
    S92RInit();
    leftrightangles= cmd_str[0] << 8 | cmd_str[1];
    updownangles=cmd_str[2] << 8 | cmd_str[3];
    if(leftrightangles!=0){
        printf("left-right move to :%d\n",leftrightangles);
        leftrightsetPosition(leftrightangles);
    }
    if(updownangles!=0){
        printf("up-down move to :%d\n",updownangles);
        updownsetPosition(updownangles);
    }

    // switch (command)
    // {
    //     case 0x01://left
    //         left_setPosition(angles);
    //         break;
    //     case 0x02://right
    //         right_setPosition(angles);
    //         break;
    //     default:
    //         break;;
    // }
    isfinish=1;
    return 0;
}

int reply_data_parse(Data_Struct send_data,char data_str[len])
{
    int i;

    data_str[0] = FRAME_HEADER_1;
    data_str[1] = FRAME_HEADER_2;

    data_str[2] = send_data.date_length >> 8;
    data_str[3] = send_data.date_length;


    data_str[4] = send_data.data_type;
    data_str[5] = send_data.data_cmd;

    memcpy(data_str+6,send_data.data_content,5);
    data_str[11] = FRAME_TAIL_1;
    data_str[12] = FRAME_TAIL_2;

    return 0;
}

int recv_data_parse(unsigned char *data_str,int data_len,char reply_str[len]) //RcvBuf,retval,SendBuf
{

    int i;
    Data_Struct recv_data;
    Data_Struct reply_data;
    // printf("175:");
    // for(int i=0;i<data_len;i++){
    //     printf("{%x}\t", data_str[i]);
    // }
    // printf("\n");
    recv_data.date_length = data_str[2] << 8 | data_str[3];
    // printf("179:%d\n",recv_data.date_length);
    if (recv_data.date_length == data_len )//!!确认data_len大小
    {

        if (data_str[0] == FRAME_HEADER_1 && data_str[1] == FRAME_HEADER_2 && data_str[data_len-2] == FRAME_TAIL_1 && data_str[data_len-1] == FRAME_TAIL_2)//帧头帧尾是否一致
        {

            recv_data.data_type = data_str[4];
            // printf("187:%x\n",recv_data.data_type);
            if (recv_data.data_type == 0x21)
            {

                recv_data.data_cmd = data_str[5];
                printf("rcv data cmd:%02x\n",recv_data.data_cmd);
                int leftrightpos,updownpos;
                
                memcpy(recv_data.data_content,data_str+6,5);

                printf("order content:%02x %02x %02x %02x %02x\n",recv_data.data_content[0],recv_data.data_content[1],recv_data.data_content[2],recv_data.data_content[3],recv_data.data_content[4]);
                reply_data.data_type = 0x20;
                reply_data.date_length = recv_data.date_length;
                reply_data.data_cmd = recv_data.data_cmd;
                switch (recv_data.data_cmd)
                {
                    case 0x04:
                        leftrightpos=data_str[6]<<8| data_str[7];
                        updownpos=data_str[8]<<8| data_str[9];
                        printf("leftrightpos=%d,updownpos=%d\n",leftrightpos,updownpos);
                        leftrightposition=recv_data.data_content[0] << 8 | recv_data.data_content[1];
                        updownposition=recv_data.data_content[2] << 8 | recv_data.data_content[3];
                        printf("leftrightposition=%d,updownposition=%d\n",leftrightposition,updownposition);
                        if(leftrightposition==leftrightpos&&updownposition==updownpos){
                             reply_data.data_content[0]=0x01;
                            reply_data.data_content[1]=0x00;
                            reply_data.data_content[2]=0x00;
                            reply_data.data_content[3]=0x00;
                            reply_data.data_content[4]=0x00;
                        }
                        if(leftrightposition!=leftrightpos||updownposition!=updownpos){
                            reply_data.data_content[0]=0x00;
                            reply_data.data_content[1]=0x00;
                            reply_data.data_content[2]=0x00;
                            reply_data.data_content[3]=0x00;
                            reply_data.data_content[4]=0x00;
                        }
                        break;
                    case 0x05:
                        move(recv_data.data_content);
                        if(isfinish=0){
                            reply_data.data_content[0]=0x00;
                            reply_data.data_content[1]=0x00;
                            reply_data.data_content[2]=0x00;
                            reply_data.data_content[3]=0x00;
                            reply_data.data_content[4]=0x00;
                        }
                        if(isfinish=1){
                            reply_data.data_content[0]=0x01;
                            reply_data.data_content[1]=0x00;
                            reply_data.data_content[2]=0x00;
                            reply_data.data_content[3]=0x00;
                            reply_data.data_content[4]=0x00;
                            isfinish=0;
                        }
                    break;
                    default:
                        break;
                }
                reply_data_parse(reply_data,reply_str);

            }
        }
    }else{
        printf("215:erro:recv_data.date_length != data_len\n ");
    }

}

void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}

static void UartTask(void)
{
    uint32_t ret = 0;
    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();

    while (1) {
        memset(RcvBuf,0,len);
        // 通过UART1 接收数据 Receive data through UART1
        ret = IoTUartRead(HI_UART_IDX_1, RcvBuf, len);
        // printf("%d\n",ret);
        if (ret > 0) {
            printf("%d\n",ret);
            // 把接收到的数据打印出来 Print the received data
                for(int i=0;i<ret;i++){
                printf("{%x}\t", RcvBuf[i]);
            }
        printf("\n");
        }
        memset(SendBuf,0,len);
        recv_data_parse(RcvBuf,ret,SendBuf);
        if(SendBuf[0]==0xDE&&SendBuf[1]==0xDD){
            IoTUartWrite(HI_UART_IDX_1, (unsigned char*)SendBuf, ret);// 通过UART1 发送数据 Send data through UART1
        }
        usleep(U_SLEEP_TIME);

    }
}

void UartExampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "UartTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 10 * 1024; // 任务栈大小*1024 stack size 5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr) == NULL) {
        printf("[UartTask] Failed to create UartTask!\n");
    }
}

APP_FEATURE_INIT(UartExampleEntry);
