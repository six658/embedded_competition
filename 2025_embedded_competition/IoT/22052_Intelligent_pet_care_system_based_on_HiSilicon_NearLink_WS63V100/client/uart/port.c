#include "pinctrl.h"
#include "soc_osal.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "uart.h"
#include "port.h"


static uint8_t g_app_uart_tx_buff[UART_TRANSFER1_SIZE] = { 0 }; 
static uint8_t g_app_uart_rx_buff[UART_TRANSFER1_SIZE] = { 0 }; 


static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER1_SIZE
};


static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, 2);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, 2);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE1,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity = UART_PARITY_BIT1
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_UART_BUS_ID1);
    uapi_uart_init(CONFIG_UART_BUS_ID1, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
}

// UART任务函数
void *uart_task(void)
{
    app_uart_init_pin();
    app_uart_init_config();
    (void)uapi_watchdog_kick();
    
    osal_msleep(2000); // 睡眠一段时间，避免过于频繁的操作
    // 发送数据到UART
    if (uapi_uart_write(CONFIG_UART_BUS_ID1, g_app_uart_tx_buff, UART_TRANSFER1_SIZE, 0) == UART_TRANSFER1_SIZE) {
        osal_printk("uart%d data send succ!\r\n", CONFIG_UART_BUS_ID1); // 发送成功
    }
    return NULL;
}

void uart_send_off(void)
{
    app_uart_init_pin();
    app_uart_init_config();
    (void)uapi_watchdog_kick();
    
    osal_msleep(2000); // 睡眠一段时间，避免过于频繁的操作
    strncpy((char *)g_app_uart_tx_buff, "OF", UART_TRANSFER1_SIZE);
    
    // 发送数据到UART
    if (uapi_uart_write(CONFIG_UART_BUS_ID1, g_app_uart_tx_buff, UART_TRANSFER1_SIZE, 0) == UART_TRANSFER1_SIZE) {
        osal_printk("uart%d data send OFF succ!\r\n", CONFIG_UART_BUS_ID1); // 发送成功
    }
}


// 发送 "ON" 的函数
void uart_send_on(void)
{
    app_uart_init_pin();
    app_uart_init_config();
    (void)uapi_watchdog_kick();
    
    osal_msleep(2000); // 睡眠一段时间，避免过于频繁的操作
    // 更新发送缓冲区为 "ON"
    strncpy((char *)g_app_uart_tx_buff, "ON", UART_TRANSFER1_SIZE);
    
    // 发送数据到UART
    if (uapi_uart_write(CONFIG_UART_BUS_ID1, g_app_uart_tx_buff, UART_TRANSFER1_SIZE, 0) == UART_TRANSFER1_SIZE) {
        osal_printk("uart%d data send ONN succ!\r\n", CONFIG_UART_BUS_ID1); // 发送成功
    }
}