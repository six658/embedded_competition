#ifndef UART_H
#define UART_H
extern char uart_buff[64];
extern uint8_t ResponseState;
int UartInitDevice(void);
int hi_uart_read_nonblock(hi_uart_idx uart_id,unsigned char *buf,unsigned int buf_len,unsigned int timeout_ms);
void UartProcess(void);
#endif