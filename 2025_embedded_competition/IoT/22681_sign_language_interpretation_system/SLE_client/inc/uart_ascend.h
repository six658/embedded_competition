#ifndef UART_ASCEND_H
#define UART_ASCEND_H

#include "pinctrl.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "soc_osal.h"
#include "app_init.h"
#include <stddef.h>
#include <stdbool.h>
#include <stdint.h>
#include <limits.h>
#include "./command.h"

#define UART_BAUDRATE 115200
#define UART_DATA_BITS 3
#define UART_STOP_BITS 1
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 16

#define CONFIG_UART2_TXD_PIN 8
#define CONFIG_UART2_RXD_PIN 7
#define CONFIG_UART2_PIN_MODE 1
#define CONFIG_UART2_BUS_ID 2

#define CONFIG_UART0_TXD_PIN 17
#define CONFIG_UART0_RXD_PIN 18
#define CONFIG_UART0_PIN_MODE 1
#define CONFIG_UART0_BUS_ID 0

#define CONFIG_UART_INT_WAIT_MS 5

#define UART_TASK_STACK_SIZE 0x1000
#define UART_TASK_DURATION_MS 1000
#define UART_TASK_PRIO 17

void uart_init(void);
void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error);

#endif 