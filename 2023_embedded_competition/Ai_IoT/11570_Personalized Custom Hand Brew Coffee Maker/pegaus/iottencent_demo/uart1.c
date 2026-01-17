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
#include "cloud_string_decode.h"

#define U_SLEEP_TIME   100000

char UART1_Tx_buffer[32];
char UART1_Rx_buffer[32];
uint8_t UART1_recieve_flag = 0;
uint8_t uart1_recieve_num = 0;
uint8_t uart1_recieved_person = 0;
uint8_t flag_uart1_recieved_person = 0;
extern make_coffee_struct decode_buffer;
extern uint8_t UART2_Tx_flag;

void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的�?�脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的�?�脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初�?�化UART配置，波特率 9600，数据bit�?8,停�??�?1，�?�偶校验为NONE */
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

static void Uart1Task(void)
{
    // const char *data = "Hello OpenHarmony !!!\n";
    // uint32_t count = 0;
    // uint32_t len = 0;
    

    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配�? Some configurations of UART1 parameters
    Uart1Config();

    uint8_t loop_cnt = 0;
    uint16_t len = 0;

    while (1) {
        loop_cnt++;
        snprintf(UART1_Tx_buffer,sizeof(UART1_Tx_buffer),"%d th loop \n",loop_cnt);
        UART1_Tx_buffer[0]='$';
        UART1_Tx_buffer[1]='$';
        for(int i = 2;i<18;i++)
        {
            UART1_Tx_buffer[i]=i-2;
        }
        IoTUartWrite(HI_UART_IDX_1, (unsigned char*)UART1_Tx_buffer, 18);
        // 通过UART1 接收数据 Receive data through UART1
        len = IoTUartRead(HI_UART_IDX_1, UART1_Rx_buffer, 32);
        if (len > 0) {
            // uart1_recieve_num = UART1_Rx_buffer[0];
            
            // UART1_Rx_buffer[len+1]='\0';
            if( UART1_Rx_buffer[1]==85)
            {
                
                UART1_recieve_flag = 1;
                uart1_recieved_person = UART1_Rx_buffer[5];
                if(uart1_recieved_person == 1)
                {
                    decode_buffer.mode = 1;
                    decode_buffer.powder = 25;
                    decode_buffer.speed = 3.5;
                    decode_buffer.split = 0;
                    decode_buffer.temp_1 = 88;
                    decode_buffer.water_1 = 200;
                    UART2_Tx_flag = 1;
                }
                if(uart1_recieved_person == 2)
                {
                    decode_buffer.mode = 4;
                    decode_buffer.powder = 20;
                    decode_buffer.speed = 3;
                    decode_buffer.split = 5;
                    decode_buffer.temp_1 = 88;
                    decode_buffer.water_1 = 250;
                    UART2_Tx_flag = 1;
                }
            }
        }
        else
            UART1_recieve_flag = 0;
        usleep(U_SLEEP_TIME);
    }
}

void Uart1ExampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "Uart1Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 5 * 1024; // 任务栈大�?*1024 stack size 5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)Uart1Task, NULL, &attr) == NULL) {
        printf("[UartTask] Failed to create Uart1Task!\n");
    }
}

APP_FEATURE_INIT(Uart1ExampleEntry);