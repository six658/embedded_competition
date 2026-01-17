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

#define LED_TASK_GPIO    9
#define IOT_GPIO_KEY     5
#define DELAY_TICKS_30  (30)
#define LED_TASK_STACK_SIZE 512
#define LED_TASK_PRIO   (25)

#define STACK_SIZE      (1024)
#define DELAY_TICKS_100 (100)
#define TEST_TIMES      (3)

#define LED_GPIO 2
#define THREAD_STACK_SIZE (1024 * 4)
#define THREAD_PRIO 25

#define PWM_CHANGE_TIMES 100

#define PWM_DELAY_10US 10

#define UART_BUFF_SIZE 100
#define U_SLEEP_TIME   100000
 
osThreadId_t HC05;
osThreadId_t motor;
 unsigned char atom_humid_buff[1] = {0x55};

 uint32_t count = 0;
 uint32_t len = 0;
 unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
 unsigned char Position=0;
unsigned char C;

uint32_t counters_9=0; 
uint32_t counters_10=0;
uint8_t State=0,Status[3]={0};

static uint32_t C10ms;
static uint8_t Water=0;

uint8_t Soil1,Soil2,Soil3;
unsigned char u[1]={0};
unsigned char w[1]={9};
uint8_t temp=0;
float out0=65.0;
float out;
float Sv;    //用户设定值
float Pv;    //当前的值
float Kp=0,Kd=0.1;    //比例系数
float T;     //PID的计算周期-采样周期
float Ti;    //积分时间常数
float Td;    //微分系数
int16_t Ek;    //本次偏差
float Ek_1;  //上次偏差
int16_t SEk;   //历史偏差之和
uint8_t Num1;
uint8_t n;

void Client_Init(void);
void Count9_Update(void);

static void pid_Init()
{
       //Sv=65.0;   //用户设定值
    Kp=0.01;         
    T=50;  //计算周期1000ms
    Ti=5000000;   //积分时间5000ms
    Td=170;   //微分时间1200ms  
}

static void pid_Calc()
{    
    float DEk;
      float IT,KI,DT,KD;
      float IOUT,POUT,Dout;

      Ek=Sv-Pv;  //当前偏差
      SEk+=Ek;       //总偏差
      DEk=Ek-Ek_1;   //最近两次偏差之差
      
      POUT=Kp*Ek;    //比例环节输出结果

      IT=T/Ti;
      KI=Kp*IT;          //积分系数
      IOUT=KI*SEk;       //积分环节输出结果

      DT=Td/T;
      KD=Kp*DT;          //微分系数
      Dout=KD*DEk;           //微分输出

      out=POUT+IOUT+Dout+out0;    //输出占空比
      
      Ek_1=Ek;       //更新偏差 
      C10ms=0;           //清零
}

void Client_Init(void)
{
    int netId = ConnectToHotspot();
    int timeout = 3; /* timeout 10ms */
    while (timeout--) {
        printf("After %d seconds, I will start lwip test!\r\n", timeout);
        osDelay(100); /* 延时100ms */
    }
}

void Count9_Update(void)
{
    if(n==1&&counters_9>=840&&Status[0]==1&&Status[1]==0&&Status[2]==0)       //1
        {
            counters_9=0;
            counters_10=0;
            Num1=2;
        }
        if(n==1&&counters_9>2040&&Status[0]==0&&Status[1]==1&&Status[2]==0)   //2
        {
            counters_9=0;
            counters_10=0;
            Num1=2;
        }
        if(n==1&&counters_9>3540&&Status[0]==0&&Status[1]==0&&Status[2]==1)   //3
        {
            counters_9=0;
            counters_10=0;
            Num1=2;
        }
        if(n==1&&counters_9>2040&&Status[0]==1&&Status[1]==1&&Status[2]==0)   //1&2
        { 
                counters_9=0;
                counters_10=0;
                Num1=2;
        }
        if(n==1&&counters_9>3540&&Status[0]==1&&Status[1]==0&&Status[2]==1)   //1&3
        {
               counters_9=0;
               counters_10=0;
              Num1=2;
        }
        if(n==1&&counters_9>3530&&Status[0]==0&&Status[1]==1&&Status[2]==1)   //2&3
        {
               counters_9=0;
               counters_10=0;
               Num1=2;
        }
         if(n==1&&counters_9>3540&&Status[0]==1&&Status[1]==1&&Status[2]==1)  //1&2&3
        {
               counters_9=0; 
               counters_10=0; 
               Num1=2;
        }
        if(n==1&&counters_9>3540&&Status[2]==2)  //测高
        {
               counters_9=0; 
               counters_10=0; 
               Num1=2;
        }
}

static void OnButtonPressed_9(void)
{
   counters_9++;
}

static void OnButtonPressed_10(void)
{  
   counters_10++;
  Count9_Update();
  Pv=counters_9;
  Sv=counters_10;
  if(out>=68)
  {
    out=65;
  }
  C10ms++;
  if(C10ms>=20)
  {
    pid_Calc();
  }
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
/*小车浇水函数，优先级低*/
void Speed_motor(void)          
{
    printf("ww\n");
    PWM_Init();
    Uart2GpioInit();
    Uart2Config();
    GPIO8_Init();
    LedExampleEntry();
    pid_Init();
    while (1)
    {
        
        State=0;
        Status[2]=0;
        Status[1]=0;
        Status[0]=0;
        Compare();
        soil_judge();
        temp=0;
        Water=1;
        osThreadResume(HC05);
        osThreadSuspend(motor);
    }
}
/*接收数据函数，优先级高*/
void JDY(void)
{
    printf("ASD\n");
    Client_Init();
    wifi_init(PARAM_SERVER_ADDR,PARAM_SERVER_PORT);
    counters_9=0;
    counters_10=0;
    while(1)
    {
        IoTPwmStop(2);
        IoTPwmStop(4);
        IoTPwmStop(5);
        IoTPwmStop(0);  
        temp=0;
        u[0]=0;
        printf("99\n");
        tcp_receive(u);
        if(Water==1)
        {
            tcp_send(w);
            Water=0;
        }
        
        printf("success\n");
        if(u[0]<=8)
        {
            temp=u[0];
            u[0]=0;
        }
        printf("Temp:%d\n",temp);
        if(temp>=1&&temp<=8)
        {
            counters_9=0;
            counters_10=0;
            osThreadResume(motor);
            osThreadSuspend(HC05);
        }     
    }
}

static void Speed(void)
{
    osThreadAttr_t attr;
    
    IoTWatchDogDisable();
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
     osThreadSuspend(motor);
}

static void Receive(void)
{
    osThreadAttr_t attr;
    
    IoTWatchDogDisable();
    attr.name = "JDY";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 16384;
    attr.priority = 23;  //23  
    HC05=osThreadNew((osThreadFunc_t)JDY, NULL, &attr) ;
    
    if (HC05== NULL) {
        printf("[Speed] Falied to create JDY_motor!\n");
    }  
}

APP_FEATURE_INIT(Receive);
APP_FEATURE_INIT(Speed);


 