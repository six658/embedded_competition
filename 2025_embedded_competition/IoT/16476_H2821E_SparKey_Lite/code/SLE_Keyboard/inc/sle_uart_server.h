
#ifndef SLE_UART_SERVER_H
#define SLE_UART_SERVER_H

//==============================================================================
// 系统头文件
//==============================================================================
#include <stdint.h>

//==============================================================================
// SLE协议栈头文件
//==============================================================================
#include "sle_ssap_server.h"
#include "errcode.h"

//==============================================================================
// C++兼容性声明
//==============================================================================
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /* __cplusplus */
#endif /* __cplusplus */

//==============================================================================
// 宏定义
//==============================================================================
// Service UUID
#define SLE_UUID_SERVER_SERVICE         0x2222          // 服务UUID

// Property UUID
#define SLE_UUID_SERVER_NTF_REPORT      0x2323          // 通知报告UUID

// Property Property
#define SLE_UUID_TEST_PROPERTIES        (SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE)

// Operation indication
#define SLE_UUID_TEST_OPERATION_INDICATION (SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE)

// Descriptor Property
#define SLE_UUID_TEST_DESCRIPTOR        (SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE)

//==============================================================================
// 类型定义
//==============================================================================
/**
 * @brief SLE UART服务器消息队列回调函数类型
 * @param buffer_addr 缓冲区地址
 * @param buffer_size 缓冲区大小
 */
typedef void (*sle_uart_server_msg_queue)(uint8_t *buffer_addr, uint16_t buffer_size);

//==============================================================================
// 函数声明
//==============================================================================
/**
 * @brief 初始化SLE UART服务器
 * @param ssaps_read_callback 读取请求回调函数
 * @param ssaps_write_callback 写入请求回调函数
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t sle_uart_server_init(ssaps_read_request_callback ssaps_read_callback, 
                               ssaps_write_request_callback ssaps_write_callback);

/**
 * @brief 通过UUID发送报告
 * @param data 要发送的数据
 * @param len 数据长度
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t sle_uart_server_send_report_by_uuid(const uint8_t *data, uint8_t len);

/**
 * @brief 通过句柄发送报告
 * @param data 要发送的数据
 * @param len 数据长度
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t sle_uart_server_send_report_by_handle(const uint8_t *data, uint8_t len);

/**
 * @brief 检查SLE UART客户端是否已连接
 * @return 连接ID，0表示未连接
 */
uint16_t sle_uart_client_is_connected(void);

/**
 * @brief 注册SLE UART服务器消息队列回调
 * @param sle_uart_server_msg 消息队列回调函数
 */
void sle_uart_server_register_msg(sle_uart_server_msg_queue sle_uart_server_msg);

/**
 * @brief 启用SLE服务器回调
 * @return ERRCODE_SUCC 成功，其他值失败
 */
errcode_t sle_enable_server_cbk(void);

/**
 * @brief 设置SLE UART服务器MCS参数
 * @param conn_id 连接ID
 */
void sle_uart_server_sample_set_mcs(uint16_t conn_id);

/**
 * @brief 获取连接ID
 * @return 连接ID
 */
uint16_t get_connect_id(void);

//==============================================================================
// C++兼容性声明结束
//==============================================================================
#ifdef __cplusplus
#if __cplusplus
}
#endif /* __cplusplus */
#endif /* __cplusplus */

#endif