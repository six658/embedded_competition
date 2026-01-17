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
#include "PID.h"

#define LED_TASK_GPIO    9
#define IOT_GPIO_KEY     5
#define DELAY_TICKS_30  (30)
#define LED_TASK_STACK_SIZE 512
#define LED_TASK_PRIO   (25)
#define GPIO_HIGH       (1)
#define GPIO_LOW        (0)

#define STACK_SIZE      (1024)
#define DELAY_TICKS_100 (100)
#define TEST_TIMES      (3)

#define LED_GPIO 2
#define THREAD_STACK_SIZE (1024 * 4)
#define THREAD_PRIO 25

#define PWM_CHANGE_TIMES 100
#define PWM_FREQ 40000
#define PWM_DELAY_10US 10

#define UART_BUFF_SIZE 100
#define U_SLEEP_TIME   100000
#define Pai 3.14
 
 osThreadId_t HC05;
osThreadId_t motor;
 unsigned char atom_humid_buff[1] = {0x55};
 uint16_t buff;
 uint32_t count = 0;
 uint32_t len = 0;
 unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
unsigned char uartReadBuff1[UART_BUFF_SIZE] = {5};
 unsigned char Position=0;
unsigned char C;

uint32_t counters_9=0;
uint32_t counters_10=0;

float Sv;    //用户设定值
float Pv;    //当前的值
float Kp;    //比例系数
float T;     //PID的计算周期-采样周期
float Ti;    //积分时间常数
float Td;    //微分系数
float Ek;    //本次偏差
float Ek_1;  //上次偏差
float SEk;   //历史偏差之和
float out0=70.0;
float out;
static uint32_t C10ms;
uint16_t Min[3]={260,180,50},Max[3]={290,220,100};
uint8_t i;
uint8_t State,Status[3]={0};
uint8_t Soil1,Soil2,Soil3;

static void OnButtonPressed_9(void)
{
   counters_9++;
   printf("counters9=%d\n",counters_9);
}

static void OnButtonPressed_10(void)
{
    
   counters_10++;
  
  // printf("counters=%d",counters_10);
}

static void GPIO8_Init(void)
{
    IoTGpioInit(8);
     IoTGpioSetDir(8, IOT_GPIO_DIR_OUT); 
}

static void pid_Init()
{
    Sv=70.0;   //用户设定值
    Kp=1;
    T=50;  //计算周期1000ms
    Ti=50000;   //积分时间5000ms
    Td=120;   //微分时间1200ms 
}

static void pid_Calc()
{    
      float DEk;
      float IT,KI,DT,KD;
      float IOUT,POUT,Dout;
      
      if(C10ms<T/10)    //计算时间没到
      {
        return;
      }
      Ek=Sv-Pv;  //当前偏差
      SEk+=Ek;       //总偏差
      DEk=Ek-Ek_1;   //最近两次偏差之差
      
      POUT=Kp*Ek;    //比例环节输出结果

      IT=T/Ti;
      KI=Kp*IT;          //积分系数
      IOUT=SEk*KI;       //积分环节输出结果

      DT=Td/T;
      KD=Kp*DT;          //微分系数
      Dout=KD*DEk;           //微分输出

      out=POUT+IOUT+Dout+out0;    //输出占空比
      
      Ek_1=Ek;       //更新偏差 
      C10ms=0;           //清零
}

static void PWM_Init(void)
{
    IoTGpioInit(7);
    IoSetFunc(7, IOT_IO_FUNC_GPIO_7_PWM0_OUT);
    IoTGpioSetDir(7, IOT_GPIO_DIR_OUT);
    IoTPwmInit(0);

    IoTGpioInit(2);
    IoSetFunc(2, IOT_IO_FUNC_GPIO_2_PWM2_OUT);
    IoTGpioSetDir(2, IOT_GPIO_DIR_OUT);
    IoTPwmInit(2);

    IoTGpioInit(13);
    IoSetFunc(13, IOT_IO_FUNC_GPIO_13_PWM4_OUT);
    IoTGpioSetDir(13, IOT_GPIO_DIR_OUT);
    IoTPwmInit(4);

    IoTGpioInit(14);
    IoSetFunc(14, IOT_IO_FUNC_GPIO_14_PWM5_OUT);
    IoTGpioSetDir(14, IOT_GPIO_DIR_OUT);
    IoTPwmInit(5);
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

void Uart2GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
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

unsigned char Position_Measure()
{
    uint8_t ret=IoTUartWrite(HI_UART_IDX_2, (unsigned char*)atom_humid_buff, 1);
        
        len=0;
        
        /**/len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE);
       
        if (len > 0) {
            // 把接收到的数据打印出来 Print the received data
            printf("Uart Read Data is: [ %d ] %ld \r\n", count, uartReadBuff[0]*256+uartReadBuff[1]);
            buff=uartReadBuff[0]*256+uartReadBuff[1];
            return buff;
        }
        count++;
}

