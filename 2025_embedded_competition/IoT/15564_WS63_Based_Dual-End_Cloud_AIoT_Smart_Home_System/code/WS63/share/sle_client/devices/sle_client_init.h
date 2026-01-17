#ifndef SLE_CLIENT_INIT_H
#define SLE_CLIENT_INIT_H

#include "sle_ssap_client.h"

#include "common_def.h"
#include "soc_osal.h"
#include "securec.h"
#include "product.h"
#include "bts_le_gap.h"
#include "uart.h"
#include "pinctrl.h"
#include "stdlib.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"


/* 任务相关 */
#define SLE_SERVER_TASK_PRIO 24
#define SLE_SERVER_STACK_SIZE 0x2000
/* 串口接收数据结构体 */
typedef struct {
    uint8_t *value;
    uint16_t value_len;
} msg_data_t;
/* 串口接收io */
#define CONFIG_UART_TXD_PIN 17
#define CONFIG_UART_RXD_PIN 18
#define CONFIG_UART_PIN_MODE 1
#define CONFIG_UART_ID UART_BUS_0
void sle_client_init(void);

void sle_uart_start_scan(void);

void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status);
void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status);
void app_uart_init_config(void);

//自己添加
//extern int8_t rssi_value;
extern unsigned long g_msg_queue ;
extern unsigned int g_msg_rev_size;
extern ssapc_write_param_t g_sle_send_param ;
extern uint16_t g_sle_uart_conn_id ;

extern int32_t rssi_k_main;
extern int32_t rssi_k_vice;
extern int8_t rssi_main;
extern int8_t rssi_vice;





#endif