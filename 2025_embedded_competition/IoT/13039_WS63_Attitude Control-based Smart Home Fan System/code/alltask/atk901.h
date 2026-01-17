#ifndef _ATK901_H_
#define _ATK901_H_

#include "uart.h"
#include "uart_demo.h"
#define ATK_MS901M_UART_RX_FIFO_BUF_SIZE 512

//static DL_UART_Main_Config g_uart_handle;            /* ATK-MS901M UART */

                    /* UART接收FIFO */

unsigned char atk_ms901m_uart_rx_fifo_write(unsigned char *dat, unsigned char len);
unsigned short int atk_ms901m_uart_rx_fifo_read(unsigned char *dat, unsigned short int len);
void atk_ms901m_rx_fifo_flush(void);
void atk_ms901m_uart_send(char *dat, unsigned char len);
void atk_ms901m_uart_init(uint32_t baudrate);

#endif