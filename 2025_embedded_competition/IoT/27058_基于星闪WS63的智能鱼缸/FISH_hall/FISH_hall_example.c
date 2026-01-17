#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <math.h>
#include "ohos_init.h"
#include "stdint.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_errno.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"
#include "LED.h"
#include "DS18B20.h"
#include "TDS.h"
#include "ADC1.h"
#include "WATER.h"
#include "MACHINE.h"
#include <stdlib.h>
#include "wifi_connect.h"
#include "lwip/sockets.h"
#include "oc_mqtt.h"


#define UART_BUFF_SIZE 1000
// 自定义命令定义
#define CMD_OPEN_LED    "0"
#define CMD_CLOSE_LED   "1"
#define CMD_OPEN_WATER  "2"
#define CMD_CLOSE_WATER  "3"

void VOICETask(void)
{
    uint8_t uart_buff[UART_BUFF_SIZE] = {0};
    uint32_t ret;
    uint32_t read_len;

    WifiIotUartAttribute uart_attr = {
        .baudRate = 9600,     // 波特率9600
        .dataBits = 8,        // 数据位8位
        .stopBits = 1,        // 停止位1位
        .parity = 0,          // 无校验
    };

    // 初始化UART驱动
    ret = UartInit(WIFI_IOT_UART_IDX_1, &uart_attr, NULL);
    if (ret != WIFI_IOT_SUCCESS) {
        printf("Failed to init uart! Err code = %d\n", ret);
        return;
    }
        printf("UART Command Control Start\n");


    while (1) 
    {
        // 清空缓冲区
        memset(uart_buff, 0, sizeof(uart_buff));
        
        // 读取串口数据
        read_len = UartRead(WIFI_IOT_UART_IDX_1, uart_buff, UART_BUFF_SIZE - 1);
        
        if (read_len > 0) {
            // 添加字符串终止符
            uart_buff[read_len] = '\0';
            printf("Received: %s\n", uart_buff);
            
            // 命令解析与执行
            if (strstr((char *)uart_buff, CMD_OPEN_LED) != NULL) 
            {
                LEDopen();
                printf("LED opened\n");
            } 
            if (strstr((char *)uart_buff, CMD_CLOSE_LED) != NULL) 
            {
                LEDclose();
                printf("LED closed\n");
            } 
            if (strstr((char *)uart_buff, CMD_OPEN_WATER) != NULL) 
            {
                start1();
                start2();
                printf("WATER open\n");
            }
            if (strstr((char *)uart_buff, CMD_CLOSE_WATER) != NULL) 
            {
                Sg92RTask();
                printf("water closed\n");
            }
        }
        
        
    }
}


static void OC_Demo(void)
{
    
    osThreadAttr_t attr;

    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 10240;
    attr.priority = 24;
    attr.name = "VOICETask";
    if (osThreadNew((osThreadFunc_t)VOICETask, NULL, &attr) == NULL)
    {
        printf("ERROR TO FILE\n");
    }

}

APP_FEATURE_INIT(OC_Demo);



