#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include "uart2.h"
#include "udp_demo.h"
#define STACK_SIZE  1024
#define DELAY_US   100000
#define IOT_PWM_PORT_PWM0 0
#define PWM_DUTY_50 (50)
#define PWM_FREQ_4K (4000)
#define BUZZER_WORK_TIME 5

extern char ispee1[10];
extern char ispee2[10];

unsigned char uartReadBuff[2048] = {0};
unsigned int len;
float g_height = 0.0;

void Uart2GpioInit(void)
{
    hi_io_set_func(HI_IO_NAME_GPIO_12, HI_IO_FUNC_GPIO_12_UART2_RXD);
    hi_io_set_func(HI_IO_NAME_GPIO_11, HI_IO_FUNC_GPIO_11_UART2_TXD); //设置复用关系
}

int usr_uart_config(void)
{
    // 初始化UART配置，115200，数据bit为8, 停止位1，奇偶校验为NONE，流控为NONE
    IotUartAttribute g_uart_cfg = {115200, 8, 1, IOT_UART_PARITY_NONE, 500, 500, 0};
    int ret = IoTUartInit(HI_UART_IDX_2, &g_uart_cfg);
    if (ret != 0) {
        printf("uart init fail %d\r\n",ret);
    } 
    return ret;
}

float getHeight(unsigned char *uartReadBuff,unsigned int len)
{
    
    for (int i = 0; i < len; i+=8) {
           char* height_str = strstr(uartReadBuff, "Height = "); 
           if(height_str != NULL)
           {
            float height;
            sscanf(height_str +strlen("Height = "),"%f",&height);
            return ("%.2f\n",height);
           }
        }
        return 0.0;
}


// 1.任务处理函数
void UartDemo_Task(void)
{  

    Uart2GpioInit();
    usr_uart_config();
    for(;;) {
    len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, sizeof(uartReadBuff));
    if (len > 0) { 
        float height = getHeight(uartReadBuff,len);
        g_height = height-10;
        
    }
   if (strcmp(ispee1, "1") == 0 || strcmp(ispee1, "2") == 0 || strcmp(ispee1, "3") == 0) 
    {
        // 执行蜂鸣器工作或其他操作
        IoTPwmStart(IOT_PWM_PORT_PWM0, PWM_DUTY_50, PWM_FREQ_4K);
        printf("ispee1蜂鸣器开始工作\n");
        osDelay(500);
        hi_pwm_stop(IOT_PWM_PORT_PWM0);
        printf("ispee1蜂鸣器停止工作\n");
    }

    if (strcmp(ispee2, "1") == 0 || strcmp(ispee2, "2") == 0 || strcmp(ispee2, "3") == 0) {
        // 执行蜂鸣器工作或其他操作
        IoTPwmStart(IOT_PWM_PORT_PWM0, PWM_DUTY_50, PWM_FREQ_4K);
        printf("ispee2蜂鸣器开始工作\n");
        osDelay(500);
        hi_pwm_stop(IOT_PWM_PORT_PWM0);
        printf("ispee2蜂鸣器停止工作\n");
    }
    osDelay(50);
    }
}

