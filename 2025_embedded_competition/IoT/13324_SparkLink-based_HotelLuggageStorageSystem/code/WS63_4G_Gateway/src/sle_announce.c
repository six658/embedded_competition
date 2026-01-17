#include "sle_announce.h"


/* 广播调度间隔12.5ms，单位125us */
#define SLE_ADV_MIN_DEFAULT 0x64
/* 广播调度间隔12.5ms，单位125us */
#define SLE_ADV_MAX_DEFAULT 0x64
/* 广播发送功率 */
#define SLE_ADV_TX_POWER 6

uint8_t sle_mac_addr[SLE_ADDR_LEN];

static uint8_t sle_memset(uint8_t *dest, uint8_t value, uint8_t len)
{
    for (uint8_t i = 0; i < len; i++)
    {
        dest[i] = value;
    }
}


void sle_announce_enable_cbk(uint32_t announce_id, errcode_t status)
{
    sle_print("sle announce enable id:%02x, state:%02x\r\n", announce_id, status);
}

void sle_announce_disable_cbk(uint32_t announce_id, errcode_t status)
{
    sle_print("sle announce disable id:%02x, state:%02x\r\n", announce_id, status);
}

void sle_announce_terminal_cbk(uint32_t announce_id)
{
    sle_print("sle announce terminal id:%02x\r\n", announce_id);
}


/**
 * 注册广播回调函数
 */
void sle_announce_cbk_register(void)
{
    sle_announce_seek_callbacks_t announce_cbks = {0};
    announce_cbks.announce_enable_cb = sle_announce_enable_cbk;
    announce_cbks.announce_disable_cb = sle_announce_disable_cbk;
    announce_cbks.announce_terminal_cb = sle_announce_terminal_cbk;
    sle_announce_seek_register_callbacks(&announce_cbks);
}
/**
 * 设置广播参数（广播）
 *
 * @param sle_adv_handle  广播ID
 * @param sle_adv_interval_min  广播间隔最小值，单位125us
 * @param sle_adv_interval_max  广播间隔最大值，单位125us
 * @param sle_adv_tx_power  广播发送功率
 * @return errcode_t
 * @return ERRCODE_SLE_SUCCESS 成功
 */
errcode_t sle_mesh_set_broadcast_announce_param(uint8_t sle_adv_handle, uint32_t sle_adv_interval_min, uint32_t sle_adv_interval_max, int8_t sle_adv_tx_power)
{
    sle_announce_param_t param = {0};
    get_dev_addr(sle_mac_addr, SLE_ADDR_LEN, 2); /* 2表示NL80211_IFTYPE_STATION */
    param.announce_tx_power = sle_adv_tx_power;
    param.announce_mode = SLE_ANNOUNCE_MODE_NONCONN_SCANABLE;
    param.announce_handle = sle_adv_handle;
    param.announce_gt_role = SLE_ANNOUNCE_ROLE_T_NO_NEGO;
    param.announce_level = SLE_ANNOUNCE_LEVEL_PRIORITY;
    param.announce_channel_map = SLE_ADV_CHANNEL_MAP_DEFAULT;
    param.announce_interval_min = sle_adv_interval_min;
    param.announce_interval_max = sle_adv_interval_max;
    param.own_addr.type = 0;
    memcpy_s(param.own_addr.addr, SLE_ADDR_LEN, sle_mac_addr, SLE_ADDR_LEN);
    errcode_t ret = sle_set_announce_param(sle_adv_handle, &param);
    if (ret != ERRCODE_SLE_SUCCESS)
    {
        sle_print("sle_set_announce_param failed, ret=%d\r\n", ret);
    }
    return ret;
}
/**
 * 设置广播参数（单播）
 *
 * @param sle_adv_handle  广播ID
 * @param sle_adv_interval_min  广播间隔最小值，单位125us
 * @param sle_adv_interval_max  广播间隔最大值，单位125us
 * @param sle_adv_tx_power  广播发送功率
 * @param sle_mesh_peer_addr  广播目标地址
 * @return errcode_t
 * @return ERRCODE_SLE_SUCCESS 成功
 */
