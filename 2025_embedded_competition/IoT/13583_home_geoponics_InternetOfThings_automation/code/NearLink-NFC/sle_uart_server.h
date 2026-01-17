/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: SLE uart server Config. \n
 *
 * History: \n
 * 2023-07-17, Create file. \n
 */

#ifndef SLE_UART_SERVER_H
#define SLE_UART_SERVER_H

#include <stdint.h>
#include "sle_ssap_server.h"
#include "errcode.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif /* __cplusplus */
#endif /* __cplusplus */

/* Service UUID */
#define SLE_UUID_SERVER_SERVICE        0x2222//定义了 UART 服务的 UUID

/* Property UUID */
#define SLE_UUID_SERVER_NTF_REPORT     0x2323//定义了通知报告的属性 UUID。

/* Property Property */
#define SLE_UUID_TEST_PROPERTIES  (SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE)//定义了属性的权限，包括读和写。

/* Operation indication */
#define SLE_UUID_TEST_OPERATION_INDICATION  (SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE)
//定义了操作指示，包括读和写。
/* Descriptor Property */
#define SLE_UUID_TEST_DESCRIPTOR   (SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE)
//定义了描述符的权限，包括读和写
errcode_t sle_uart_server_init(ssaps_read_request_callback ssaps_read_callback, ssaps_write_request_callback
    ssaps_write_callback);
//初始化 UART 服务器
//初始化 UART 服务器，注册读取和写入回调函数
//ssaps_read_callback  ：读取请求回调函数
//ssaps_write_callback  ：写入请求回调函数。
// ERRCODE_SLE_SUCCESS  ：成功。
//ERRCODE_SLE_FAIL  ：失败。
errcode_t sle_uart_server_send_report_by_uuid(const uint8_t *data, uint8_t len);
/*通过 UUID 发送数据给对端设备
参数
 data  ：要发送的数据。
 len  ：数据长度。
返回值
ERRCODE_SLE_SUCCESS  ：成功
 ERRCODE_SLE_FAIL  ：失败。
*/
errcode_t sle_uart_server_send_report_by_handle(const uint8_t *data, uint16_t len);
/*
通过句柄发送数据给对端设备
参数
 data  ：要发送的数据。
   len  ：数据长度。
 返回值：
  ERRCODE_SLE_SUCCESS  ：成功。
   ERRCODE_SLE_FAIL  ：失败
*/
uint16_t sle_uart_client_is_connected(void);
/*
 检查是否有客户端连接到 UART 服务器。
  连接的客户端数量。
*/
typedef void (*sle_uart_server_msg_queue)(uint8_t *buffer_addr, uint16_t buffer_size);
/*
注册一个消息队列回调函数
sle_uart_server_msg  ：消息队列回调函数
*/
void sle_uart_server_register_msg(sle_uart_server_msg_queue sle_uart_server_msg);
/*
获取当前连接的 ID。
*/
uint16_t get_connect_id(void);

#ifdef __cplusplus
#if __cplusplus
}
#endif /* __cplusplus */
#endif /* __cplusplus */

#endif