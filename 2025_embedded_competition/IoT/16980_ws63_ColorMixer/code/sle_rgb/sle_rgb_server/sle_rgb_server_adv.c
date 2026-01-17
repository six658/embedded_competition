#include "securec.h"
#include "errcode.h"
#include "osal_debug.h"
#include "sle_common.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"
#include "sle_rgb_server.h"
#include "sle_rgb_server_adv.h"

#define NAME_MAX_LENGTH 20
#define SLE_ADV_INTERVAL_DEFAULT 0xA0 // 100ms
#define SLE_CONN_INTERVAL_DEFAULT 0x50 // 100ms
#define SLE_CONN_SUPERVISION_TIMEOUT_DEFAULT 0x1F4
#define SLE_ADV_TX_POWER 20
#define SLE_ADV_DATA_LEN_MAX 251

static uint8_t sle_local_name[NAME_MAX_LENGTH] = "RGB_TCS3200_Server";

// 广播启用回调
void sle_announce_enable_cbk(uint32_t announce_id, errcode_t status) {
    if (status == ERRCODE_SLE_SUCCESS) {
        printf("[SLE_ADV] Announce start success, handle: %u\r\n", announce_id);
    } else {
        printf("[SLE_ADV] Announce start failed, status: %d\r\n", status);
    }
}

// 广播禁用回调
void sle_announce_disable_cbk(uint32_t announce_id, errcode_t status) {
    printf("[SLE_ADV] Announce stop, handle: %u, status: %d\r\n", announce_id, status);
}

// 广播终止回调
void sle_announce_terminal_cbk(uint32_t announce_id) {
    printf("[SLE_ADV] Announce terminated, handle: %u\r\n", announce_id);
}

// 注册广播回调
void sle_announce_register_cbks(void) {
    sle_announce_seek_callbacks_t cbk = {0};
    cbk.announce_enable_cb = sle_announce_enable_cbk;
    cbk.announce_disable_cb = sle_announce_disable_cbk;
    cbk.announce_terminal_cb = sle_announce_terminal_cbk;
    sle_announce_seek_register_callbacks(&cbk);
}

static uint16_t sle_set_adv_data(uint8_t *adv_data)
{
    uint16_t idx = 0;
    uint16_t service_uuid = SLE_UUID_SERVER_SERVICE;
    // 注意：这里的长度是 length + data, 所以是 1 + sizeof(uuid)
    adv_data[idx++] = 1 + sizeof(service_uuid); 
    adv_data[idx++] = SLE_ADV_DATA_TYPE_COMPLETE_LIST_OF_16BIT_SERVICE_UUIDS;
    (void)memcpy_s(&adv_data[idx], SLE_ADV_DATA_LEN_MAX - idx, &service_uuid, sizeof(service_uuid));
    idx += sizeof(service_uuid);
    return idx;
}

static uint16_t sle_set_scan_response_data(uint8_t *scan_rsp_data)
{
    uint16_t idx = 0;
    uint8_t name_len = (uint8_t)strlen((char *)sle_local_name);
    scan_rsp_data[idx++] = name_len + 1;
    scan_rsp_data[idx++] = SLE_ADV_DATA_TYPE_COMPLETE_LOCAL_NAME;
    (void)memcpy_s(&scan_rsp_data[idx], SLE_ADV_DATA_LEN_MAX - idx, sle_local_name, name_len);
    idx += name_len;
    return idx;
}

errcode_t sle_rgb_server_adv_init(void)
{
    errcode_t ret;
    sle_announce_param_t param = {0};

    // ====================== 【唯一的修改点】 ======================
    // MAC地址 11:22:33:44:55:66 必须以反向字节序存储在数组中
    uint8_t mac[SLE_ADDR_LEN] = {0x66, 0x55, 0x44, 0x33, 0x22, 0x11};
    // =============================================================
    
    // 你原来的代码可能是 param.own_addr.type = SLE_ADDR_TYPE_PUBLIC;
    // 如果编译报错，尝试使用编译器建议的宏名，例如：
    param.own_addr.type = SLE_ADDRESS_TYPE_PUBLIC; 
    
    (void)memcpy_s(param.own_addr.addr, SLE_ADDR_LEN, mac, SLE_ADDR_LEN);

    param.announce_handle = SLE_ADV_HANDLE_DEFAULT;
    param.announce_mode = SLE_ANNOUNCE_MODE_CONNECTABLE_SCANABLE;
    param.announce_level = SLE_ANNOUNCE_LEVEL_NORMAL;
    param.announce_channel_map = 0x07;
    param.announce_interval_min = SLE_ADV_INTERVAL_DEFAULT;
    param.announce_interval_max = SLE_ADV_INTERVAL_DEFAULT;
    param.conn_interval_min = SLE_CONN_INTERVAL_DEFAULT;
    param.conn_interval_max = SLE_CONN_INTERVAL_DEFAULT;
    param.conn_supervision_timeout = SLE_CONN_SUPERVISION_TIMEOUT_DEFAULT;
    param.announce_tx_power = SLE_ADV_TX_POWER;
    ret = sle_set_announce_param(SLE_ADV_HANDLE_DEFAULT, &param);
    if (ret != ERRCODE_SLE_SUCCESS) { return ret; }

    sle_announce_data_t data = {0};
    static uint8_t announce_data[SLE_ADV_DATA_LEN_MAX] = {0};
    static uint8_t scan_rsp_data[SLE_ADV_DATA_LEN_MAX] = {0};
    data.announce_data = announce_data;
    data.announce_data_len = sle_set_adv_data(announce_data);
    data.seek_rsp_data = scan_rsp_data;
    data.seek_rsp_data_len = sle_set_scan_response_data(scan_rsp_data);
    ret = sle_set_announce_data(SLE_ADV_HANDLE_DEFAULT, &data);
    if (ret != ERRCODE_SLE_SUCCESS) { return ret; }
    
    return sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
}