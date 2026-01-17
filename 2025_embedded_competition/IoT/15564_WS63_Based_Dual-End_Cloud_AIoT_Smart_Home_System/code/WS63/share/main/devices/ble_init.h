#ifndef BLE_INIT_H
#define BLE_INIT_H

#include "errcode.h"
#include "bts_def.h"
#include "securec.h"
#include "ble_server.h"
#include "bts_gatt_stru.h"
#include "bts_gatt_server.h"
#include "bts_le_gap.h"
#include "ble_server_adv.h"

#include "soc_osal.h"
#include "osal_addr.h"

#include "platform_core.h"
#include "cmsis_os2.h"

#include "hal_bsp_ssd1306.h"
#include "bsp.h"
#include "wifi_connect.h"

typedef struct {                                     
    bd_addr_t addr;          // 设备地址（门牌号）
    bt_uuid_t app_uuid;  // 服务UUID（招牌）
    uint8_t server_id;       // 服务器ID（商店编号）
    uint8_t local_name[15];  // 该 Server 的设备名称（非全局）
} ble_server_config_t;




typedef struct {
    uint8_t *value;
    uint16_t value_len;
} msg_data_t;



//extern osMessageQueueId_t g_msg_queue ;
extern unsigned long g_msg_queue_ble;
extern unsigned int g_msg_rev_size_ble;
extern char *wifi;
extern char *wifi_SSID;
extern char *wifi_PASSWORD;
extern char *lhj_ip;
extern char *orange;
extern uint8_t orange_connection_state;
extern uint8_t ble_need_reset;
//void ble_server_init(void);
void ble_server_init(ble_server_config_t *config);
errcode_t ble_server_send_report(uint8_t *data, uint16_t len,uint16_t conn_id);
int handle_wifi_change(ble_server_config_t *config);
//void app_uart_init_config(void);

#endif