#include "lora.h"

#include "pinctrl.h"
#include "soc_osal.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"


// static void uart_init_pin(void)
// {
//     uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_1);
//     uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_1);       
// }

// static void uart_init_config(void)
// {
//     uart_attr_t attr = {
//         .baud_rate = UART_BAUDRATE,
//         .data_bits = UART_DATA_BIT_8,
//         .stop_bits = UART_STOP_BIT_1,
//         .parity = UART_PARITY_NONE
//     };

//     uart_pin_config_t pin_config = {
//         .tx_pin = CONFIG_UART_TXD_PIN,
//         .rx_pin = CONFIG_UART_RXD_PIN,
//         .cts_pin = PIN_NONE,
//         .rts_pin = PIN_NONE
//     };
//     uapi_uart_deinit(2);
//     uapi_uart_init(2, &pin_config, &attr, NULL, &g_app_uart_buffer_config);

// }