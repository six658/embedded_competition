#ifndef __BSP_H
#define __BSP_H

int bsp_init();
void bsp_exit();
int uart_open(int num);
void uart_close(int fd);
int uart_read(int fd, char *buf, int len, int timeout);
int uart_write(int fd, const char *buf, int len);

#endif // __BSP_H
