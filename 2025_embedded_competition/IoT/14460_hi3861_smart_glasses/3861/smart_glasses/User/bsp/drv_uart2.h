#ifndef __DRV_UART2_H__
#define __DRV_UART2_H__

#include "My_board.h"
#include "hi_io.h"
#include "hi_gpio.h"
#include "hi_uart.h"

//管脚定义
#define UART2_TX_PIN            HI_IO_NAME_GPIO_11
#define UART2_TX_GPIO_FUN       HI_IO_FUNC_GPIO_11_UART2_TXD

#define UART2_RX_PIN            HI_IO_NAME_GPIO_12
#define UART2_RX_GPIO_FUN       HI_IO_FUNC_GPIO_12_UART2_RXD

//函数声明
void uart2_init(uint32_t buad);
void uart2_send_data(uint8_t *dat,uint8_t len);
uint32_t uart2_read_data(uint8_t *dat,uint8_t len);

#endif /* __DRV_UART2_H__ */