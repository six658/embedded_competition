#ifndef __DRV_UART0_H__
#define __DRV_UART0_H__

#include "My_board.h"
#include "hi_io.h"
#include "hi_gpio.h"
#include "hi_uart.h"

//管脚定义
#define UART0_TX_PIN            HI_IO_NAME_GPIO_3
#define UART0_TX_GPIO_FUN       HI_IO_FUNC_GPIO_3_UART0_TXD

#define UART0_RX_PIN            HI_IO_NAME_GPIO_4
#define UART0_RX_GPIO_FUN       HI_IO_FUNC_GPIO_4_UART0_RXD

//函数声明
void uart0_init(uint32_t buad);
void uart0_send_data(uint8_t *dat,uint8_t len);
uint32_t uart0_read_data(uint8_t *dat,uint8_t len);

#endif /* __DRV_UART0_H__ */