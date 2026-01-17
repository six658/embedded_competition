#include "securec.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "debug_print.h"
#include "pinctrl.h"
#include "gpio.h"
#include "../common/common.h"
#include "tcxo.h"
#include "chip_core_irq.h"
#include "uart.h"
#include "My_uart.h"
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdarg.h>

static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = {0};
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};

void Clear_Rx_buf(void)
{
   memset(g_app_uart_rx_buff,0,UART_TRANSFER_SIZE);
}

static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_2);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_2);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = 38400,
        .data_bits = 3,
        .stop_bits = 1,
        .parity = 0};

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE};
    uapi_uart_deinit(UART2_ID);
    uapi_uart_init(UART2_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
}

void Uart2_init(void)
{
   app_uart_init_pin();
   app_uart_init_config();
}





static uint8_t g_app_uart1_rx_buff[12] = { 0 };

static uart_buffer_config_t g_app_uart1_buffer_config = {
    .rx_buffer = g_app_uart1_rx_buff,
    .rx_buffer_size = 12
};
static void app_uart1_init_pin(void)
{   
    
    uapi_pin_set_mode(CONFIG_UART1_TXD_PIN, PIN_MODE_1);
    uapi_pin_set_mode(CONFIG_UART1_RXD_PIN, PIN_MODE_1);
}

static void app_uart1_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = 9600,
        .data_bits = 3,
        .stop_bits = 1,
        .parity = 0
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART1_TXD_PIN,
        .rx_pin = CONFIG_UART1_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(UART1_ID); 
    uapi_uart_init(UART1_ID, &pin_config, &attr, NULL, &g_app_uart1_buffer_config);
}

void Usart1_init(void)
{
 app_uart1_init_pin();
 app_uart1_init_config();
}

void Uart1_printf(const char *format, ...)
{
    int len;
    va_list args;
    va_start(args, format);
    unsigned char buffer[400];
    len = vsnprintf((char *)buffer, sizeof(buffer), format, args);
    va_end(args);
    uapi_uart_write(1, buffer, len, 0);
}


void tjc_skip_page(uint8_t page_id)
{
    Uart1_printf("page page%d\xff\xff\xff",page_id);
    osal_mdelay(10);
}

void tjc_up_data(uint8_t page_id ,uint8_t data_id,uint16_t data_value)
{
    Uart1_printf("page%d.n%d.val=%d\xff\xff\xff",page_id,data_id,data_value);
    osal_mdelay(10);
}