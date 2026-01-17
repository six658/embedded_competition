#include "main.h"
#include "LED.h"
#include "Serial.h"
#include "timer.h"
#include "OLED.h"
#include "PWM.h"
#include "bujin_GPIO.h"
#include "alarm.h"
#include "stdio.h"
#include <string.h>
#include <stdlib.h>

float temp;
uint8_t temp_int;
char OLED_Buffer[20];
Pid_Typedef Temp_Pid;
float Pid_space = 0;
char Tx_Buffer[20];
unsigned char flag_bujin = 0;
char bujin_dir = 0;
uint32_t bujin_count = 0;
int32_t bujin_pos = 0;
int alarm_signal;


static rt_thread_t temp_thread = RT_NULL;
static rt_thread_t alarm_thread = RT_NULL;
static void temp_thread_entry(void* parameter);
static void alarm_thread_entry(void* parameter);
void hardware_Init()
{
	alarm_gpio_init();
	bujin_GPIO_Init();
    Serial_init();		//串口初始化
	DS18B20_Init();			//LED初始化
	OLED_Init();
	DS18B20_Init();
	OLED_Clear();
	TIM4_Init();
	pid_Init(&Temp_Pid,400,0.5,100,700,400);
	TIM3_PWM_Init(719,99);
	TIM_SetCompare2(TIM3,0);
	Temp_Pid.SetPoint = 80;
}
int main(void)
{
	hardware_Init();
	//Timer_Init();
	
	temp_thread =                          /* 线程控制块指针 */
    rt_thread_create( "temp1",              /* 线程名字 */
                      temp_thread_entry,   /* 线程入口函数 */
                      RT_NULL,             /* 线程入口函数参数 */
                      512,                 /* 线程栈大小 */
                      3,                   /* 线程的优先级 */
                      20);
	
	alarm_thread =                          /* 线程控制块指针 */
    rt_thread_create( "alarm1",              /* 线程名字 */
                      alarm_thread_entry,   /* 线程入口函数 */
                      RT_NULL,             /* 线程入口函数参数 */
                      512,                 /* 线程栈大小 */
                      3,                   /* 线程的优先级 */
                      20);
	
	if (temp_thread != RT_NULL)
        rt_thread_startup(temp_thread);
	if (alarm_thread != RT_NULL)
        rt_thread_startup(alarm_thread);

	
	
	while(1)
	{
		temp = DS18B20_Get_Temp();
		temp_int = (uint8_t)temp;
		snprintf(OLED_Buffer,sizeof(OLED_Buffer),"%.3f",(temp));
		OLED_Buffer[9] = '\0';
		OLED_ShowString(2,1,OLED_Buffer);
		snprintf(OLED_Buffer,sizeof(OLED_Buffer),"%.3f",(Pid_space));
		OLED_ShowString(3,1,OLED_Buffer);
		Tx_Buffer[0]='$';
		Tx_Buffer[1]='$';
		memcpy(Tx_Buffer+2,&temp,4);
		Tx_Buffer[6]='\0';
		
		//snprintf(Tx_Buffer,sizeof(Tx_Buffer),"%.3f du\n",temp);
		Serial_SendString(Tx_Buffer,6);
		Delay_s(1);
	}
}


static void temp_thread_entry(void* parameter)
{	
	while (1)
	{
		temp = DS18B20_Get_Temp();
		temp_int = (uint8_t)temp;

		snprintf(OLED_Buffer,sizeof(OLED_Buffer),"%.3f",(temp));
		OLED_Buffer[9] = '\0';
		OLED_ShowString(2,1,OLED_Buffer);
		
		if(temp<10)
			temp = Temp_Pid.SetPoint;
		Pid_space = LIMIT_MAX_MIN((PID_Calc(&Temp_Pid,temp)),719,0);
		TIM_SetCompare2(TIM3,Pid_space);
		
		rt_thread_delay(1000);   /* 延时500个tick */		 		
	
	}
}

static void alarm_thread_entry(void* parameter)
{
	while (1)
	{
		if(alarm_signal == 1)
		{
			GPIO_SetBits(GPIOA,GPIO_Pin_8);
			alarm_signal = 0;
		}
		else 
		{
			GPIO_ResetBits(GPIOA,GPIO_Pin_8);
		}
		
		rt_thread_delay(1000);   /* 延时500个tick */		 		
	
	}
}







void TIM4_IRQHandler(void)
{
	if(TIM_GetITStatus(TIM4, TIM_IT_Update) == SET) 			//溢出中断
	{
		if(flag_bujin == 1)
		{
			if(bujin_count > 0)
			{
				bujin_SetDir(bujin_dir);
				bujin_step(bujin_count);
				bujin_count --;
				if(bujin_dir == 1)
					bujin_pos ++;
				else
					bujin_pos --;
			}
			else
			{
				flag_bujin = 0;
			}
			
		}
		TIM_ClearITPendingBit(TIM4, TIM_IT_Update);				//清除中断标志位
	
	}
}



