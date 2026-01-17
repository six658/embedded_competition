#ifndef SLE_MY_SERVER_H
#define SLE_MY_SERVER_H
#include <stdint.h>
#include "sle_ssap_server.h"
#include "errcode.h"
#include "app_init.h"
#include "watchdog.h"
#include "tcxo.h"
#include "systick.h"
#include "los_memory.h"
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "soc_osal.h"
#include "common_def.h"
#include "pm_clock.h"

#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "sle_transmition_manager.h"
#include "nv.h"

#include "server_adv.h"
//以后如果有新的属性添加，新的uuid应该就可以添加在这边
/* Service UUID */
#define SLE_UUID_SERVER_SERVICE        0x2222

/* Property UUID */
#define SLE_UUID_SERVER_NTF_REPORT     0x2323
/* Property Property */
#define SLE_UUID_TEST_PROPERTIES  (SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE)

/* Operation indication */
#define SLE_UUID_TEST_OPERATION_INDICATION  (SSAP_OPERATE_INDICATION_BIT_READ | \
                                             SSAP_OPERATE_INDICATION_BIT_WRITE | \
                                             SSAP_OPERATE_INDICATION_BIT_NOTIFY)
// '|'
/* Descriptor Property */
#define SLE_UUID_TEST_DESCRIPTOR   (SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE)


typedef struct sle_link_state_info {
    uint16_t conn_id;               /* 链路Id */
    uint8_t link_state;             /* 链路状态 */
} sle_link_state_info_t;

errcode_t sle_my_enable_server_cbk(void);

// SLE服务器相关函数声明
uint16_t sle_my_client_is_connected(void);
errcode_t sle_server_send_report_by_handle(const uint8_t *data, uint16_t len);
errcode_t sle_my_server_init(ssaps_read_request_callback ssaps_read_callback, ssaps_write_request_callback ssaps_write_callback);
void ssaps_server_read_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_read_cb_t *read_cb_para, errcode_t status);
void ssaps_server_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para, errcode_t status);

// 全局变量声明
extern uint16_t server_send_time;

#endif