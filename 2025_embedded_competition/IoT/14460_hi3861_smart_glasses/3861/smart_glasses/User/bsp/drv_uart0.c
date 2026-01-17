/*
 * @Author:
 * @Date: 2025-05-05 21:30:41
 * @brief: 
 * @LastEditTime: 2025-07-10 09:54:33
 * @FilePath: \hi3861\src\vendor\smart_glasses_project\smart_glasses\User\bsp\drv_uart0.c
 */

#include "drv_uart0.h"

/**
 * @brief  
 * @note   
 * @param  buad: 
 * @retval None
 */
void uart0_init(uint32_t buad)
{
    hi_uart_attribute uart_attr0;
    
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(UART0_TX_PIN, HI_IO_PULL_UP);                // 设置GPIO上拉
    hi_io_set_func(UART0_TX_PIN, UART0_TX_GPIO_FUN);            // 设置IO为串口功能
    hi_gpio_set_dir(UART0_TX_PIN, HI_GPIO_DIR_OUT);             // 设置GPIO为输出模式

    hi_io_set_pull(UART0_RX_PIN, HI_IO_PULL_NONE);                // 设置GPIO浮空
    hi_io_set_func(UART0_RX_PIN, UART0_RX_GPIO_FUN);            // 设置IO为串口功能
    hi_gpio_set_dir(UART0_RX_PIN, HI_GPIO_DIR_IN);             // 设置GPIO为输入模式

    uart_attr0.baud_rate=buad;
    uart_attr0.data_bits=HI_UART_DATA_BIT_8;
    uart_attr0.stop_bits=HI_UART_STOP_BIT_1;
    uart_attr0.parity=HI_UART_PARITY_NONE;
    hi_uart_init(HI_UART_IDX_0,&uart_attr0,NULL);
}

/**
 * @brief  
 * @note   
 * @param  *dat: 
 * @param  len: 
 * @retval None
 */
void uart0_send_data(uint8_t *dat,uint8_t len)
{
    hi_uart_write(HI_UART_IDX_0,dat,len);
}

/**
 * @brief  
 * @note   
 * @param  *dat: 
 * @param  len: 
 * @retval uint32_t
 */
uint32_t uart0_read_data(uint8_t *dat,uint8_t len)
{
    return hi_uart_read(HI_UART_IDX_0,dat,len);
}
