/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: SLE UART sample of client. \n
 *
 * History: \n
 * 2023-04-03, Create file. \n
 */

#ifndef SLE_UART_CLIENT_H
#define SLE_UART_CLIENT_H

#include "sle_ssap_client.h"
#include "common_def.h"

#define MAX_DATA_LEN 20

// 外部访问数据变量
extern char data_str[MAX_DATA_LEN + 1];
extern volatile int s_new_data_available;

void sle_uart_client_init(ssapc_notification_callback notification_cb, 
                          ssapc_indication_callback indication_cb);
void sle_uart_start_scan(void);
uint16_t get_g_sle_uart_conn_id(void);
ssapc_write_param_t *get_g_sle_uart_send_param(void);
void sle_uart_client_app_init(void);


#endif