#ifndef _PORT_H_
#define _PORT_H_

#define UART_BAUDRATE1 115200
#define UART_DATA_BITS 3
#define UART_STOP_BITS 1
#define UART_PARITY_BIT1 0
#define CONFIG_UART_TXD_PIN 8
#define CONFIG_UART_RXD_PIN 7
#define CONFIG_UART_BUS_ID1 2
#define UART_TRANSFER1_SIZE 2

void *uart_task(void);
void uart_send_on(void);
void uart_send_off(void);

#endif