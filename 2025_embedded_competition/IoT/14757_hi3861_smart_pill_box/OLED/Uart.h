#ifndef __UART_H__
#define __UART_H__

// UART初始化函数，设置为9600bps波特率
int Uart1_Init(void);

// 发送单个字节
void Uart_TxData(unsigned char Data);

// 发送字符串
void Uart_TxString(const char* str);

// 设置GPIO5为RX，GPIO6为TX
#define UART_TX_GPIO 6
#define UART_RX_GPIO 5

#endif