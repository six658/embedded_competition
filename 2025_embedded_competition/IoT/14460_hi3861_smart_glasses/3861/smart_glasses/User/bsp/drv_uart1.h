#ifndef __DRV_UART1_H__
#define __DRV_UART1_H__

#include "My_board.h"
#include "hi_io.h"
#include "hi_gpio.h"
#include "hi_uart.h"

//管脚定义
#define UART1_TX_PIN            HI_IO_NAME_GPIO_0
#define UART1_TX_GPIO_FUN       HI_IO_FUNC_GPIO_0_UART1_TXD

#define UART1_RX_PIN            HI_IO_NAME_GPIO_1
#define UART1_RX_GPIO_FUN       HI_IO_FUNC_GPIO_1_UART1_RXD

//函数声明
void uart1_init(uint32_t buad);
void uart1_send_data(uint8_t *dat,uint8_t len);
uint32_t uart1_read_data(uint8_t *dat,uint8_t len);

#endif /* __DRV_UART1_H__ */