#ifndef HAL_BSP_GPS_H
#define HAL_BSP_GPS_H

#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"

void Uart0_Init(void);
void Uart0_Config(void);
void Uart0_Send_Msg(const char *msg);

void Uart1_Init(void);
void Uart1_Config(void);
void Uart1_Send_Msg(const char *msg);
void ec800_send_chinese_sms(const char *location_str, const char *time_str, const char *phone_number);
void ec800_init(void);


#endif