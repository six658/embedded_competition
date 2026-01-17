#include "stm32f10x.h"                  // Device header
#include "stdio.h"
#include "MyDMA.h"
#include "OLED.h"
#include "pid.h"
#include <string.h>
#include <stdlib.h>
char Serial_RxPacket[50];
extern Pid_Typedef Temp_Pid;
extern char bujin_dir;
extern uint32_t bujin_count;
extern int32_t bujin_pos;
extern unsigned char flag_bujin;
uint16_t bujin_pos_set;
uint8_t temp_uart_set;
extern alarm_signal;
char loop_cnt = 0;

void Serial_init()
{
	MyDMA_Init();
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);		//开启APB2外设时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AF_PP;		//推挽输出
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_9;			//A9作为发送端
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPU;			//上拉输入
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_10;		//A10作为接收端
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);

	USART_InitTypeDef USART_InitStructure;			//初始化USART1
	USART_InitStructure.USART_BaudRate=9600;		//设置波特率
	USART_InitStructure.USART_HardwareFlowControl=USART_HardwareFlowControl_None;
	USART_InitStructure.USART_Mode=USART_Mode_Tx|USART_Mode_Rx;			//Tx发送，Rx接收
	USART_InitStructure.USART_Parity=USART_Parity_No;		//检验位
	USART_InitStructure.USART_StopBits=USART_StopBits_1;		//停止位
	USART_InitStructure.USART_WordLength=USART_WordLength_8b;		//发送字长为8bit，无校验位
	USART_Init(USART1,&USART_InitStructure);
	
//	USART_ITConfig(USART1,USART_IT_RXNE,ENABLE);		//配置USART中断
	USART_ITConfig(USART1,USART_IT_IDLE,ENABLE);
	
	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);			//优先级分组方式：第三类分组
	NVIC_InitTypeDef NVIC_InitStructure;		//配置NVIC
	NVIC_InitStructure.NVIC_IRQChannel=USART1_IRQn;			//配置NVIC中断channel
	NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1;			//抢占优先级
	NVIC_InitStructure.NVIC_IRQChannelSubPriority=1;		//响应优先级
	NVIC_Init(&NVIC_InitStructure);

	USART_Cmd(USART1,ENABLE);
	USART_DMACmd(USART1,USART_DMAReq_Rx,ENABLE);
}


void Serial_SendByte(uint8_t _Byte)
{
	USART_SendData(USART1,_Byte);
	while(USART_GetFlagStatus(USART1,USART_FLAG_TXE)==RESET);
}

void Serial_SendString(char* _string,int n)
{
	int i = 0;
	for(i = 0; i < n; i ++)
	{
		Serial_SendByte((uint8_t)*(_string++));
	}
}


void USART1_IRQHandler(void)
{
	
	if(USART_GetFlagStatus(USART1,USART_FLAG_IDLE)==SET)
	{
		loop_cnt++;
		DMA_Cmd(DMA1_Channel5,DISABLE);	
		(void)USART1->SR;			
		(void)USART1->DR;

		DMA_SetCurrDataCounter(DMA1_Channel5,49);
		Serial_RxPacket[10]='\0';
		if(Serial_RxPacket[0]=='$' && Serial_RxPacket[1]=='$')
		{
			memcpy(&temp_uart_set, Serial_RxPacket+2,1);
			memcpy(&bujin_pos_set, Serial_RxPacket+3,2);
			if(Serial_RxPacket[5]=='1')
			{
				alarm_signal = 1;
				GPIO_SetBits(GPIOA,GPIO_Pin_8);
			}
			//int bujin_pos_set_1000 = 1000*bujin_pos_set +loop_cnt;
			
			bujin_count = abs(bujin_pos - 1000*bujin_pos_set);
			bujin_dir = (bujin_pos - 1000*bujin_pos_set>0)?-1:1;
			flag_bujin = 1;
			
		}
		
//		uint8_t i=22;
//		uint8_t count=0;
//		for(;i<34;i++)
//			if(Serial_RxPacket[i]=='d')
//				break;
//		if(i<30)
//		{
//			for(;count<9;count++)
		OLED_ShowString(1,1,Serial_RxPacket);
//		}
		DMA_Cmd(DMA1_Channel5,ENABLE);
		
	}
	
}