errcode_t sle_mesh_set_unicast_announce_param(uint8_t sle_adv_handle, uint32_t sle_adv_interval_min, uint32_t sle_adv_interval_max, int8_t sle_adv_tx_power, uint8_t *sle_mesh_peer_addr)
{
    sle_announce_param_t param = {0};
    get_dev_addr(sle_mac_addr, SLE_ADDR_LEN, 2); /* 2表示NL80211_IFTYPE_STATION */
    param.announce_tx_power = sle_adv_tx_power;
    param.announce_mode = SLE_ANNOUNCE_MODE_CONNECTABLE_DIRECTED;
    param.announce_handle = sle_adv_handle;
    param.announce_gt_role = SLE_ANNOUNCE_ROLE_T_NO_NEGO;
    param.announce_level = SLE_ANNOUNCE_LEVEL_SPECIAL;
    param.announce_channel_map = SLE_ADV_CHANNEL_MAP_DEFAULT;
    param.announce_interval_min = sle_adv_interval_min;
    param.announce_interval_max = sle_adv_interval_max;
    param.own_addr.type = 0;
    param.peer_addr.type = 0;

    memcpy_s(param.own_addr.addr, SLE_ADDR_LEN, sle_mac_addr, SLE_ADDR_LEN);
    sle_print("param.own_addr.addr:%02x %02x %02x %02x %02x %02x\n", param.own_addr.addr[0], param.own_addr.addr[1], param.own_addr.addr[2],
           param.own_addr.addr[3], param.own_addr.addr[4], param.own_addr.addr[5]);
    memcpy_s(param.peer_addr.addr, SLE_ADDR_LEN, sle_mesh_peer_addr, SLE_ADDR_LEN);
    return sle_set_announce_param(sle_adv_handle, &param);
}
/**
 * 设置广播数据
 *
 * 该函数用于设置广播数据
 * @param sle_adv_handle  广播ID
 * @param sle_mesh_comm_value  广播数据结构体(mesh报文协议)
 * @param payload  广播数据（载荷）
 * @return errcode_t
 * @return ERRCODE_SLE_SUCCESS 成功
 */
errcode_t sle_mesh_set_announce_data(uint8_t sle_adv_handle, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t *payload , uint8_t payload_len)
{
    uint16_t idx = 0;
    errcode_t ret;
    uint8_t announce_data[SLE_ADV_DATA_LEN_MAX] = {0};
    uint8_t announce_data_secret[SLE_ADV_DATA_LEN_MAX] = {0};
    sle_announce_data_t data = {0};
    size_t mesh_comm_value_len = sizeof(sle_mesh_comm_value_t);

    memcpy_s(announce_data, mesh_comm_value_len, sle_mesh_comm_value, mesh_comm_value_len);
    idx += mesh_comm_value_len;
    memcpy_s(&announce_data[idx], sizeof(announce_data) - idx, payload, payload_len);
    idx += payload_len;
    // for (size_t i = 0; i < idx; i++)
    // {
    //     sle_print("%02x",announce_data[i]);
    //     /* code */
    // }
    
#ifdef SECRET
    data.announce_data_len = encrypt_data(idx,announce_data,announce_data_secret);
    data.seek_rsp_data_len = data.announce_data_len;
    
    data.announce_data = announce_data_secret;
    data.seek_rsp_data = announce_data_secret;
#else
    data.announce_data_len = idx;
    data.seek_rsp_data_len = idx;
    
    data.announce_data = announce_data;
    data.seek_rsp_data = announce_data;
    
#endif
    ret = sle_set_announce_data(sle_adv_handle, &data);
    sle_print((ret == ERRCODE_SUCC) ? "set announce data success\r\n" : "set announce data failed\r\n");
    return ret;
}
/**
 * 配置默认的广播数据，主要用于首次上电时，发现设备时使用
 * @param sle_adv_handle  广播ID
 */
void sle_mesh_announce_default_data(uint8_t sle_adv_handle)
{
    sle_mesh_set_broadcast_announce_param(sle_adv_handle, SLE_ADV_INTERVAL_MIN_DEFAULT, SLE_ADV_INTERVAL_MAX_DEFAULT, SLE_ADV_TX_POWER_DEFAULT);
    sle_mesh_comm_value_t comm_value = {
        .Company_ID = SLE_UART_MESH_COMPANY_ID_Default,
        .Device_type = SLE_UART_MESH_DEVICE_TYPE_Led,
        .Message_Flag = SLE_UART_MESH_MESSAGE_FLAG_default,
        .TTL = SLE_UART_MESH_TTL_1,
        .Version = SLE_UART_MESH_VERSION_DEFAULT,
    };
    get_dev_addr(sle_mac_addr, SLE_ADDR_LEN, 2); /* 2表示NL80211_IFTYPE_STATION */
    memcpy_s(comm_value.Source_address, SLE_ADDR_LEN, sle_mac_addr, SLE_ADDR_LEN);
    sle_memset(comm_value.Destination_address, 0x00, sizeof(comm_value.Destination_address));
    uint8_t sle_local_name[SLE_MESH_PAYLOAD_MAX_LEN] = {0};
    memcpy(sle_local_name, "SLE_GATEWAY", strlen("SLE_GATEWAY"));
    sle_print("sle_mesh_set_announce_data\r\n");
    sle_mesh_set_announce_data(sle_adv_handle, &comm_value, sle_local_name , SLE_MESH_PAYLOAD_MAX_LEN);
    sle_start_announce(sle_adv_handle);
}
/**
 * 配置灯信息的广播参数
 * @param sle_adv_handle  广播ID
 */
 
