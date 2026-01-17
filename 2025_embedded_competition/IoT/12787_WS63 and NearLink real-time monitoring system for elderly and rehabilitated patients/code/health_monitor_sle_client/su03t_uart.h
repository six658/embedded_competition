#ifndef SU03T_UART_H
#define SU03T_UART_H

#include "errcode.h"


errcode_t su03t_uart_task_init(void);

void su03t_send_fall_alert(void);

void su03t_send_fall_alert_with_data(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2);

#endif // SU03T_UART_H 