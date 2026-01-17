#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <hi_types_base.h>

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
#include "sta_mode.h"
#include "car_mpu6050.h"
#include "uart2.h"

#define STACK_SIZE  1024
#define DELAY_US   100000
#define BUTTON_GPIO_PIN HI_IO_NAME_GPIO_8

#define IOT_PWM_PORT_PWM0 0
#define PWM_DUTY_50 (50)
#define PWM_FREQ_4K (4000)
#define BUZZER_WORK_TIME 5

unsigned char uartReadBuff[2048] = {0};
unsigned int len;
float g_height = 0.0;
int g_buttonPressed = 1;  // 按钮按下标志位
extern int ispee;

extern int flagepee;


hi_double data[6] = {0.0};
void Uart2GpioInit(void)
{
    hi_io_set_func(HI_IO_NAME_GPIO_12, HI_IO_FUNC_GPIO_12_UART2_RXD);
    hi_io_set_func(HI_IO_NAME_GPIO_11, HI_IO_FUNC_GPIO_11_UART2_TXD);
     //设置复用关系

    //报警按钮初始化
    IoTGpioInit(HI_IO_NAME_GPIO_8);
    hi_io_set_func(HI_IO_NAME_GPIO_8,HI_IO_FUNC_GPIO_8_GPIO);
    hi_gpio_set_dir(HI_IO_NAME_GPIO_8,HI_GPIO_DIR_IN);
    hi_io_set_pull(HI_IO_NAME_GPIO_8,HI_IO_PULL_UP);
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


void OnButtonPressed(void)
{
    g_buttonPressed = 0;  // 设置按钮按下标志位
    printf("g:%d\n",g_buttonPressed);
}

// 1.任务处理函数
void UartDemo_Task(void)
{  
    Uart2GpioInit();
    usr_uart_config();
    hi_gpio_register_isr_function(HI_IO_NAME_GPIO_8, HI_INT_TYPE_EDGE, HI_GPIO_EDGE_RISE_LEVEL_HIGH, OnButtonPressed, NULL);
    for(;;) {
    len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, sizeof(uartReadBuff));
    Mpu6050_Measure_Do(data);
    // printf("Acceleration (X, Y, Z): %.2lf, %.2lf, %.2lf\n", data[0], data[1], data[2]); 
    if (len > 0) { 
        float height = getHeight(uartReadBuff,len);
        g_height = height - 43.8;
        // printf("Gyroscope (X, Y, Z): %.2lf, %.2lf, %.2lf\n", data[3], data[4], data[5]);
    }
    if(data[2]<-500)
        {
            IoTPwmStart(IOT_PWM_PORT_PWM0,PWM_DUTY_50,PWM_FREQ_4K);
            printf("mpu6050蜂鸣器开始工作\n");
            // 启动定时器，定时停止蜂鸣器工作
            ispee = 1;
            flagepee = 1;
            printf("ispee:%d\n",ispee);
            osDelay(500);
            hi_pwm_stop(IOT_PWM_PORT_PWM0);
            printf("mpu6050蜂鸣器停止工作\n"); 
            ispee = 0;
            printf("ispee:%d\n",ispee);
        }
    if(g_buttonPressed!=1)
    {
        IoTPwmStart(IOT_PWM_PORT_PWM0, PWM_DUTY_50, PWM_FREQ_4K);
        printf("button蜂鸣器开始工作\n");
        ispee = 2;
        flagepee = 2;
        osDelay(500);
        hi_pwm_stop(IOT_PWM_PORT_PWM0);
        printf("button蜂鸣器停止工作\n");
        ispee=0;
        g_buttonPressed = 1;  // 清除按钮按下标志位 
    }
    osDelay(200);
    }
    
}



