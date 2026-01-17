#ifndef SU03T_UART_H
#define SU03T_UART_H

#include "errcode.h"
#include <stdbool.h>


errcode_t su03t_uart_task_init(void);

void su03t_send_fall_alert(void);

void su03t_send_fall_alert_with_data(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2);


void su03t_send_device_health_report(uint8_t device_id, uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2);

void su03t_send_multi_device_summary(uint8_t connected_count);

void su03t_send_device_connection_status(uint8_t device_id, bool is_connected);


void su03t_send_blood_pressure_alert(void);  
void su03t_send_heart_rate_alert(void);      
void su03t_send_spo2_alert(void);           

#endif // SU03T_UART_H 