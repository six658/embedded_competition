#ifndef __SLE_UART_H__
#define __SLE_UART_H__



#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "pinctrl.h"
#include "uart.h"
// #include "pm_clock.h"
#include "sle_low_latency.h"
#include "stdint.h"

// #define DEBUG


#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER_lzj)
#include "securec.h"
#include "sle_uart_server/sle_uart_server.h"
#include "sle_uart_server/sle_uart_server_adv.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"
#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_lzj)
#define SLE_UART_TASK_STACK_SIZE            0x600
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uart_client.h"
#endif

// uint8_t send_flag;
// uint8_t receive_flag;

#define SLE_UART_TASK_PRIO                  28
#define SLE_UART_TASK_DURATION_MS           2000
// #define SLE_UART_BAUDRATE                   115200       
#define SLE_UART_TRANSFER_SIZE              1024

extern uint8_t g_app_uart_rx_buff[SLE_UART_TRANSFER_SIZE];

// uart_buffer_config_t g_app_uart_buffer_config;


void uart_init_pin(void);


void uart_init_config(void);


#if defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_SERVER_lzj)
// #if 1
#define SLE_UART_SERVER_DELAY_COUNT         5

#define SLE_UART_TASK_STACK_SIZE            0x1200
#define SLE_ADV_HANDLE_DEFAULT              1
#define SLE_UART_SERVER_MSG_QUEUE_LEN       5
#define SLE_UART_SERVER_MSG_QUEUE_MAX_SIZE  32
#define SLE_UART_SERVER_QUEUE_DELAY         0xFFFFFFFF
#define SLE_UART_SERVER_BUFF_MAX_SIZE       800

extern unsigned long g_sle_uart_server_msgqueue_id;
#define SLE_UART_SERVER_LOG                 "[sle uart server]"

void ssaps_server_read_request_cbk(uint8_t server_id,
                                uint16_t conn_id,
                                ssaps_req_read_cb_t *read_cb_para, errcode_t status);


// SLE收到数据，产生写请求回调：
void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para,
                                    errcode_t status);


void sle_uart_server_read_int_handler(const void *buffer, uint16_t length, bool error);



void sle_uart_server_create_msgqueue(void);

void sle_uart_server_delete_msgqueue(void);


void sle_uart_server_write_msgqueue(uint8_t *buffer_addr, uint16_t buffer_size);


int32_t sle_uart_server_receive_msgqueue(uint8_t *buffer_addr, uint32_t *buffer_size);

void sle_uart_server_rx_buf_init(uint8_t *buffer_addr, uint32_t *buffer_size);

void *sle_uart_server_task(const char *arg);


#elif defined(CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_lzj)

// 收到-->> 通知（notification） <<--回调函数
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
                              errcode_t status);

// 收到-->> 指示（indication） <<--回调函数
void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
                            errcode_t status);


// 收到串口消息  -->  给SLE对端发送“写请求”
void sle_uart_client_read_int_handler(const void *buffer, uint16_t length, bool error);


void *sle_uart_client_task(const char *arg);

#endif  /* CONFIG_SAMPLE_SUPPORT_SLE_UART_CLIENT_lzj */



#endif
