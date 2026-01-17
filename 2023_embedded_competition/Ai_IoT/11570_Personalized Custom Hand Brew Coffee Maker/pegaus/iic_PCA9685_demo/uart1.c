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
#include "uart1.h"
#include "spi_HX711.h"

#define U_SLEEP_TIME   100000

// 物联网板->主控板通信结构
// 没有特殊说明，以下全为unsigned char型数据
// 0，1byte：冗余位，当且仅当UART1_Rx_buffer[0:1]=='$$'时才接收数据
// 2 byte 当前模式，分为SLEEP，AWAITING，HUOSHAN，YIDAOLIU，SANDUANSHI，SILIUFA
// 3 byte temp_1(一段水温)
// 4，5 byte water_1(一段水量)
// 6 byte temp_2(二段水温)
// 7，8 byte water_2（二段水量）
// 9 byte temp_3(三段水温)
// 10,11 byte water_3(三段水量)
// 12 byte powder（粉量）
//(float) 13 14 15 16 byte speed (注水速度)
// 17 byte split(分段，仅当四六冲时有意义)

char UART1_Tx_buffer[32];
char UART1_Rx_buffer[32];
uint8_t UART1_recieve_flag = 0;
extern uint32_t weight_raw;
make_coffee_struct coffee_uart1;
uart1_test_struct test1;
extern float initial_weight;
extern float weight_g;
extern uint16_t delta_weight_g_int;
extern flag_Hx711 flag_Hx711_1;
extern short delta_water_weight_set;
extern uint8_t UART2_Tx_flag;

extern float temp_now;
uint16_t time_cnt;
extern float weight_g_diff_filtered;
extern int alarm_flag;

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
        .baudRate = 9600,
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
        UART1_Tx_buffer[0]='$';
        UART1_Tx_buffer[1]='$';
        memcpy(UART1_Tx_buffer+2,&temp_now,4);
        memcpy(UART1_Tx_buffer+6,&delta_weight_g_int,2);
        memcpy(UART1_Tx_buffer+8,&time_cnt,2);
        memcpy(UART1_Tx_buffer+10,&weight_g_diff_filtered,4);
        if(alarm_flag == 1)
        {
            UART1_Tx_buffer[14]='1';
        }
        else
            UART1_Tx_buffer[14]='0';
        snprintf(UART1_Tx_buffer+15,8,"%.2f g\n",(weight_raw/445.0f+17860.0f-38163.0f+365.3f));
        IoTUartWrite(HI_UART_IDX_1, (unsigned char*)UART1_Tx_buffer, 25);
        len = IoTUartRead(HI_UART_IDX_1, UART1_Rx_buffer, 32);
        if (len > 0) {
            
            if(UART1_Rx_buffer[0]=='$' && UART1_Rx_buffer[1]=='$')
            {
                //real code
                UART1_recieve_flag = 1;
                memcpy(&(coffee_uart1.mode),UART1_Rx_buffer+2,1);
                memcpy(&(coffee_uart1.temp_1),UART1_Rx_buffer+3,1);
                memcpy(&(coffee_uart1.water_1),UART1_Rx_buffer+4,2);
                memcpy(&(coffee_uart1.temp_2),UART1_Rx_buffer+6,1);
                memcpy(&(coffee_uart1.water_2),UART1_Rx_buffer+7,2);
                memcpy(&(coffee_uart1.temp_3),UART1_Rx_buffer+9,1);
                memcpy(&(coffee_uart1.water_3),UART1_Rx_buffer+10,2);
                memcpy(&(coffee_uart1.powder),UART1_Rx_buffer+12,1);
                memcpy(&(coffee_uart1.speed),UART1_Rx_buffer+13,4);
                memcpy(&(coffee_uart1.split),UART1_Rx_buffer+17,1);
                printf("Data rcv mode:%d temp_1:%d water_1%d temp_2:%d water_2%d temp_3:%d water_3%d speed:%.2f split %d\n",
                coffee_uart1.mode,coffee_uart1.temp_1,coffee_uart1.water_1,coffee_uart1.temp_2,coffee_uart1.water_2,
                coffee_uart1.temp_3,coffee_uart1.water_3,coffee_uart1.speed,coffee_uart1.split);

                //test code
                // memcpy(&(test1.Duoji1),UART1_Rx_buffer+2,2);
                // memcpy(&(test1.Duoji2),UART1_Rx_buffer+4,2);
                // memcpy(&(test1.Bujin_pos),UART1_Rx_buffer+6,2);
                // memcpy(&(test1.temp_set),UART1_Rx_buffer+8,1);
                // memcpy(&(test1.water_limit),UART1_Rx_buffer+9,2);
                // memcpy(&(test1.water_speed),UART1_Rx_buffer+11,4);
                // UART2_Tx_flag = 1;
                // printf("Duoji1:%d,Duoji2:%d,Bujin_pos:%d,temp_set:%d,water_limit:%d,water_speed:%.2f\n",
                // test1.Duoji1,test1.Duoji2,test1.Bujin_pos,test1.temp_set,test1.water_limit,test1.water_speed);
                // delta_water_weight_set = test1.water_limit;
                // flag_Hx711_1.flag_water_flowing = (UART1_Rx_buffer[15] == '1')?1:0;
                // printf("flag_Hx711_1.flag_water_flowing:%d",flag_Hx711_1.flag_water_flowing);
                // flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                // initial_weight = weight_g;
            }
            else{
                UART1_recieve_flag = 0;
            }
        }
        // else
        //     UART1_recieve_flag = 0;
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