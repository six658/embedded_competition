#ifndef SLE_INIT_H
#define SLE_INIT_H

#include "uart.h"
#include "securec.h"
#include "sle_errcode.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "sle_server_adv.h"
#include "sle_server.h"
#include "pinctrl.h"
#include "soc_osal.h"

/* 串口接收数据结构体 */
typedef struct {
    uint8_t *value;
    uint16_t value_len;
} msg_data_t;

extern unsigned long g_msg_queue ;
extern unsigned int g_msg_rev_size ;
extern uint8_t *sle_rssi_buffer;


errcode_t sle_server_init(void);
void app_uart_init_config(void);
errcode_t sle_server_send_report_by_handle(msg_data_t msg_data);


#endif