/**
 * @brief 单播广播数据
 *
 * 本函数负责开启单播，广播指定的数据给指定的对端设备
 *
 * @param sle_adv_handle  广播ID
 * @param sle_adv_interval_time  广播间隔时间
 * @param sle_mesh_peer_addr  广播目标地址
 * @param sle_mesh_comm_value  广播数据结构体(mesh报文协议)
 * @param payload  广播数据（载荷）
 */
void sle_mesh_unicast_announce_start(uint8_t sle_adv_handle, uint8_t sle_adv_interval_time, uint8_t *sle_mesh_peer_addr, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t *payload )
{
    uint8_t adv_power = 0;
    errcode_t ret;
// 获取当前设备发送功率
#ifdef NV
    get_sle_mesh_adv_power(&adv_power);
#else
    // get_sle_mesh_adv_power_test(&adv_power);
    adv_power = 20;
#endif
    ret = sle_mesh_set_unicast_announce_param(sle_adv_handle, sle_adv_interval_time, sle_adv_interval_time, adv_power, sle_mesh_peer_addr);
    if (ret != ERRCODE_SLE_SUCCESS)
    {
        sle_print("sle_mesh_set_unicast_announce_param failed, ret=%u\r\n", ret);
        return;
    }
    ret = sle_mesh_set_announce_data(sle_adv_handle, sle_mesh_comm_value, payload ,SLE_MESH_PAYLOAD_MAX_LEN);
    if (ret != ERRCODE_SLE_SUCCESS)
    {
        sle_print("sle_mesh_set_announce_data failed, ret=%u\r\n", ret);
        return;
    }
    sle_start_announce(sle_adv_handle);
}


/**
 * @brief 广播数据
 *
 * 本函数负责开启广播，通过广播指定的数据给指定的对端设备
 *
 * @param sle_adv_handle  广播ID
 * @param sle_adv_interval_time  广播间隔时间
 * @param sle_mesh_peer_addr  广播目标地址
 * @param sle_mesh_comm_value  广播数据结构体(mesh报文协议)
 * @param payload  广播数据（载荷）
 */
void sle_mesh_boardcast_announce_start(uint8_t sle_adv_handle, uint8_t sle_adv_interval_time, sle_mesh_comm_value_t *sle_mesh_comm_value, uint8_t *payload ,uint8_t payload_len)
{
    uint8_t adv_power = 0;
    errcode_t ret;
// 获取当前设备发送功率
#ifdef NV
    get_sle_mesh_adv_power(&adv_power);
#else
    // get_sle_mesh_adv_power_test(&adv_power);
    adv_power = 20;
#endif
    ret = sle_mesh_set_broadcast_announce_param(sle_adv_handle, sle_adv_interval_time, sle_adv_interval_time, adv_power);
    if (ret != ERRCODE_SLE_SUCCESS)
    {
        sle_print("sle_mesh_set_unicast_announce_param failed, ret=%u\r\n", ret);
        return;
    }

    ret = sle_mesh_set_announce_data(sle_adv_handle, sle_mesh_comm_value, payload , payload_len);
    if (ret != ERRCODE_SLE_SUCCESS)
    {
        sle_print("sle_mesh_set_announce_data failed, ret=%u\r\n", ret);
        return;
    }
    sle_start_announce(sle_adv_handle);
}



void sle_mesh_stop_announce(uint8_t sle_adv_handle)
{
    sle_stop_announce(sle_adv_handle);
}
/**
 *  
 * 广播配置的设置interval_time: 每条广播的间隔时间 n，参数的意思是n个125us一条广播
 * 
 * 
 * @param time_us 广播时间，单位为微秒（us）
 * @param frequency 广播条数，单位为条数
 * @return 广播间隔时间，单位为微秒（us）

 */
uint8_t sle_mesh_get_adv_interval_time(uint32_t time_us, uint8_t frequency)
{
    uint32_t frequency_us = frequency * 125;
    uint8_t interval_time = time_us / frequency_us;
    return interval_time;
}
