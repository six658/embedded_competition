
#ifndef SLE_UART_CLIENT_H
#define SLE_UART_CLIENT_H

//==============================================================================
// 系统头文件
//==============================================================================
#include "sle_ssap_client.h"

//==============================================================================
// 函数声明
//==============================================================================
/**
 * @brief 初始化SLE UART客户端
 * @param notification_cb 通知回调函数
 * @param indication_cb 指示回调函数
 */
void sle_uart_client_init(ssapc_notification_callback notification_cb, ssapc_indication_callback indication_cb);

/**
 * @brief 开始SLE扫描
 */
void sle_uart_start_scan(void);

/**
 * @brief 获取SLE连接ID
 * @return 连接ID
 */
uint16_t get_g_sle_uart_conn_id(void);

/**
 * @brief 注册SLE设备管理回调函数
 */
void sle_uart_client_sample_dev_cbk_register(void);

/**
 * @brief 获取SLE发送参数指针
 * @return 发送参数指针
 */
ssapc_write_param_t *get_g_sle_uart_send_param(void);

/**
 * @brief SLE通知回调函数
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param data 接收到的数据
 * @param status 状态码
 */
void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status);

/**
 * @brief SLE指示回调函数
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param data 接收到的数据
 * @param status 状态码
 */
void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status);

#endif // SLE_UART_CLIENT_H