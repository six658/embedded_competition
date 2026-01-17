#ifndef __ADC_H
#define	__ADC_H


#include "stm32f10x.h"

// 注意：用作ADC采集的IO必须没有复用，否则采集电压会有影响
/********************ADC1输入通道（引脚）配置**************************/
#define    ADCx                          ADC1
#define    ADC_APBxClock_FUN             RCC_APB2PeriphClockCmd
#define    ADC_CLK                       RCC_APB2Periph_ADC1

#define    ADC_GPIO_APBxClock_FUN        RCC_APB2PeriphClockCmd
#define    ADC_GPIO_CLK                  RCC_APB2Periph_GPIOA  
#define    ADC_PORT                      GPIOA

#define 	 NOFCHANEL 										 4//数据接受缓存区大小

// PA2-通道2 独立IO
#define    ADC_PH                        GPIO_Pin_4
#define    ADC_PH_CHANNEL                ADC_Channel_4
#define    ADC_DMA_CHANNEL               DMA1_Channel1
//TDS PA3-通道3 独立IO
#define		 ADC_TDS											 GPIO_Pin_5
#define    ADC_TDS_CHANNEL               ADC_Channel_5
//浊度 PA4-通道4 独立IO
#define    ADC_ZD                        GPIO_Pin_6
#define    ADC_ZD_CHANNEL                ADC_Channel_6
//电导率 PA5-通道5 独立IO
#define		 ADC_EC											 	 GPIO_Pin_7
#define    ADC_EC_CHANNEL                ADC_Channel_7

void ADCx_Init(void);


#endif /* __ADC_H */