void cb_timeout_periodic()
{
  Pv=Position_Measure();

}

void timer_periodic(void)
{
    osTimerId_t periodic_tid = osTimerNew(cb_timeout_periodic, osTimerPeriodic, NULL, NULL);
    if (periodic_tid == NULL) {
        printf("[Timer Test] osTimerNew(periodic timer) failed.\r\n");
        return;
    } else {
        printf("[Timer Test] osTimerNew(periodic timer) success, tid: %p.\r\n", periodic_tid);
    }
    osStatus_t status = osTimerStart(periodic_tid, 1);
    if (status != osOK) {
        printf("[Timer Test] osTimerStart(periodic timer) failed.\r\n");
        return;
    } else {
        printf("[Timer Test] osTimerStart(periodic timer) success, wait a while and stop.\r\n");
    }
}

void Place_Measure1()          //位置1
{
    if(counters_9>800)
        {
            printf("ss\n");
            IoTPwmStop(2);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE1);
            usleep(3000000);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
            buff=0;
            State=1;
           
        } 
        else{
              IoTPwmStart(2, 65, PWM_FREQ);//正
              IoTPwmStart(5, 65, PWM_FREQ);//正
              IoTPwmStart(4, 0, PWM_FREQ);//反
              IoTPwmStart(0, 0, PWM_FREQ);//反    
        }
}

void Place_Measure2()          //位置2
{
    if(counters_9>2000)
        {
            IoTPwmStop(2);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE1);
            usleep(3000000);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
            buff=0;
            State=2;
           
        } 
        else{
              IoTPwmStart(2, 65, PWM_FREQ);//正
              IoTPwmStart(5, 65, PWM_FREQ);//正
              IoTPwmStart(4, 0, PWM_FREQ);//反
              IoTPwmStart(0, 0, PWM_FREQ);//反    
        }
}

void Place_Measure3()          //位置3
{
    if(counters_9>3500)
        {
            IoTPwmStop(2);
            IoTPwmStop(4);
            IoTPwmStop(5);
            IoTPwmStop(0);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE1);
            usleep(3000000);
            IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
            buff=0;
            State=3;
           
        } 
        else{
              IoTPwmStart(2, 65, PWM_FREQ);//正
              IoTPwmStart(5, 65, PWM_FREQ);//正
              IoTPwmStart(4, 0, PWM_FREQ);//反
              IoTPwmStart(0, 0, PWM_FREQ);//反    
        }
}

void reverse_first()      //倒车函数
{

    if(counters_9!=0)
    {
        IoTPwmStart(2, 0, PWM_FREQ);//正
    IoTPwmStart(5, 0, PWM_FREQ);//正
    IoTPwmStart(4, 65, PWM_FREQ);//反
    IoTPwmStart(0, 65, PWM_FREQ);//反 
    }else{
         IoTGpioSetOutputVal(8, IOT_GPIO_VALUE0);
        IoTPwmStop(2);
         IoTPwmStop(4);
      IoTPwmStop(5);
     IoTPwmStop(0);
    }   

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
        State=0;
        }
        while(counters_9)
    {
        //counters_9--;
       
        reverse_first();
        if(counters_9>1600&&Status[0]==1&&Status[1]==0&&Status[2]==0)
        {
               break;
        }
        if(counters_9>4000&&Status[0]==0&&Status[1]==1&&Status[2]==0)
        {
               break;
        }
        if(counters_9>7000&&Status[0]==0&&Status[1]==0&&Status[2]==1)
        {
               break;
        }
        if(counters_9>4000&&Status[0]==1&&Status[1]==1&&Status[2]==0)
        {
               break;
        }
        if(counters_9>7000&&Status[0]==1&&Status[1]==0&&Status[2]==1)
        {
               break;
        }
        if(counters_9>7000&&Status[0]==0&&Status[1]==1&&Status[2]==1)
        {
               break;
        }
         if(counters_9>7000&&Status[0]==1&&Status[1]==1&&Status[2]==1)
        {
               break;
        }
        
    }
    printf("1");
    
    /*if(buff>330)
    {
        IoTPwmStop(2);
         IoTPwmStop(4);
      IoTPwmStop(5);
     IoTPwmStop(0);
    }*/
    }

