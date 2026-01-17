

#ifndef VEST_SLE_SERVER_H
#define VEST_SLE_SERVER_H

#include <stdint.h>
#include "errcode.h"
#include "common_def.h"
#include "sle_common.h"
#include "sle_errcode.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif 
#endif 


typedef struct {
    uint8_t header;        
    uint8_t data_type;     
    uint16_t distance;     
    int16_t x_coord;       
    int16_t y_coord;       
    int16_t angle;         
    uint8_t footer;        
} __attribute__((packed)) uwb_packet_t;


typedef struct {
    uint8_t *value;
    uint16_t value_len;
} msg_data_t;


errcode_t vest_sle_server_init(void);


errcode_t vest_sle_server_send_report_by_uuid(msg_data_t msg_data);


errcode_t vest_sle_server_send_report_by_handle(msg_data_t msg_data);


uint8_t vest_sle_client_is_connected(void);


uint16_t vest_get_connect_id(void);


void vest_uart_init_config(void);


void vest_sle_server_print_status(void);


errcode_t vest_send_uwb_data(uint16_t distance, int16_t x_coord, int16_t y_coord, int16_t angle);

#ifdef __cplusplus
#if __cplusplus
}
#endif 
#endif 

#endif  