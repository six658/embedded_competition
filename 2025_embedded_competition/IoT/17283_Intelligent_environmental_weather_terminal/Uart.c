#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_io.h"          // 基础IO功能定义
#include "hi_gpio.h"        // GPIO扩展功能
#include "hi_errno.h"
#include "hi_uart.h"
#include "Uart.h"
#define HI_UART_IDX_2 2      //使用UART2
#define BAUDRATE 115200
uint8_t ResponseState=0;
char uart_buff[64]={0};
int UartInitDevice(void){
    srand(1);
    // 配置UART引脚功能
    hi_io_set_func(HI_IO_NAME_GPIO_11,HI_IO_FUNC_GPIO_11_UART2_TXD);  // 功能号6=UART2_TXD
    hi_io_set_func(HI_IO_NAME_GPIO_12,HI_IO_FUNC_GPIO_12_UART2_RXD);  // 功能号6=UART2_RXD
    hi_uart_attribute uart_attr;
    uart_attr.baud_rate=BAUDRATE;
    uart_attr.data_bits=HI_UART_DATA_BIT_8;
    uart_attr.parity=HI_UART_PARITY_NONE;
    uart_attr.stop_bits=HI_UART_STOP_BIT_1;
    int ret_uart=hi_uart_init(HI_UART_IDX_2,&uart_attr,NULL);;
    if(ret_uart!=HI_ERR_SUCCESS){
        printf("UART init failed\r\n");
        return ret_uart;
    }
    printf("UART initialized successfully (UART2,9600 8N1)\r\n");
    return HI_ERR_SUCCESS;
}
char* GetWeatherCode(void){
    // 实际应用中应解析真实天气数据
    // 这里随机返回'1'或'2'作为示例
    return (rand()%2)?"02":"01"; // 返回ASCII字符
}
void UartProcess(void){
    printf("UART_WORKING\r\n");
    memset(uart_buff,0,sizeof(uart_buff));
    unsigned int recvLen=sizeof(uart_buff);
    ResponseState=0;
    int ret_uart=hi_uart_read(HI_UART_IDX_2,uart_buff,recvLen);
    if(ret_uart>0&&recvLen>0){
        printf("UART2 Received[%d]:%s\n",recvLen,uart_buff);
        //检查收到何种指令
        if (strstr(uart_buff,"WEATHER_CMD")){
            ResponseState=1;
        }
        else if(strstr(uart_buff,"TIME_CMD")){
            ResponseState=2;
        }
        else if(strstr(uart_buff,"GOOUT_CMD")){
            ResponseState=3;
        }
        else if(strstr(uart_buff,"DAY1_CMD")){
            ResponseState=4;
        }
        else if(strstr(uart_buff,"DAY2_CMD")){
            ResponseState=5;
        }
        else if(strstr(uart_buff,"DAY3_CMD")){
            ResponseState=6;
        }
        else if(strstr(uart_buff,"INDOOR_CMD")){
            ResponseState=7;
        }
        else{
            ResponseState=0;
        }
    }
}