void Compare(void)
{
     Status[2]=uartReadBuff1[0]/4;
     Status[1]=(uartReadBuff1[0]%4)/2;
    Status[0]=(uartReadBuff1[0]%4)%2;
   
}

static void LedExampleEntry(void)        //9,10端口编码器
{
    osThreadAttr_t attr;
 
    IoTGpioInit(10);
    hi_io_set_func(10, 0);
    IoTGpioSetDir(10, IOT_GPIO_DIR_IN);
    hi_io_set_pull(10, GPIO_HIGH);

    IoTGpioInit(9);
    hi_io_set_func(9, 0);
    IoTGpioSetDir(9, IOT_GPIO_DIR_IN);
    hi_io_set_pull(9, GPIO_HIGH);

    
     IoTGpioUnregisterIsrFunc(9);
    IoTGpioUnregisterIsrFunc(10);

    IoTGpioRegisterIsrFunc(9, IOT_INT_TYPE_EDGE,
        IOT_GPIO_EDGE_FALL_LEVEL_LOW,
        OnButtonPressed_9, NULL);

    IoTGpioRegisterIsrFunc(10, IOT_INT_TYPE_EDGE,
        IOT_GPIO_EDGE_FALL_LEVEL_LOW,
        OnButtonPressed_10, NULL);

}

void Speed_motor(void) 
{
    uint16_t Distance[1]={0x55};
  
    PWM_Init();
    Uart2GpioInit();
   GPIO8_Init();
      Uart2Config();
    LedExampleEntry();

   // pid_Init();
    timer_periodic();
     uint8_t ret=IoTUartWrite(HI_UART_IDX_2, (unsigned char*)Distance, 1);
    
    while (1) {
        len=0;
       len = IoTUartRead(HI_UART_IDX_2, uartReadBuff, UART_BUFF_SIZE);
       
       if (len > 0) {
            // 把接收到的数据打印出来 Print the received data
           printf("Uart Read Data is: [ %d ] %ld \r\n", count, uartReadBuff[0]*256+uartReadBuff[1]);
        }
        
        //pid_Calc();     //计算pid  
       
        buff=uartReadBuff[0]*256+uartReadBuff[1];
        osDelay(2);
       // count++; 
        
        Compare();
        usleep(10000000);
        soil_judge();
         
        
    // osThreadResume(HC05);
    // osThreadSuspend(motor);
    }

}

void JDY(void)
{
    uint16_t len1;
      
      Uart1GpioInit();
      Uart1Config();
    while(1)
    {
        len1=0;
        len1 = IoTUartRead(HI_UART_IDX_1, uartReadBuff1, UART_BUFF_SIZE);
        if (len1 > 0) {
            // 把接收到的数据打印出来 Print the received data
            printf("Uart Read Data1 is: [ %d ] %d \r\n", count, uartReadBuff1[0]);
            
            
        }
       if(uartReadBuff1[0]!=0)
            {
                osThreadResume(motor);
                osThreadSuspend(HC05);
            }    
    }
    
}

static void Speed(void)
{
    osThreadAttr_t attr;
    
    attr.name = "Speed_motor";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = STACK_SIZE;
    attr.priority = osPriorityNormal;    //24
     motor=osThreadNew((osThreadFunc_t)Speed_motor, NULL, &attr);
    if (motor== NULL) {
        printf("[Speed] Falied to create Speed_motor!\n");
       
    }
    // osThreadSuspend(motor);
}

/*static void Receive(void)
{
    osThreadAttr_t attr;
  
    attr.name = "JDY";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = STACK_SIZE;
    attr.priority = osPriorityBelowNormal7;  //23  
    HC05=osThreadNew((osThreadFunc_t)JDY, NULL, &attr) ;
    
    if (HC05== NULL) {
        printf("[Speed] Falied to create JDY_motor!\n");
    }
    
}*/

//APP_FEATURE_INIT(Receive);
APP_FEATURE_INIT(Speed);


 