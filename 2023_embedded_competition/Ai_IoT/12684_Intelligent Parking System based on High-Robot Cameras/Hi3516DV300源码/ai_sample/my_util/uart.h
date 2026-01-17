#ifndef UART_H
#define UART_H

#if __cplusplus
extern "C" {
#endif

typedef enum
{
    Uart_TIMEOUT = -2, //超时
    Uart_ERROR   = -1, //错误
}UartState_e;

unsigned int UartOpenInit(void);
int UartRead(int uartFd, char **buf, int len, int timeoutMs);
int UartSend(int fd, char *buf, int len);
int Uart1Config(int fd);
void UartClose(int fd);

#ifdef __cplusplus
}
#endif

#endif