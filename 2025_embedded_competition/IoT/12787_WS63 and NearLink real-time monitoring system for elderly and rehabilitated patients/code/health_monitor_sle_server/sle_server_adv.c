

#include "soc_osal.h"
#include "uapi_crc.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"
#include "securec.h"
#include "sle_server_adv.h"
#include "errcode.h"
#include "osal_addr.h"
#include "product.h"
#include "sle_common.h"
#include "osal_debug.h"
#include "osal_task.h"
#include "string.h"


#define NAME_MAX_LENGTH 10

#define SLE_CONN_INTV_MIN_DEFAULT 0x32

#define SLE_CONN_INTV_MAX_DEFAULT 0x32

#define SLE_ADV_INTERVAL_MIN_DEFAULT 0xC8

#define SLE_ADV_INTERVAL_MAX_DEFAULT 0xC8

#define SLE_CONN_SUPERVISION_TIMEOUT_DEFAULT 0x1F4

#define SLE_CONN_MAX_LATENCY 0x1F3

#define SLE_ADV_TX_POWER 20

#define SLE_ADV_HANDLE_DEFAULT 1

#define SLE_ADV_DATA_LEN_MAX 251

static uint8_t g_sle_local_name[NAME_MAX_LENGTH] = "health_sl";

static uint16_t sle_set_adv_local_name(uint8_t *adv_data, uint16_t max_len)
{
    errno_t ret;
    uint8_t index = 0;

    uint8_t *local_name = g_sle_local_name;
    uint8_t local_name_len = sizeof(g_sle_local_name) - 1;
    printf("[%s] local_name_len = %d\r\n", __FUNCTION__, local_name_len);
    printf("[%s] local_name: ", __FUNCTION__);
    for (uint8_t i = 0; i < local_name_len; i++) {
        printf("0x%02x ", local_name[i]);
    }
    printf("\r\n");
    adv_data[index++] = local_name_len + 1;
    adv_data[index++] = SLE_ADV_DATA_TYPE_COMPLETE_LOCAL_NAME;
    ret = memcpy_s(&adv_data[index], max_len - index, local_name, local_name_len);
    if (ret != EOK) {
        printf("[%s] memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    return (uint16_t)index + local_name_len;
}

static uint16_t sle_set_adv_data(uint8_t *adv_data)
{
    size_t len = 0;
    uint16_t idx = 0;
    errno_t ret = 0;

    len = sizeof(struct sle_adv_common_value);
    struct sle_adv_common_value adv_disc_level = {
        .length = len - 1,
        .type = SLE_ADV_DATA_TYPE_DISCOVERY_LEVEL,
        .value = SLE_ANNOUNCE_LEVEL_NORMAL,
    };
    ret = memcpy_s(&adv_data[idx], SLE_ADV_DATA_LEN_MAX - idx, &adv_disc_level, len);
    if (ret != EOK) {
        printf("[%s] adv_disc_level memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    idx += len;

    len = sizeof(struct sle_adv_common_value);
    struct sle_adv_common_value adv_access_mode = {
        .length = len - 1,
        .type = SLE_ADV_DATA_TYPE_ACCESS_MODE,
        .value = 0,
    };
    ret = memcpy_s(&adv_data[idx], SLE_ADV_DATA_LEN_MAX - idx, &adv_access_mode, len);
    if (ret != EOK) {
        printf("[%s] adv_access_mode memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    idx += len;

    
    struct sle_adv_service_uuid {
        uint8_t length;
        uint8_t type;
        uint16_t service_uuid;
    } __attribute__((packed));
    
    struct sle_adv_service_uuid service_uuid_data = {
        .length = 3, 
        .type = SLE_ADV_DATA_TYPE_COMPLETE_LIST_OF_16BIT_SERVICE_UUIDS,
        .service_uuid = 0xABCD 
    };
    
    ret = memcpy_s(&adv_data[idx], SLE_ADV_DATA_LEN_MAX - idx, &service_uuid_data, sizeof(service_uuid_data));
    if (ret != EOK) {
        printf("[%s] service_uuid memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    idx += sizeof(service_uuid_data);
    
    printf("[%s] 已添加服务UUID 0xABCD 到广播数据\r\n", __FUNCTION__);

    return idx;
}

static uint16_t sle_set_scan_response_data(uint8_t *scan_rsp_data)
{
    uint16_t idx = 0;
    errno_t ret;
    size_t scan_rsp_data_len = sizeof(struct sle_adv_common_value);

    struct sle_adv_common_value tx_power_level = {
        .length = scan_rsp_data_len - 1,
        .type = SLE_ADV_DATA_TYPE_TX_POWER_LEVEL,
        .value = SLE_ADV_TX_POWER,
    };
    ret = memcpy_s(scan_rsp_data, SLE_ADV_DATA_LEN_MAX, &tx_power_level, scan_rsp_data_len);
    if (ret != EOK) {
        printf("[%s] scan response data memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    idx += scan_rsp_data_len;

    
    idx += sle_set_adv_local_name(&scan_rsp_data[idx], SLE_ADV_DATA_LEN_MAX - idx);
    return idx;
}

static int sle_set_default_announce_param(void)
{
    errno_t ret;
    sle_announce_param_t param = {0};
    uint8_t index;
    unsigned char local_addr[SLE_ADDR_LEN] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06};
    param.announce_mode = SLE_ANNOUNCE_MODE_CONNECTABLE_SCANABLE;
    param.announce_handle = SLE_ADV_HANDLE_DEFAULT;
    param.announce_gt_role = SLE_ANNOUNCE_ROLE_T_CAN_NEGO;
    param.announce_level = SLE_ANNOUNCE_LEVEL_NORMAL;
    param.announce_channel_map = SLE_ADV_CHANNEL_MAP_DEFAULT;
    param.announce_interval_min = SLE_ADV_INTERVAL_MIN_DEFAULT;
    param.announce_interval_max = SLE_ADV_INTERVAL_MAX_DEFAULT;
    param.conn_interval_min = SLE_CONN_INTV_MIN_DEFAULT;
    param.conn_interval_max = SLE_CONN_INTV_MAX_DEFAULT;
    param.conn_max_latency = SLE_CONN_MAX_LATENCY;
    param.conn_supervision_timeout = SLE_CONN_SUPERVISION_TIMEOUT_DEFAULT;
    param.announce_tx_power = SLE_ADV_TX_POWER;
    param.own_addr.type = 0;
    ret = memcpy_s(param.own_addr.addr, SLE_ADDR_LEN, local_addr, SLE_ADDR_LEN);
    if (ret != EOK) {
        printf("[%s] data memcpy fail\r\n", __FUNCTION__);
        return 0;
    }
    printf("[%s] sle_local addr: ", __FUNCTION__);
    for (index = 0; index < SLE_ADDR_LEN; index++) {
        printf("0x%02x ", param.own_addr.addr[index]);
    }
    printf("\r\n");
    return sle_set_announce_param(param.announce_handle, &param);
}

static int sle_set_default_announce_data(void)
{
    errcode_t ret;
    uint8_t announce_data_len = 0;
    uint8_t seek_data_len = 0;
    sle_announce_data_t data = {0};
    uint8_t adv_handle = SLE_ADV_HANDLE_DEFAULT;
    uint8_t announce_data[SLE_ADV_DATA_LEN_MAX] = {0};
    uint8_t seek_rsp_data[SLE_ADV_DATA_LEN_MAX] = {0};
    uint8_t data_index = 0;

    announce_data_len = sle_set_adv_data(announce_data);
    data.announce_data = announce_data;
    data.announce_data_len = announce_data_len;

    printf("[%s] data.announce_data_len = %d\r\n", __FUNCTION__, data.announce_data_len);
    printf("[%s] data.announce_data: ", __FUNCTION__);
    for (data_index = 0; data_index < data.announce_data_len; data_index++) {
        printf("0x%02x ", data.announce_data[data_index]);
    }
    printf("\r\n");

    seek_data_len = sle_set_scan_response_data(seek_rsp_data);
    data.seek_rsp_data = seek_rsp_data;
    data.seek_rsp_data_len = seek_data_len;

    printf("[%s] data.seek_rsp_data_len = %d\r\n", __FUNCTION__, data.seek_rsp_data_len);
    printf("[%s] data.seek_rsp_data: ", __FUNCTION__);
    for (data_index = 0; data_index < data.seek_rsp_data_len; data_index++) {
        printf("0x%02x ", data.seek_rsp_data[data_index]);
    }
    printf("\r\n");

    ret = sle_set_announce_data(adv_handle, &data);
    if (ret == ERRCODE_SLE_SUCCESS) {
        printf("[%s] set announce data success.\r\n", __FUNCTION__);
    } else {
        printf("[%s] set adv param fail.\r\n", __FUNCTION__);
    }
    return ERRCODE_SLE_SUCCESS;
}

static void sle_announce_enable_cbk(uint32_t announce_id, errcode_t status)
{
    printf("[%s]  id:%02x, state:%x\r\n", __FUNCTION__, announce_id, status);
}

static void sle_announce_disable_cbk(uint32_t announce_id, errcode_t status)
{
    printf("[%s] id:%02x, state:%x\r\n", __FUNCTION__, announce_id, status);
}

static void sle_announce_terminal_cbk(uint32_t announce_id)
{
    printf("[%s] id:%02x\r\n", __FUNCTION__, announce_id);
}

errcode_t sle_announce_register_cbks(void)
{
    errcode_t ret = 0;
    sle_announce_seek_callbacks_t seek_cbks = {0};
    seek_cbks.announce_enable_cb = sle_announce_enable_cbk;
    seek_cbks.announce_disable_cb = sle_announce_disable_cbk;
    seek_cbks.announce_terminal_cb = sle_announce_terminal_cbk;
    ret = sle_announce_seek_register_callbacks(&seek_cbks);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}

errcode_t sle_server_adv_init(void)
{
    errcode_t ret;
    sle_set_default_announce_param();
    sle_set_default_announce_data();
    ret = sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}