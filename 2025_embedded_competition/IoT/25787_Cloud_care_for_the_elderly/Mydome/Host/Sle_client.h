#ifndef SLE_CLIENT_H
#define SLE_CLIENT_H

#include "sle_ssap_client.h"

void sle_client_init(ssapc_notification_callback notification_cb, ssapc_indication_callback indication_cb);

void sle_uart_start_scan(void);

ssapc_write_param_t *get_g_sle_uart_send_param(void);

void Sle_indication(uint8_t client_id, uint16_t conn_id,ssapc_handle_value_t *data,errcode_t status);
void Sle_notification(uint8_t client_id, uint16_t conn_id,ssapc_handle_value_t *data,errcode_t status);
void Sle_Send_ser(uint16_t conn_id,uint8_t *send_buf,uint16_t len);
#endif