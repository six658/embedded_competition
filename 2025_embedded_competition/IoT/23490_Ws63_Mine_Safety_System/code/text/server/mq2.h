/* mq2.h - 适配WS63开发板的MQ-2传感器驱动头文件 */
#ifndef __MQ2_H
#define __MQ2_H

#include <stdint.h>
#include "gpio.h"  // WS63开发板GPIO库
#include "hal_adc.h"   // WS63开发板ADC库
#include "math.h"
#include "cmsis_os2.h"

#define MQ2_READ_TIMES	10  //MQ-2传感器ADC循环读取次数

//模式选择	
//模拟AO:	1
//数字DO:	0
#define	MODE 	1

#if MODE
#define		MQ2_AO_GPIO_PIN				0		// WS63 GPIO引脚号
#define   ADC_CHANNEL               	0		// ADC 通道号
#else
#define		MQ2_DO_GPIO_PIN				1		// WS63 GPIO引脚号
#endif


void MQ2_Init(void);
uint16_t MQ2_GetData(void);
float MQ2_GetData_PPM(void);

#endif /* __MQ2_H */