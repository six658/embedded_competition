#ifndef _RANGE_H_
#define _RANGE_H_
#include <stdint.h>

#define UART_BAUDRATE 115200
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 500

#define IOT_GPIO_RX 16
#define IOT_GPIO_TX 15
#define CONFIG_UART1_PIN_MODE 1
#define CONFIG_UART1_BUS_ID 1
#define IOT_UART_IDX_1 1

#define DTOF_DATA_LEN 137
#define TASK_STACK_SIZE 1024
#define CRC_LEN 133

extern uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE];
extern unsigned int crc32table[256];
extern unsigned char uartReadBuff[300];
extern unsigned char crcBuff[300];
extern int distance;

void *dtof(void);

#endif