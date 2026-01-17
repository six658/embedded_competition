#include "stm32f10x.h"     // Device header
//#include "delay.h"
void bujin_GPIO_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);
	GPIO_InitTypeDef GPIO_InitStructure;
	GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_PP;
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_4;			//Dir
	GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	GPIO_InitStructure.GPIO_Pin=GPIO_Pin_5;         //step
	GPIO_Init(GPIOA,&GPIO_InitStructure);
	
	GPIO_SetBits(GPIOA,GPIO_Pin_4);
	GPIO_SetBits(GPIOA,GPIO_Pin_5);
}

int bujin_SetDir(char bujin_dir)
{
	if(bujin_dir == 1)
	{
		GPIO_SetBits(GPIOA,GPIO_Pin_4);
		return 0;
	}
	else 
	{
		GPIO_ResetBits(GPIOA,GPIO_Pin_4);
		return 0;
	}
}

void bujin_step(uint32_t bujin_count)
{
	if(bujin_count%2 == 1)
		GPIO_SetBits(GPIOA,GPIO_Pin_5);
	else
		GPIO_ResetBits(GPIOA,GPIO_Pin_5);
}