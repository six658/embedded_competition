/*
 * @Author: 
 * @Date: 2025-05-04 19:29:29
 * @brief: 串口2驱动 
 * *       此串口用于与语音模块通信
 * *       管脚定义见drv_uart2.h
 * @LastEditTime: 2025-07-10 09:54:44
 * @FilePath: \hi3861\src\vendor\smart_glasses_project\smart_glasses\User\bsp\drv_uart2.c
 */

#include "drv_uart2.h"

 //串口初始化
void uart2_init(uint32_t buad)
{
    hi_uart_attribute uart_attr2;
    
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(UART2_TX_PIN, HI_IO_PULL_UP);                // 设置GPIO上拉
    hi_io_set_func(UART2_TX_PIN, UART2_TX_GPIO_FUN);            // 设置IO为串口功能
    hi_gpio_set_dir(UART2_TX_PIN, HI_GPIO_DIR_OUT);             // 设置GPIO为输出模式

    hi_io_set_pull(UART2_RX_PIN, HI_IO_PULL_NONE);                // 设置GPIO浮空
    hi_io_set_func(UART2_RX_PIN, UART2_RX_GPIO_FUN);            // 设置IO为串口功能
    hi_gpio_set_dir(UART2_RX_PIN, HI_GPIO_DIR_IN);             // 设置GPIO为输入模式

    uart_attr2.baud_rate=buad;
    uart_attr2.data_bits=HI_UART_DATA_BIT_8;
    uart_attr2.stop_bits=HI_UART_STOP_BIT_1;
    uart_attr2.parity=HI_UART_PARITY_NONE;
    hi_uart_init(HI_UART_IDX_2,&uart_attr2,NULL);
}

//串口发送数据
void uart2_send_data(uint8_t *dat,uint8_t len)
{
    hi_uart_write(HI_UART_IDX_2,dat,len);
}

//串口读取数据
uint32_t uart2_read_data(uint8_t *dat,uint8_t len)
{
    return hi_uart_read(HI_UART_IDX_2,dat,len);
}
