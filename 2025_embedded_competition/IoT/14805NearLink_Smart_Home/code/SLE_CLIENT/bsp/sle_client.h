
#ifndef SLE_CLIENT_H
#define SLE_CLIENT_H

#include "sle_ssap_client.h"
/* 任务相关 */
#define SLE_SERVER_TASK_PRIO 24
#define SLE_SERVER_STACK_SIZE 0x2000

/* 串口接收数据结构体 */
typedef struct {
    uint8_t *value;
    uint16_t value_len;
} sle_msg_data_t;
/* 串口接收io */

#define CONFIG_UART_TXD_PIN 17
#define CONFIG_UART_RXD_PIN 18
#define CONFIG_UART_PIN_MODE 1
#define CONFIG_UART_ID UART_BUS_0

extern unsigned long g_msg_queue;
extern unsigned int g_msg_rev_size;
extern uint16_t g_sle_uart_conn_id;
extern ssapc_write_param_t g_sle_send_param;
extern char sle_recv[256];

void sle_client_init(void);

void sle_uart_start_scan(void);

void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status);
void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status);
void app_uart_init_config(void);
void client_send_command(sle_msg_data_t msg_data);

void sle_client_launch(void);

#endif