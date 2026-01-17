#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_i2c.h"
#include "wifiiot_i2c_ex.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include <unistd.h>
#include "hi_time.h"
#include "wifiiot_uart.h"
#include "wifiiot_pwm.h"
#include "wifiiot_errno.h"
#include "oled_demo.h"
#include "udp_recv_task.h"
#include "wifiiot_uart.h"
#include "hi_uart.h"
#include "bluetooth.h"
#define UART_TASK_STACK_SIZE 1024 * 8
#define UART_TASK_PRIO 25
#define UART_BUFF_SIZE 1000
char ASR_datas[6];
uint8_t AsrUart_buff[UART_BUFF_SIZE] = {0};
// 初始化GPIO,复用为PWM，注意笔者一开始是想用四路PWM控制四个舵机做分类垃圾桶来着，所以此处初始化了四组PWM。
void Garbage_GPIO_Init(void)
{
    // 初始化GPIO
    GpioInit();
    // //设置GPIO_7引脚复用功能为PWM
    // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_IO_FUNC_GPIO_7_PWM0_OUT);
    // //设置GPIO_8引脚复用功能为PWM
    // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_PWM1_OUT);
    // //设置GPIO_12引脚复用功能为PWM
    // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_12, WIFI_IOT_IO_FUNC_GPIO_12_PWM3_OUT);
    // //设置GPIO_13引脚复用功能为PWM
    // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_13, WIFI_IOT_IO_FUNC_GPIO_13_PWM4_OUT);

    // //设置GPIO_7引脚为输出模式
    // GpioSetDir(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_GPIO_DIR_OUT);
    // //设置GPIO_8引脚为输出模式
    // GpioSetDir(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_GPIO_DIR_OUT);
    // //设置GPIO_12引脚为输出模式
    // GpioSetDir(WIFI_IOT_IO_NAME_GPIO_12, WIFI_IOT_GPIO_DIR_OUT);
    // //设置GPIO_13引脚为输出模式
    // GpioSetDir(WIFI_IOT_IO_NAME_GPIO_13, WIFI_IOT_GPIO_DIR_OUT);

    // //初始化PWM0端口
    // PwmInit(WIFI_IOT_PWM_PORT_PWM0);
    //  //初始化PWM1端口
    // PwmInit(WIFI_IOT_PWM_PORT_PWM1);
    //   //初始化PWM2端口
    // PwmInit(WIFI_IOT_PWM_PORT_PWM3);
    // //初始化PWM3端口
    // PwmInit(WIFI_IOT_PWM_PORT_PWM4);
    // //Initialize uart driver
}

