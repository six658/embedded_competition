

#ifndef SLE_SERVER_H
#define SLE_SERVER_H

#include <stdint.h>
#include "sle_ssap_server.h"
#include "errcode.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif 
#endif 


#define SLE_SERVER_TASK_PRIO 24
#define SLE_SERVER_STACK_SIZE 0x2000


typedef struct {
    uint8_t *value;
    uint16_t value_len;
} msg_data_t;


#define SLE_INVALID_CONN_ID 0xFFFF


errcode_t sle_server_init(void);


errcode_t sle_server_send_report_by_uuid(msg_data_t msg_data);


errcode_t sle_server_send_report_by_handle(msg_data_t msg_data);


uint8_t sle_client_is_connected(void);


uint16_t get_connect_id(void);


void app_uart_init_config(void);


void sle_server_print_status(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif 
#endif 

#endif 