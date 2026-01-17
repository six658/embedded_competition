#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "hi_io.h" 
#include "hi_uart.h"
#include "bluetooth.h"
#define Circle_time 1000000
hi_u8 Mrobot[20] = {0};

void Motor_Init(void)
{
    GpioInit();
    
     IoSetFunc(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_IO_FUNC_GPIO_9_GPIO);
     IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
      IoSetFunc(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_IO_FUNC_GPIO_7_GPIO);
       IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    IoSetPull(WIFI_IOT_IO_NAME_GPIO_9,WIFI_IOT_IO_PULL_DOWN);
     IoSetPull(WIFI_IOT_IO_NAME_GPIO_10,WIFI_IOT_IO_PULL_DOWN);
      IoSetPull(WIFI_IOT_IO_NAME_GPIO_8,WIFI_IOT_IO_PULL_DOWN);
       IoSetPull(WIFI_IOT_IO_NAME_GPIO_7,WIFI_IOT_IO_PULL_DOWN);
    // hi_io_set_func(IN1, HI_IO_FUNC_GPIO_5_GPIO);
    // hi_io_set_func(IN2, HI_IO_FUNC_GPIO_6_GPIO);
    // hi_io_set_func(IN3, HI_IO_FUNC_GPIO_7_GPIO);
    // hi_io_set_func(IN4, HI_IO_FUNC_GPIO_8_GPIO);
    // hi_io_set_pull(HI_IO_NAME_GPIO_5, HI_IO_PULL_DOWN);
    // hi_io_set_pull(HI_IO_NAME_GPIO_6, HI_IO_PULL_DOWN);
    // hi_io_set_pull(HI_IO_NAME_GPIO_7, HI_IO_PULL_DOWN);
    // hi_io_set_pull(HI_IO_NAME_GPIO_8, HI_IO_PULL_DOWN);
    GpioSetDir( WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir( WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir( WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_GPIO_DIR_OUT);
    GpioSetDir( WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_GPIO_DIR_OUT);
    // IoTGpioSetDir(IN1, IOT_GPIO_DIR_OUT);
    // IoTGpioSetDir(IN2, IOT_GPIO_DIR_OUT);
    // IoTGpioSetDir(IN3, IOT_GPIO_DIR_OUT);
    // IoTGpioSetDir(IN4, IOT_GPIO_DIR_OUT);

    // motor init stop
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_10,WIFI_IOT_GPIO_VALUE0);
    
    // IoTGpioSetOutputVal(IN1, IOT_GPIO_VALUE0);
    // IoTGpioSetOutputVal(IN2, IOT_GPIO_VALUE0);
    // IoTGpioSetOutputVal(IN3, IOT_GPIO_VALUE0);
    // IoTGpioSetOutputVal(IN4, IOT_GPIO_VALUE0);
}
void Turn_left(unsigned int circle_time)
{
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8,WIFI_IOT_GPIO_VALUE1);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_10,WIFI_IOT_GPIO_VALUE1);
    
    // IoTGpioSetOutputVal(IN1, IOT_GPIO_VALUE0);
    // IoTGpioSetOutputVal(IN2, IOT_GPIO_VALUE1);
    // IoTGpioSetOutputVal(IN3, IOT_GPIO_VALUE0);
    // IoTGpioSetOutputVal(IN4, IOT_GPIO_VALUE1);
    usleep(circle_time);
}

void Turn_right(unsigned int circle_time)
{  
    
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7,WIFI_IOT_GPIO_VALUE1);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9,WIFI_IOT_GPIO_VALUE1);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_10,WIFI_IOT_GPIO_VALUE0);
    
    
    // IoTGpioSetOutputVal(IN1, IOT_GPIO_VALUE1);
    // IoTGpioSetOutputVal(IN2, IOT_GPIO_VALUE0);
    // IoTGpioSetOutputVal(IN3, IOT_GPIO_VALUE1);
    // IoTGpioSetOutputVal(IN4, IOT_GPIO_VALUE0);
    usleep(circle_time);
}

void Forward(unsigned int circle_time)
{   
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8,WIFI_IOT_GPIO_VALUE1);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9,WIFI_IOT_GPIO_VALUE1);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_10,WIFI_IOT_GPIO_VALUE0);    
    
    // IoTGpioSetOutputVal(IN1, IOT_GPIO_VALUE0);
    // IoTGpioSetOutputVal(IN2, IOT_GPIO_VALUE1);
    // IoTGpioSetOutputVal(IN3, IOT_GPIO_VALUE1);
    // IoTGpioSetOutputVal(IN4, IOT_GPIO_VALUE0);
    usleep(circle_time);
}

void Backward(unsigned int circle_time)
{
   GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7,WIFI_IOT_GPIO_VALUE1);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_10,WIFI_IOT_GPIO_VALUE1);
    
    // IoTGpioSetOutputVal(IN1, IOT_GPIO_VALUE1);
    // IoTGpioSetOutputVal(IN2, IOT_GPIO_VALUE0);
    // IoTGpioSetOutputVal(IN3, IOT_GPIO_VALUE0);
    // IoTGpioSetOutputVal(IN4, IOT_GPIO_VALUE1);
    usleep(circle_time);
}

void Circle(unsigned int circle_time)
{
     GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7,WIFI_IOT_GPIO_VALUE1);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9,WIFI_IOT_GPIO_VALUE1);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_10,WIFI_IOT_GPIO_VALUE0);
//    IoTGpioSetOutputVal(IN1, IOT_GPIO_VALUE1);
//     IoTGpioSetOutputVal(IN2, IOT_GPIO_VALUE0);
//     IoTGpioSetOutputVal(IN3, IOT_GPIO_VALUE1);
//     IoTGpioSetOutputVal(IN4, IOT_GPIO_VALUE0);
    usleep(circle_time);
    usleep(circle_time);
}

void Stop_motor(void)
{
    // motor init stop
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_7,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_9,WIFI_IOT_GPIO_VALUE0);
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_10,WIFI_IOT_GPIO_VALUE0);
    
}

int ID = 0;
// static void SpeakerCtrMRobot(void)
// {
//     switch (ID)
//     {
//     case 1:
//     {
//         printf("左转\r\n");
//         Turn_left(Circle_time);
//         Stop_motor();
//         return;
//     }
//     case 2:
//     {
//         printf("右转\r\n");
//         Turn_right(Circle_time);
//       //  Stop_motor();
//         return;
//     }
//     case 3:
//     {
//         printf("过来\r\n");
//        Forward(Circle_time);
//         Stop_motor();
//         return;
//     }
//     case 4:
//     {
//         printf("退下\r\n");
//        Backward(Circle_time);
//        Stop_motor();
//         return;
//     }
//     case 5:
//     {
//         printf("转圈\r\n");
//        Circle(Circle_time);
//        Stop_motor();
//         return;
//     }
//     default:
//     {
//         return;
//     }
//     }
// }
void *MRobotTask(const char *arg)
{
    (void)arg;
    int ret;
    while (1)
    {
    
        ret = hi_uart_read_timeout(HI_UART_IDX_1, Mrobot, sizeof(Mrobot), 1000); //限时读取 防堵塞(Mrobot, 5);
        printf("ret bluetooth read:  %d \n", ret);
        printf("udp recv data is \" %s \".\n\r", Mrobot);
        ID = atoi((char *)Mrobot);
         printf("udp recv data is \" %d \".\n\r",ID);                        
       // printf("ret bluetooth read:  %s \n", Mrobot[2]);
        // printf("sut032mrobot:%0x \n", sut032mrobot);
     
        osDelay(200);
    }
}