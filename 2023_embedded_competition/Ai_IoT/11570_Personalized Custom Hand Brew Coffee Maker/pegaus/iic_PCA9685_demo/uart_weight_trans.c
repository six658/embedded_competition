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
#include "spi_HX711.h"

#define UART_BUFF_SIZE 32
#define U_SLEEP_TIME   100000

//UART1 TX GPIO0 RX GPIO1
extern uint32_t weight_raw;
extern int16_t hardware_PWM_duty;
extern float weight_g_diff;
char String_wight_OLED[32];
unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
extern unsigned char Duoji1=0;
extern unsigned char duoji2=0;
unsigned char bujin =0;
extern short delta_water_weight_set;
extern flag_Hx711 flag_Hx711_1;
extern float initial_weight;
char last_water_state = 0 ;



void UartGpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的�?�脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的�?�脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void UartConfig(void)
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

static void UartTask(void)
{
    const char *data = "Hello OpenHarmony !!!\n";
    uint32_t count = 0;
    uint32_t len = 0;
    

    // 对UART1的一些初始化 Some initialization of UART1
    UartGpioInit();
    // 对UART1参数的一些配�? Some configurations of UART1 parameters
    UartConfig();

    while (1) {
        // 通过UART1 发送数�? Send data through UART1
        // snprintf(String_wight_OLED,sizeof(String_wight_OLED),"weight: %.2f PWM_duty: %d \n",(weight_raw/-475.0f+17860.0f),hardware_PWM_duty);
        snprintf(String_wight_OLED,sizeof(String_wight_OLED),"weight: %.2f PWM_duty: %d \n",(weight_raw/445.0f+17860.0f-38163.0f+365.3f),hardware_PWM_duty);
        IoTUartWrite(HI_UART_IDX_1, (unsigned char*)String_wight_OLED, strlen(String_wight_OLED));
        // 通过UART1 接收数据 Receive data through UART1
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0) {
            // 把接收到的数�?打印出来 Print the received data
            //printf("Uart Read Data is: [ %d ] %s \r\n", count, uartReadBuff);
            // IoTUartWrite(HI_UART_IDX_1, (unsigned char*)uartReadBuff, strlen(uartReadBuff));
            for(int i=0;i<32;i++)
            {
                //Duoji1 = uartReadBuff[i<31?i+1:0];
                // if(uartReadBuff[i]=='D')
                //     Duoji1 = (i<31)?uartReadBuff[i+1]:0;
                // if(uartReadBuff[i]=='d')
                //     duoji2 = (i<31)?uartReadBuff[i+1]:0;
                // if(uartReadBuff[i]=='b')
                //     bujin = (i<31)?uartReadBuff[i+1]:0;
                // if(uartReadBuff[i]=='w')
                //     memcpy(&delta_water_weight_set,uartReadBuff+i+1,4);
                // if(uartReadBuff[i]=='s')
                //     flag_Hx711_1.flag_water_flowing = (uartReadBuff[i+1] == '1')?1:0;

                if(uartReadBuff[i]=='$'&& uartReadBuff[i+1]=='$')
                {
                    Duoji1 = (i+2<31)?uartReadBuff[i+2]:0;
                    duoji2 = (i+3<31)?uartReadBuff[i+3]:0;
                    bujin = (i+4<31)?uartReadBuff[i+4]:0;
                    if(i+5+2<32) //5,6,位为short
                        memcpy(&delta_water_weight_set,uartReadBuff+i+5,2);
                    flag_Hx711_1.flag_water_flowing = (uartReadBuff[i+7] == '1')?1:0;
                    
                    if(last_water_state == 0 && flag_Hx711_1.flag_water_flowing == 1)
                        initial_weight = weight_raw/445.0f+17860.0f-38163.0f+365.3f;
                    flag_Hx711_1.stop_water_flag = !flag_Hx711_1.flag_water_flowing;
                    snprintf(String_wight_OLED,sizeof(String_wight_OLED),"D:%dd:%db:%ddel:%dini:%.2f\n",Duoji1,duoji2,bujin,delta_water_weight_set,initial_weight);
                    IoTUartWrite(HI_UART_IDX_1, (unsigned char*)String_wight_OLED, strlen(String_wight_OLED));
                    last_water_state = flag_Hx711_1.flag_water_flowing;
                }

            }
            //snprintf(String_wight_OLED,sizeof(String_wight_OLED),"D:%dd:%db:%ddel:%x%x%x%x\n",Duoji1,duoji2,bujin,delta_water_weight_set);
            //IoTUartWrite(HI_UART_IDX_1, (unsigned char*)String_wight_OLED, strlen(String_wight_OLED));
        }
        usleep(U_SLEEP_TIME);
        count++;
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
    attr.stack_size = 5 * 1024; // 任务栈大�?*1024 stack size 5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr) == NULL) {
        printf("[UartTask] Failed to create Uart1Task!\n");
    }
}

APP_FEATURE_INIT(UartExampleEntry);