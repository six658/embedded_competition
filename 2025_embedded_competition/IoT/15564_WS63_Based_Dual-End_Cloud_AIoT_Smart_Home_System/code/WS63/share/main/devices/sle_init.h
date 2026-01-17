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

#include "step_motor.h"
#include "DC_motor.h"
#include "bsp.h"


/* 串口接收数据结构体 */
typedef struct {
    uint8_t *value;
    uint16_t value_len;
} msg_data_sle_t;

extern unsigned long g_msg_queue_sle ;
extern unsigned int g_msg_rev_size_sle ;
extern int RSSI_main;
extern int RSSI_vice;
extern uint16_t g_sle_conn_flag;
extern uint8_t no_need_AI_flag;

errcode_t sle_server_init(void);
void app_uart_init_config(void);
errcode_t sle_server_send_report_by_handle(msg_data_sle_t msg_data);


#endif