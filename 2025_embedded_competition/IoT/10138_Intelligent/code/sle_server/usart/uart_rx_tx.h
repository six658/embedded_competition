#ifndef UART_RX_TX_H
#define UART_RX_TX_H

#include "pinctrl.h"
#include "uart.h"
#include "osal_debug.h"
#include "soc_osal.h"
#include "app_init.h"
#include "string.h"
#include "cmsis_os2.h"

#define UART_ID UART_BUS_0
#define UART_RECV_SIZE 10
extern uint8_t uart_recv[UART_RECV_SIZE];


void uart_gpio_init(void);
void uart_init_config(void);

#endif