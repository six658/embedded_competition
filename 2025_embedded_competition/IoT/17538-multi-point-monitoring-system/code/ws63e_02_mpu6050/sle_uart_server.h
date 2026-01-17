#ifndef SLE_SERVER_H
#define SLE_SERVER_H

#include <stdint.h>
#include "sle_ssap_server.h"
#include "errcode.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 任务相关 */
#define SLE_SERVER_TASK_PRIO 24
#define SLE_SERVER_STACK_SIZE 0x2000

/* UUID 长度定义 */
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16

/* 服务UUID定义 */
#define SLE_UUID_SERVER_SERVICE 0x1234       // 根据实际需求设置
#define SLE_UUID_SERVER_NTF_REPORT 0x5678    // 根据实际需求设置
#define SLE_UUID_TEST_PROPERTIES 0x01         // 根据实际需求设置
#define SLE_UUID_TEST_DESCRIPTOR 0x02         // 根据实际需求设置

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

/* 定义函数指针类型 */
typedef void (*sle_uart_server_msg_queue)(uint8_t *buffer_addr, uint16_t buffer_size);

errcode_t sle_server_init(void);
errcode_t sle_server_send_report_by_uuid(msg_data_t msg_data);
errcode_t sle_server_send_report_by_handle(msg_data_t msg_data);
uint16_t sle_client_is_connected(void);
uint16_t get_connect_id(void);
void app_uart_init_config(void);

/* 修改：移除静态函数的声明 */
void sle_uart_server_register_msg(sle_uart_server_msg_queue sle_uart_server_msg);

#ifdef __cplusplus
}
#endif

#endif