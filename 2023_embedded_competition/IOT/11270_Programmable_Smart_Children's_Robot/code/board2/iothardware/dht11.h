/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-17 15:23:37
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-17 15:40:43
 * @FilePath: /hoperun_hm_delay_2/applications/sample/wifi-iot/app/iothardware/dht11.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#ifndef _DHT11_H_
#define _DHT11_H_

#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include <sys/time.h>

#define DHT11_DATA_OUT_GPIO_Port 0

#define DHT11_OUT_1				IoTGpioSetOutputVal(DHT11_DATA_OUT_GPIO_Port, IOT_GPIO_VALUE1)
#define DHT11_OUT_0				IoTGpioSetOutputVal(DHT11_DATA_OUT_GPIO_Port, IOT_GPIO_VALUE0)

typedef struct
{
	uint8_t humi_int;				// 湿度的整数部分
	uint8_t humi_deci;	 		// 湿度的小数部分
	uint8_t temp_int;	 			// 温度的整数部分
	uint8_t temp_deci;	 		// 温度的小数部分
	uint8_t check_sum;	 		// 校验和
		                 
} DHT11_Data_TypeDef;

void DHT11_Init(void);
uint8_t DHT11_ReadData(DHT11_Data_TypeDef *DHT11_Data);

#endif