#include "stm32f10x.h"                  // Device header

extern char Serial_RxPacket[50];

void MyDMA_Init()//转运数据起始地址
{
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1,ENABLE);
	
	DMA_InitTypeDef DMA_InitStructure;
	DMA_InitStructure.DMA_BufferSize=49;
	DMA_InitStructure.DMA_DIR=DMA_DIR_PeripheralSRC;	//从外设寄存器转运到SRAM
	DMA_InitStructure.DMA_M2M=DMA_M2M_Disable;
	DMA_InitStructure.DMA_MemoryBaseAddr=(uint32_t)Serial_RxPacket;
	DMA_InitStructure.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;
	DMA_InitStructure.DMA_MemoryInc=DMA_MemoryInc_Enable;
	DMA_InitStructure.DMA_Mode=DMA_Mode_Circular;
	DMA_InitStructure.DMA_PeripheralBaseAddr=(uint32_t)&(USART1->DR);		//转运数据起始地址
	DMA_InitStructure.DMA_PeripheralDataSize=DMA_PeripheralDataSize_Byte;		//八位数据宽度
	DMA_InitStructure.DMA_PeripheralInc=DMA_PeripheralInc_Disable;	//地址是否自增
	DMA_InitStructure.DMA_Priority=DMA_Priority_Medium;
	DMA_Init(DMA1_Channel5,&DMA_InitStructure);
	
	DMA_Cmd(DMA1_Channel5,ENABLE);
}