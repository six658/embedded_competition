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

void sle_uart_client_init(ssapc_notification_callback notification_cb, ssapc_indication_callback indication_cb);
/*
初始化 UART 客户端，并注册通知和指示回调函数。
• 参数：
•   notification_cb  ：通知回调函数。
•   indication_cb  ：指示回调函数。
*/
void sle_uart_start_scan(void);
// 启动设备扫描，查找周围的 BLE 设备

uint16_t get_g_sle_uart_conn_id(void);
//获取当前连接的 ID
ssapc_write_param_t *get_g_sle_uart_send_param(void);
/*
• 获取发送参数结构体的指针。
• 返回值：
• 指向   ssapc_write_param_t   结构体的指针。
*/
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status);
/*
• 处理来自服务器的通知。
• 参数：
•   client_id  ：客户端 ID。
•   conn_id  ：连接 ID。
•   data  ：通知数据。
•   status  ：状态码。
*/
void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status);
/*
• 处理来自服务器的指示。
• 参数：
•   client_id  ：客户端 ID。
•   conn_id  ：连接 ID。
•   data  ：指示数据。
•   status  ：状态码。
*/
#endif