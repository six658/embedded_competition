#ifndef __SEL_UART_H_
#define __SEL_UART_H_

#include "cmsis_os2.h"

void sle_uart_client_send_data(const uint8_t *data, uint16_t length);

#endif