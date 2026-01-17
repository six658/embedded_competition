#ifndef UART_YUY_H
#define UART_YUY_H

#include <stdint.h>
#include <stdbool.h>

// UART配置
#define UART_BUS_ID         UART_BUS_2  // 使用UART2
#define UART_BAUDRATE       9600
#define UART_RX_BUFFER_SIZE 32
#define UART_TX_BUFFER_SIZE 32

// 数据帧格式
#define FRAME_HEADER    0xAA
#define FRAME_FOOTER    0xBB
#define FRAME_SIZE      4  // 包头+指令+参数+包尾

#define MAX_ANSWERS     100

// UART初始化函数
void UART_Init(void);
// UART接收处理函数
void UART_ProcessReceivedData(int rssi_k_main, int rssi_k_vice);
// 发送UART数据帧
void UART_SendFrame(uint8_t b1, uint8_t b2, uint8_t b3, uint8_t b4, uint8_t b5, uint8_t b6, uint8_t b7, uint8_t b8, uint8_t b9);
// 获取回答列表
uint8_t* getAnswerList(void);
// 清空回答列表和index
void ClearAnswerList(void);
#endif /* UART_YUY_H */