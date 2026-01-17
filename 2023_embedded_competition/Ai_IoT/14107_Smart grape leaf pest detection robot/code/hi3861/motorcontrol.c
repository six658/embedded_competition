#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "iot_gpio_ex.h"
#include "hi_io.h"
#include "hi_adc.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "hi_time.h"
#define UART_BUFF_SIZE 100
#define U_SLEEP_TIME   100000
//uint16_t motor1A=14;
//uint16_t motor1B=13;
uint16_t motor2A=9;
uint16_t motor2B=10;
uint16_t motor1PWM=5;
uint16_t motor2PWM=8;
uint16_t duoji3=2;
uint16_t motorPOWER=13;
uint16_t motor1PWMMARK=2;//pwm1控制的序号
uint16_t motor2PWMMARK=1;
uint16_t motor1SPEED=30;
uint16_t motor2SPEED=30;
static int GetVoltage1()
{
    unsigned short retaverage;
    unsigned int retleft,retmean,retright;
    hi_u16 dataleft0,dataleft1,dataleft2,dataleft3,dataleft4,dataleft5,dataleft6;

    // 该函数通过使用AdcRead()函数来读取 ADC_CHANNEL_5 的数值存储在data中， 
    // WIFI_IOT_ADC_EQU_MODEL_8 表示8次平均算法模式，
    // WIFI_IOT_ADC_CUR_BAIS_DEFAULT 表示默认的自动识别模式，
    // 最后通过 data * 1.8 * 4 / 4096.0 计算出实际的电压值。
     retright = hi_adc_read(HI_ADC_CHANNEL_0, &dataleft0, HI_ADC_EQU_MODEL_4,HI_ADC_CUR_BAIS_DEFAULT, 0);
     retmean = hi_adc_read(HI_ADC_CHANNEL_3, &dataleft3, HI_ADC_EQU_MODEL_4,HI_ADC_CUR_BAIS_DEFAULT, 0);
     retleft = hi_adc_read(HI_ADC_CHANNEL_5, &dataleft5, HI_ADC_EQU_MODEL_4,HI_ADC_CUR_BAIS_DEFAULT, 0);
    retaverage=(dataleft0*1+dataleft3*100+dataleft5*199)/(dataleft0+dataleft3+dataleft5);
    //100为中间，1-100为导线在传感器右边，100-199为导线在传感器左边
  //  printf("%d\r\n",retaverage);
   // printf("%u\r\n",(unsigned int)dataleft0);
   // printf("%u\r\n",(unsigned int)dataleft1);
   // printf("%u\r\n",(unsigned int)dataleft2);
   // printf("%u\r\n",(unsigned int)dataleft3);
  //  printf("%u\r\n",(unsigned int)dataleft4);
  //  printf("%u\r\n",(unsigned int)dataleft5);
   //   printf("1111111\r\n");
   // printf("%u\r\n",(unsigned int)dataleft6);
    return retaverage;
}
static void MotorTask1(void)
{
const char *data = "Hello OpenHarmony !!!\n";
    uint32_t count = 0;
    uint32_t len = 0;
    static int readtime = 1;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();
    //for(int i = 0; i < 9; i++) {
    //IoTGpioSetOutputVal(duoji3 , IOT_GPIO_VALUE1); 
    //hi_udelay(2500); /* 需自行定义适配调用海思hi_udelay(）*/
    //IoTGpioSetOutputVal(duoji3 , IOT_GPIO_VALUE0); 
    //hi_udelay(17500);
    //}
      //printf("1111111\r\n");
    while (1) {
        // 通过UART1 发送数据 Send data through UART1
        //IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));
        // 通过UART1 接收数据 Receive data through UART1
        static int CONDITION = 0;
        static int count = 5000;
    hi_u16 value;
    while (1) {
        value=GetVoltage1();
      //  MotorLEFT();
     //   usleep(10000);
   if (value>=110&&CONDITION!=1&&readtime==0)
   {
       MotorRIGHT();
       CONDITION=1;
    }
   if (value<=90&&CONDITION!=2&&readtime==0)
    {
       MotorLEFT();
       CONDITION=2;
   }
     if (value>90&&value<110&&CONDITION!=3&&readtime==0)
   {
       MotorFORWARD();
       CONDITION=3;
    }

   len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
   if (len > 0) {
  //          // 把接收到的数据打印出来 Print the received data
          //  printf("Uart Read Data is: [ %d ] %s \r\n", count, uartReadBuff);
         if(uartReadBuff[0]==0x01){Steermotorstop();MotorFORWARD();readtime=0;len=0;}
         if(uartReadBuff[0]==0x02){MotorBACK();readtime=1;len=0;}
         if(uartReadBuff[0]==0x03){MotorLEFT();readtime=1;len=0;}
         if(uartReadBuff[0]==0x04){MotorRIGHT();readtime=1;len=0;}
         if(uartReadBuff[0]==0x05){MotorSTOP();Steermotorstart();readtime=1;len=0;}

     }
           }
       
    }
}
//平台前退
void MotorFORWARD(viod)
{
    //IoTGpioSetOutputVal(motor1A, 1);   
   // IoTGpioSetOutputVal(motor1B, 0);
    IoTGpioSetOutputVal(motor2A, 1);
    IoTGpioSetOutputVal(motor2B, 0);
    IoTGpioSetOutputVal(motorPOWER, 1);
    //IoTPwmStop(motor1PWMMARK);
    //IoTPwmStop(motor2PWMMARK);
    //usleep(10*1000);//1ms=1*1000
    IoTPwmStart(motor1PWMMARK, motor1SPEED, 4000);
    IoTPwmStart(motor2PWMMARK, motor2SPEED, 4000);
}
//平台后退
void MotorBACK(viod)
{
   // IoTGpioSetOutputVal(motor1A, 0);   
    //IoTGpioSetOutputVal(motor1B, 1);
    IoTGpioSetOutputVal(motor2A, 0);
    IoTGpioSetOutputVal(motor2B, 1);
    IoTGpioSetOutputVal(motorPOWER, 1);
    IoTPwmStop(motor1PWMMARK);
    IoTPwmStop(motor2PWMMARK);
    usleep(100*1000);//1ms=1*1000
    IoTPwmStart(motor1PWMMARK, motor1SPEED, 4000);
    IoTPwmStart(motor2PWMMARK, motor2SPEED, 4000);
}
//平台左转
void MotorRIGHT(viod)
{
   // IoTGpioSetOutputVal(motor1A, 1);   
   // IoTGpioSetOutputVal(motor1B, 0);
    IoTGpioSetOutputVal(motor2A, 1);
    IoTGpioSetOutputVal(motor2B, 0);
    //IoTGpioSetOutputVal(motorPOWER, 1);
    //IoTPwmStop(motor1PWMMARK);
   // IoTPwmStop(motor2PWMMARK);
   // usleep(10*1000);//1ms=1*1000
    IoTPwmStart(motor1PWMMARK, motor2SPEED/3, 4000);
    IoTPwmStart(motor2PWMMARK, motor1SPEED, 4000);
}
//平台右转
void MotorLEFT(viod)
{
   // IoTGpioSetOutputVal(motor1A, 1);   
   // IoTGpioSetOutputVal(motor1B, 0);
    IoTGpioSetOutputVal(motor2A, 1);
    IoTGpioSetOutputVal(motor2B, 0);
    //IoTGpioSetOutputVal(motorPOWER, 1);
   // IoTPwmStop(motor1PWMMARK);
   // IoTPwmStop(motor2PWMMARK);
   // usleep(10*1000);//1ms=1*1000
    IoTPwmStart(motor1PWMMARK, motor1SPEED, 4000);
    IoTPwmStart(motor2PWMMARK, motor2SPEED/3, 4000);
}
//平台停止
void MotorSTOP(viod)
{
    //IoTGpioSetOutputVal(motor1A, 0);   
   // IoTGpioSetOutputVal(motor1B, 0);
    IoTGpioSetOutputVal(motor2A, 0);
    IoTGpioSetOutputVal(motor2B, 0);
  //  IoTGpioSetOutputVal(motorPOWER, 0);
    IoTPwmStop(motor1PWMMARK);
    IoTPwmStop(motor2PWMMARK);
    usleep(10*1000);//1ms=1*1000
}
void Steermotorstart(void)
{
for(int i = 0; i < 9; i++) {
IoTGpioSetOutputVal(duoji3 , IOT_GPIO_VALUE1); 
hi_udelay(2500); /* 需自行定义适配调用海思hi_udelay(）*/
IoTGpioSetOutputVal(duoji3 , IOT_GPIO_VALUE0); 
hi_udelay(17500);
}
}
void Steermotorstop(void)
{
for(int i = 0; i < 9; i++) {
IoTGpioSetOutputVal(duoji3 , IOT_GPIO_VALUE1); 
hi_udelay(1500); /* 需自行定义适配调用海思hi_udelay(）*/
IoTGpioSetOutputVal(duoji3 , IOT_GPIO_VALUE0); 
hi_udelay(18500);
}
}