void uart2_send_buff(char *str, hi_u16 len)
{
    hi_u32 ret = 0;
    // UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)datas, strlen(datas));
    ret = hi_uart_write(WIFI_IOT_UART_IDX_1, (uint8_t *)str, len);
    if (ret == HI_ERR_FAILURE)
        printf("uart2 send buff is failed.\n\r");
    else
    {
        printf("uart2 send buff is success.\n\r");
    }
}
void Garbage_Uart_Cmd(char *str)
{
    char *Str;
    unsigned char ID = 255;

    Str = &str[1];  // 定位到指令的数字部分“G1”
    ID = atoi(Str); // 将G后面的字符转换成十进制数据。

    if (strstr((const char *)str, "G") != NULL) // 如果字符串str中包含有“G”
    {
        switch (ID)
        {
        case 1: // 打开风扇
                // step = Open_Alarm;
            printf("Open_Alarm\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "1");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //   PwmStart(WIFI_IOT_PWM_PORT_PWM0, 10000, 50000);
            break;
        case 2: // 关闭风扇
                //	step = Close_Alarm;
            printf("Close_Alarm\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "2");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //  PwmStop(WIFI_IOT_PWM_PORT_PWM0);
            break;
        case 3: // 开灯
                //	step = Kitchen_LED_Open;
            printf("Turn_on_the_lights\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "3");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //  PwmStart(WIFI_IOT_PWM_PORT_PWM4, 30000, 40000);
            break;
        case 4: //  休息模式
                //		step = Kitchen_LED_Close;
            printf("Open_rest_light\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "4");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //  PwmStop(WIFI_IOT_PWM_PORT_PWM4);
            break;
        case 5: // 关灯
                //		step = Living_LED_Open;
            printf("Turn_off_the_lights\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "5");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //         PwmStart(WIFI_IOT_PWM_PORT_PWM3, Livling_LED_Duty, 60000);
            break;
        case 6: // 开门
                //		step = Living_LED_Close;
            printf("Open_the_door\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "6");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //  PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            break;
        case 7: // 关门
                //		step = LED_Add;
                // PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            printf("Close_the_door\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "7");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //  if(Livling_LED_Duty<55000)
            //  Livling_LED_Duty+=10000;
            //  PwmStart(WIFI_IOT_PWM_PORT_PWM3, Livling_LED_Duty, 60000);
            break;
        case 8: // 睡眠模式
                //	step = LED_Reduce;
                //    PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            printf("Sleep_mode\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "8");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //  if(Livling_LED_Duty>=10000)
            //  Livling_LED_Duty-=10000;
            // PwmStart(WIFI_IOT_PWM_PORT_PWM3, Livling_LED_Duty, 60000);
            break;
        case 9: // 关闭睡眠模式
                //	step = LED_Reduce;
                //    PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            printf("Close_Sleep_mode\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "9");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //  if(Livling_LED_Duty>=10000)
            //  Livling_LED_Duty-=10000;
            // PwmStart(WIFI_IOT_PWM_PORT_PWM3, Livling_LED_Duty, 60000);
            break;
        case 10: // 打开加湿器
                 //	step = LED_Reduce;
                 //    PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            printf("Turn on the humidifier\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "10");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //  if(Livling_LED_Duty>=10000)
            //  Livling_LED_Duty-=10000;
            // PwmStart(WIFI_IOT_PWM_PORT_PWM3, Livling_LED_Duty, 60000);
            break;
        case 11: // 关闭加湿器
                 //	step = LED_Reduce;
                 //    PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            printf("Turn off the humidifier\r\n");
            memset(ASR_datas, 0, sizeof(ASR_datas));
            sprintf(ASR_datas, "11");
            uart2_send_buff(ASR_datas, strlen(ASR_datas));
            //  if(Livling_LED_Duty>=10000)
            //  Livling_LED_Duty-=10000;
            // PwmStart(WIFI_IOT_PWM_PORT_PWM3, Livling_LED_Duty, 60000);
            break;
        case 12: // 前进
                 //	step = LED_Reduce;
                 //    PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            printf("Forward\r\n");
            Forward(1000000);
            Stop_motor();
            break;
        case 13: // 后退
                 //	step = LED_Reduce;
            //    PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            printf("Back\r\n");
            Backward(1000000);
            Stop_motor();
            break;
        case 14: // 左转
                 //	step = LED_Reduce;
                 //    PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            printf("Turn left\r\n");
            Turn_left(1000000);
            Stop_motor();
            break;
        case 15: // 右转
                 //	step = LED_Reduce;
                 //    PwmStop(WIFI_IOT_PWM_PORT_PWM3);
            printf("Turn right\r\n");
            Turn_right(1000000);
            Stop_motor();
            break;

        default:
            printf("%s ERROR", str);
            //   step =  WAIT;
            break;
        }
    }
    memset(ASR_datas, 0, sizeof(ASR_datas)); // 清空缓存数据，避免出错。
}
// static const char *data = "Hello, BearPi!\r\n";

void ASR_Init(void)
{

    uint8_t *uart_buff_asr = AsrUart_buff;
    uint32_t ret;
    // 初始化GPIO
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_12, WIFI_IOT_IO_FUNC_GPIO_12_UART2_RXD);
    // 以下代码是配UART的参数，波特率、数据位、停止位

    hi_uart_attribute uart_attr = {

        // baud_rate: 9600
        .baud_rate = 9600,

        // data_bits: 8bits
        .data_bits = 8,
        .stop_bits = 1,
        .parity = 0,
    };

    // Garbage_GPIO_Init();//初始化PWM接口
    ret = hi_uart_init(WIFI_IOT_UART_IDX_2, &uart_attr, NULL);
    if (ret != WIFI_IOT_SUCCESS)
    {
        printf("Failed to init uart2! Err code = %d\n", ret);
        return;
    }
    printf("UART2 Test Start\n");
}

void ASR_Task(void)
{
    while (1)
    {
        printf("=======================================\r\n");
        printf("*************UART2_example**************\r\n");
        printf("=======================================\r\n");

        UartRead(WIFI_IOT_UART_IDX_2, AsrUart_buff, UART_BUFF_SIZE);
        Garbage_Uart_Cmd((char *)AsrUart_buff);

        usleep(500000);
    }
}
