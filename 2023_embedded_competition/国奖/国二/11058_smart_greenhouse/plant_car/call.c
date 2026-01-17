#include <stdio.h>
#include <unistd.h>
#include "iot_pwm.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include <string.h>
#include "iot_gpio_ex.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include <string.h>
#include "net_demo.h"
#include "net_params.h"
#include "wifi_connecter.h"
#include "call.h"

extern float out;
extern uint8_t temp;
extern uint32_t counters_9; 
extern uint32_t counters_10;
extern uint8_t State,Status[3];
extern uint8_t Num1;
extern uint8_t n;

void GPIO8_Init(void)
{
    IoTGpioInit(8);
     IoTGpioSetDir(8, IOT_GPIO_DIR_OUT); 
}

void PWM_Init(void)
{
    IoTGpioInit(7);
    IoSetFunc(7, IOT_IO_FUNC_GPIO_7_PWM0_OUT);
    IoTGpioSetDir(7, IOT_GPIO_DIR_OUT);
    IoTPwmInit(0);

    IoTGpioInit(6);
    IoSetFunc(6, IOT_IO_FUNC_GPIO_6_PWM3_OUT);
    IoTGpioSetDir(6, IOT_GPIO_DIR_OUT);
    IoTPwmInit(3);

    IoTGpioInit(13);
    IoSetFunc(13, IOT_IO_FUNC_GPIO_13_PWM4_OUT);
    IoTGpioSetDir(13, IOT_GPIO_DIR_OUT);
    IoTPwmInit(4);

    IoTGpioInit(14);
    IoSetFunc(14, IOT_IO_FUNC_GPIO_14_PWM5_OUT);
    IoTGpioSetDir(14, IOT_GPIO_DIR_OUT);
    IoTPwmInit(5);
}

void Uart2GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
}

void Uart2Config(void)
{
    uint32_t ret;
 
    IotUartAttribute uart_attr2 = {
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uart_attr2);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart2 Falied Error No : %d\n", ret);
        return;
    }
}

void Place_Measure1()          //位置1
{
    if(Num1==1||counters_9>800)
        {
            printf("ss\n");
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE1);
            usleep(2000000);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
            State=1;
        } 
        else{
              IoTPwmStart(3, out, PWM_FREQ);//正
              IoTPwmStart(5, 65, PWM_FREQ);//正
              IoTPwmStart(4, 0, PWM_FREQ);//反
              IoTPwmStart(0, 0, PWM_FREQ);//反    
        }
}

void Place_Measure2()          //位置2
{
    if(Num1==1||counters_9>2000)
        {
            printf("x");
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE1);
            usleep(2000000);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
            State=2;
        } 
        else{
              IoTPwmStart(3, out, PWM_FREQ);//正
              IoTPwmStart(5, 65, PWM_FREQ);//正
              IoTPwmStart(4, 0, PWM_FREQ);//反
              IoTPwmStart(0, 0, PWM_FREQ);//反    
        }
}

void Place_Measure3()          //位置3
{
    if(Num1==1||counters_9>3500)
        {
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE1);
            usleep(2000000);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
            State=3;
        } 
        else{
              IoTPwmStart(3, out, PWM_FREQ);//正
              IoTPwmStart(5, 65, PWM_FREQ);//正
              IoTPwmStart(4, 0, PWM_FREQ);//反
              IoTPwmStart(0, 0, PWM_FREQ);//反    
        }
}

void Move()          //测高
{
    if(Num1==1||counters_9>3500)
        {
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            usleep(100);
            State=4;
        } 
        else{
              IoTPwmStart(3, out, PWM_FREQ);//正
              IoTPwmStart(5, 65, PWM_FREQ);//正
              IoTPwmStart(4, 0, PWM_FREQ);//反
              IoTPwmStart(0, 0, PWM_FREQ);//反    
        }
}

reverse_first()      //倒车函数
{
        IoTPwmStart(3, 0, PWM_FREQ);//正
        IoTPwmStart(5, 0, PWM_FREQ);//正
        IoTPwmStart(4, 65, PWM_FREQ);//反
        IoTPwmStart(0, out, PWM_FREQ);//反 
} 

void soil_judge() //0是干，1是湿
{
   if(Status[0]==1)              //第一块干
    { 
        while(1){
            Place_Measure1();
            if(State==1)
            {
                break;
            }  
        }      
    }

      if(Status[1]==1)            //只有第二块干
      {
        printf("111");
          while(1){
            Place_Measure2();
             if(State==2)
            {
                break;
            }
        }
       
      }

    if(Status[2]==1)               //只有第三块干
    {
         while(1){
            Place_Measure3();
            if(State==3)
            {
                break;
            }
        }
        
    }

    if(Status[2]==2)               //测高
    {
         while(1){
            Move();
            if(State==4)
            {
                break;
            }
        }
        State=0;
    }
    while(1)
    {
        n=1;
        printf("Num:%d\n",Num1);
        reverse_first();          
        /*第一块*/   
        if(Num1==2&&Status[0]==1&&Status[1]==0&&Status[2]==0)
        {
            Num1=0;
            temp=0;
            counters_9=0;
            counters_10=0;
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            break;
        }
        /*第二块*/
        if(Num1==2&&Status[0]==0&&Status[1]==1&&Status[2]==0)
        {
            Num1=0;
            temp=0;
            counters_9=0;
            counters_10=0;
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            break;
        }
        /*第三块*/
        if(Num1==2&&Status[0]==0&&Status[1]==0&&Status[2]==1)
        {
            Num1=0;
            temp=0;
            counters_9=0;
            counters_10=0;
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            break;
        }
        /*第一块和第二块*/
        if(Num1==2&&Status[0]==1&&Status[1]==1&&Status[2]==0)
        {
            Num1=0;
            temp=0;
            counters_9=0;
            counters_10=0;
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            break;
        }
        /*第一块和第三块*/
        if(Num1==2&&Status[0]==1&&Status[1]==0&&Status[2]==1)
        {
            Num1=0;
            temp=0;
            counters_9=0;
            counters_10=0;
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            break;
        }
        /*第二块和第三块*/
        if(Num1==2&&Status[0]==0&&Status[1]==1&&Status[2]==1)
        {
            Num1=0;
            temp=0;
            counters_9=0;
            counters_10=0;
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            break;
        }
        /*第一、二、三块*/
         if(Num1==2&&Status[0]==1&&Status[1]==1&&Status[2]==1)  
        {
            Num1=0;
            temp=0;
            counters_9=0;
            counters_10=0;
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            break;
        }
        /*测高*/
        if(Num1==2&&Status[2]==2&&Status[1]==0&&Status[0]==0)
        {
            Num1=0;
            temp=0;
            counters_9=0;
            counters_10=0;
            IoTPwmStop(3);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            break;
        }
    }
    printf("1\n");
}

void Compare(void)
{
     Status[2]=temp/4;
     Status[1]=(temp%4)/2;
     Status[0]=(temp%4)%2;
}