void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 115200，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 115200, data bit is 8, stop bit is 1, parity is NONE */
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

static void LedExampleEntry(void)
{
    IoTGpioInit(motor2A);
     IoTGpioInit(motor2B);
    IoTGpioInit(motor1PWM);
    IoTGpioInit(motor2PWM);
    IoTGpioInit(duoji3);
     IoTGpioInit(motorPOWER);
   // IoTGpioSetDir(motor1A, IOT_GPIO_DIR_OUT);
   // IoTGpioSetDir(motor1B, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(motor2A, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(motor2B, IOT_GPIO_DIR_OUT);//1-输出 0-输入
    IoTGpioSetDir(motor1PWM, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(motor2PWM, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(duoji3, IOT_GPIO_DIR_OUT);
   IoTGpioSetDir(motorPOWER, IOT_GPIO_DIR_OUT);

   // IoSetFunc(motor1A,0);//gpio
   // IoSetFunc(motor1B,0);
    IoSetFunc(motor2A,0);
    IoSetFunc(motor2B,0);
    IoSetFunc(motor1PWM,5);//pwm
    IoSetFunc(motor2PWM,5);
    IoSetFunc(duoji3,0);
    //  IoTGpioSetOutputVal(motor1A, 0);   
   //  IoTGpioSetOutputVal(motor1B, 0);
    IoTGpioSetOutputVal(motor2A, 0);
    IoTGpioSetOutputVal(motor2B, 0);
    IoTGpioSetOutputVal(duoji3, 0);
   // IoTGpioSetOutputVal(motor1PWM,0); //0-低 1-高
   // IoTGpioSetOutputVal(motor2PWM, 0);
    IoTGpioSetOutputVal(motorPOWER, 1);//使能端
    IoTPwmInit(motor1PWMMARK);
    IoTPwmInit(motor2PWMMARK);
    IoTGpioInit(IOT_IO_NAME_GPIO_7);
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_7, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_11, IOT_GPIO_DIR_IN);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_12, IOT_GPIO_DIR_IN);
    hi_io_set_func(IOT_IO_NAME_GPIO_7, HI_IO_FUNC_GPIO_7_GPIO);
    hi_io_set_func(IOT_IO_NAME_GPIO_11, HI_IO_FUNC_GPIO_11_GPIO);
    hi_io_set_func(IOT_IO_NAME_GPIO_12, HI_IO_FUNC_GPIO_12_GPIO);
   // IoTGpioSetOutputVal(motor1A, 0);   
   // IoTGpioSetOutputVal(motor1B, 0);
    osThreadAttr_t attr;

    attr.name = "MotorTask1";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 5*1024;
    attr.priority = 25;

    if (osThreadNew((osThreadFunc_t)MotorTask1, NULL, &attr) == NULL)
    {
        printf("Falied to create LedTask!\n");
    }
}

SYS_RUN(LedExampleEntry);