#ifndef SU03T_UART_H
#define SU03T_UART_H

#include "errcode.h"
#include <stdbool.h>


typedef struct {
    uint8_t heart_rate;    
    uint8_t systolic;      
    uint8_t diastolic;     
    uint8_t spo2;          
    bool data_available;   
} health_data_t;


errcode_t su03t_uart_task_init(void);


void su03t_send_fall_alert(void);


void su03t_send_fall_alert_with_data(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2);


void su03t_send_blood_pressure_alert(void);


void su03t_send_heart_rate_alert(void);


void su03t_send_spo2_alert(void);


void su03t_update_health_data(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2);


void su03t_send_health_data_response(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2);


health_data_t* su03t_get_health_data(void);


void su03t_test_set_health_data(uint8_t heart_rate, uint8_t systolic, uint8_t diastolic, uint8_t spo2);

#endif // SU03T_UART_H 