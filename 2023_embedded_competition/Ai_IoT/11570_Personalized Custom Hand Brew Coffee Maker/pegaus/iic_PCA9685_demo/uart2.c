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
#include "uart_weight_trans.h"
#include "uart1.h"

#define U_SLEEP_TIME   100000
#define UART2_TX_GPIO IOT_IO_NAME_GPIO_11
#define UART2_RX_GPIO IOT_IO_NAME_GPIO_12

char UART2_Tx_buffer[32];
char UART2_Rx_buffer[32];
uint8_t UART2_recieve_flag = 0;
uint8_t UART2_Tx_flag = 0;
extern uart1_test_struct test1;
float temp_now;
int alarm_flag = 0;

void Uart2GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO0的�?�脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO1的�?�脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
}

void Uart2Config(void)
{
    uint32_t ret;
    /* 初�?�化UART配置，波特率 9600，数据bit�?8,停�??�?1，�?�偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart2 Falied Error No : %d\n", ret);
        return;
    }
}

static void Uart2Task(void)
{
    // const char *data = "Hello OpenHarmony !!!\n";
    // uint32_t count = 0;
    // uint32_t len = 0;
    

    // 对UART1的一些初始化 Some initialization of UART1
    Uart2GpioInit();
    //Uart1GpioInit();
    // 对UART1参数的一些配�? Some configurations of UART1 parameters
    Uart2Config();
    //Uart1Config();

    uint8_t loop_cnt = 0;
    uint16_t len = 0;

    while (1) {
        loop_cnt++;
        // snprintf(UART2_Tx_buffer,sizeof(UART2_Tx_buffer),"%d th loop \n",loop_cnt);
        if(UART2_Tx_flag)
        {
            UART2_Tx_buffer[0]='$';
            UART2_Tx_buffer[1]='$';
            memcpy(UART2_Tx_buffer+2,&(test1.temp_set),1);
            memcpy(UART2_Tx_buffer+3,&(test1.Bujin_pos),2);
            if(alarm_flag == 1)
            {
                
                UART2_Tx_buffer[5] = '1';
                alarm_flag = 0;
            }
            else
                UART2_Tx_buffer[5] = '0';
            // UART2_Tx_buffer[6]='\0';
            IoTUartWrite(HI_UART_IDX_2, (unsigned char*)UART2_Tx_buffer, 7);
            UART2_Tx_flag = 0;
        }
        // 通过UART1 接收数据 Receive data through UART1
        // IoTUartWrite(HI_UART_IDX_2, (unsigned char*)UART2_Tx_buffer, strlen(UART2_Tx_buffer));
        len = IoTUartRead(HI_UART_IDX_2, UART2_Rx_buffer, 32);
        if (len > 0) {
            UART2_recieve_flag = 1;
            if(UART2_Rx_buffer[0]=='$' && UART2_Rx_buffer[1]=='$')
                memcpy(&temp_now,UART2_Rx_buffer+2,4);
        }
        else
            UART2_recieve_flag = 0;
        usleep(U_SLEEP_TIME);
    }
}

void Uart2ExampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "Uart2Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 5 * 1024; // 任务栈大�?*1024 stack size 5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)Uart2Task, NULL, &attr) == NULL) {
        printf("[UartTask] Failed to create Uart2Task!\n");
    }
}

APP_FEATURE_INIT(Uart2ExampleEntry);