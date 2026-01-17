#ifndef __ISP_H_
#define __ISP_H_

#include "cmsis_os2.h"
#include "hi_io.h"
#include "hi_gpio.h"
#include "hi_uart.h"
#include "bsp_uart.h"
/* 引脚定义 */
#define STM32_BOOT0_PIN HI_IO_NAME_GPIO_6 // GPIO6 控制 STM32 的 BOOT0
#define STM32_RESET_PIN HI_IO_NAME_GPIO_7// GPIO7 控制 STM32 的 RESET

#define UART1_TX_PIN            HI_IO_NAME_GPIO_0
#define UART1_TX_GPIO_FUN       HI_IO_FUNC_GPIO_0_UART1_TXD

#define UART1_RX_PIN            HI_IO_NAME_GPIO_5
#define UART1_RX_GPIO_FUN       HI_IO_FUNC_GPIO_5_UART1_RXD



/* 函数声明*/
void uart1_init(uint32_t buad);
void isp_init(void);    /* 初始化LED */
void isp_enter(void);  /* 进入ISP模式 */
void isp_finish(void); /* 退出ISP模式 */
uint32_t uart1_send_data(uint8_t *dat,uint8_t len);
uint32_t uart1_read_data(uint8_t *dat,uint8_t len);
int waitACK(uint8_t *buffer, size_t size); /* 等待ACK */
void stm32isp_sync(void); /* 同步 */
void stm32isp_erase_all(void); /* 全部擦除 */
unsigned char checksum(const unsigned char *data, int len); /* 计算校验和 */
int stm32isp_write_block(unsigned char *data, unsigned int addr, int len); /* 写入数据块 */
void stm32isp_read_block(unsigned char *data, unsigned int addr, int len); /* 读取数据块 */
int stm32isp_write_bin(unsigned char *bin_data,int bin_data_size);
#endif