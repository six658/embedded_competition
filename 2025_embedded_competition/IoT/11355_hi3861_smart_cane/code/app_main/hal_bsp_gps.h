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

#define UART_BUFF_SIZE 1024
#define U_SLEEP_TIME   1000000


#define GPS_Buffer_Length 80
#define UTCTime_Length 11
#define latitude_Length 11
#define N_S_Length 2
#define longitude_Length 12
#define E_W_Length 2 

typedef struct GPS_Data 
{
	char UTCTime[UTCTime_Length];		
	char latitude[latitude_Length];		
	char N_S[N_S_Length];		//N/S
	char longitude[longitude_Length];		
	char E_W[E_W_Length];		//E/W
	char isUsefull;		
} _GPS_Data;

void Gps_Uart_Init(void);
void Gps_Uart_Config(void);
double dm_to_dd(double dm);

#endif