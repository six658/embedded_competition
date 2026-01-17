#ifndef _MYUART_H_
#define _MYUART_H_

#include "uart.h"
#include "pinctrl.h"
#include "soc_osal.h"
#include "cmsis_os2.h"
#include "watchdog.h"
#include "app_init.h"

#define CONFIG_UART_TXD_PIN                 8
#define CONFIG_UART_RXD_PIN                 7
#define UART_BAUDRATE                       9600
#define UART_DATA_BITS                      3
#define UART_STOP_BITS                      1
#define UART_PARITY_BIT                     0
#define UART_TRANSFER_SIZE                  1024
#define CONFIG_UART_INT_WAIT_MS             5
#define CONFIG_UART_BUS_ID                  2

#define CONFIG_UART_SUPPORT_RX              1

void usr_uart_init_pin(void);
void usr_uart_init_config(void);
void usr_uart_write_int_handler(const void *buffer, uint32_t length, const void *params);
void usr_uart_read_int_handler(const void *buffer, uint16_t length, bool error);
void uart_init(void);
void clrStruct(void);
void printGpsBuffer(void);
void parseGpsBuffer(void);
void errorLog(int num);
void uart_proc(void);
void print_leg(double temp);

#define GPS_Buffer_Length 80
#define UTCTime_Length 11
#define latitude_Length 11
#define N_S_Length 2
#define longitude_Length 12
#define E_W_Length 2 

typedef struct SaveData 
{
	char GPS_Buffer[GPS_Buffer_Length];
	char isGetData;		//是否获取到GPS数据
	char isParseData;	//是否解析完成
	char UTCTime[UTCTime_Length];		//UTC时间
	char latitude[latitude_Length];		//纬度
	char N_S[N_S_Length];		//N/S
	char longitude[longitude_Length];		//经度
	char E_W[E_W_Length];		//E/W
	char isUsefull;		//定位信息是否有效
} _SaveData;

#endif
