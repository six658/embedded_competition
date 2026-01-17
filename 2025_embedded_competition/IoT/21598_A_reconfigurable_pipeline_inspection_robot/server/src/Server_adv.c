/*
# Copyright (C) 2024 HiHope Open Source Organization .
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
*/
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "sle_common.h"
#include "sle_device_discovery.h"
#include "sle_errcode.h"
#include "../inc/SLE_LED_Server_adv.h"

#include "cmsis_os2.h"
#include "debug_print.h"

/* 设备名称最大长度 */
#define NAME_MAX_LENGTH 15
/* 连接调度间隔12.5ms，单位125us 0x64:十六进制数，表示十进制的 100*/
#define SLE_CONN_INTV_MIN_DEFAULT 0x64
/* 连接调度间隔12.5ms，单位125us */
#define SLE_CONN_INTV_MAX_DEFAULT 0x64
/* 连接调度间隔25ms，单位125us 0xC8：十六进制数，表示十进制的 200*/
#define SLE_ADV_INTERVAL_MIN_DEFAULT 0xC8
/* 连接调度间隔25ms，单位125us */
#define SLE_ADV_INTERVAL_MAX_DEFAULT 0xC8
/* 超时时间5000ms，单位10ms 0x1F4：十六进制数，表示十进制的 500*/
#define SLE_CONN_SUPERVISION_TIMEOUT_DEFAULT 0x1F4
/* 超时时间4990ms，单位10ms 十六进制数，表示十进制的 499*/
#define SLE_CONN_MAX_LATENCY 0x1F3
/* 广播发送功率 */
#define SLE_ADV_TX_POWER 10
/* 广播ID */
#define SLE_ADV_HANDLE_DEFAULT 1
/* 最大广播数据长度 */
#define SLE_ADV_DATA_LEN_MAX 251
/* 广播名称 */
static uint8_t sle_local_name[NAME_MAX_LENGTH] = {'S', 'L', 'E', '_', 'L', 'E', 'D', '_',
                                                  'S', 'E', 'R', 'V', 'E', 'R', '\0'};

/**
 * 设置广播本地名称
 * @param adv_data 广播数据缓冲区
 * @param max_len 最大长度
 * @return 设置的数据长度
 */
static uint16_t example_sle_set_adv_local_name(uint8_t *adv_data, uint16_t max_len)
{
    errno_t ret = -1;
    uint8_t index = 0;

    uint8_t *local_name = sle_local_name;
    uint8_t local_name_len = (uint8_t)strlen((char *)local_name);
    
    // 打印本地名称
    for (uint8_t i = 0; i < local_name_len; i++) {
        PRINT("[SLE Adv] local_name[%d] = 0x%02x\r\n", i, local_name[i]);
    }

    // 设置广播数据格式
    adv_data[index++] = local_name_len + 1; // 长度字段
    adv_data[index++] = SLE_ADV_DATA_TYPE_COMPLETE_LOCAL_NAME; // 类型字段
    
    // 拷贝名称数据
    ret = memcpy_s(&adv_data[index], max_len - index, local_name, local_name_len);
    if (ret != EOK) {
        PRINT("[SLE Adv] memcpy fail\r\n");
        return 0;
    }
    return (uint16_t)index + local_name_len;
}

/**
 * 设置广播数据
 * @param adv_data 广播数据缓冲区
 * @return 设置的数据长度
 */
static uint16_t example_sle_set_adv_data(uint8_t *adv_data)
{
    size_t len = 0;
    uint16_t idx = 0;
    errno_t ret = 0;

    // 设置发现级别
    len = sizeof(struct sle_adv_common_value);
    struct sle_adv_common_value adv_disc_level = {
        .length = len - 1,
        .type = SLE_ADV_DATA_TYPE_DISCOVERY_LEVEL,
        .value = SLE_ANNOUNCE_LEVEL_NORMAL, // 正常发现级别
    };
    ret = memcpy_s(&adv_data[idx], SLE_ADV_DATA_LEN_MAX - idx, &adv_disc_level, len);
    if (ret != EOK) {
        PRINT("[SLE Adv] adv_disc_level memcpy fail\r\n");
        return 0;
    }
    idx += len;

    // 设置访问模式
    len = sizeof(struct sle_adv_common_value);
    struct sle_adv_common_value adv_access_mode = {
        .length = len - 1,
        .type = SLE_ADV_DATA_TYPE_ACCESS_MODE,
        .value = 0, // 访问模式
    };
    ret = memcpy_s(&adv_data[idx], SLE_ADV_DATA_LEN_MAX - idx, &adv_access_mode, len);
    if (ret != EOK) {
        PRINT("[SLE Adv] memcpy fail\r\n");
        return 0;
    }
    idx += len;
    return idx;
}

/**
 * 设置扫描响应数据
 * @param scan_rsp_data 扫描响应数据缓冲区
 * @return 设置的数据长度
 */
static uint16_t example_sle_set_scan_response_data(uint8_t *scan_rsp_data)
{
    uint16_t idx = 0;
    errno_t ret = -1;
    size_t scan_rsp_data_len = sizeof(struct sle_adv_common_value);

    // 设置发射功率级别
    struct sle_adv_common_value tx_power_level = {
        .length = scan_rsp_data_len - 1,
        .type = SLE_ADV_DATA_TYPE_TX_POWER_LEVEL,
        .value = SLE_ADV_TX_POWER, // 发射功率
    };
    ret = memcpy_s(scan_rsp_data, SLE_ADV_DATA_LEN_MAX, &tx_power_level, scan_rsp_data_len);
    if (ret != EOK) {
        PRINT("[SLE Adv] sle scan response data memcpy fail\r\n");
        return 0;
    }
    idx += scan_rsp_data_len;

    /* 设置本地名称 */
    idx += example_sle_set_adv_local_name(&scan_rsp_data[idx], SLE_ADV_DATA_LEN_MAX - idx);
    return idx;
}

// 本地地址: 0x04 : Demo编号, 从1开始; 0x01, 0x06, 0x08 : Hoperun地址; 0x06, 0x03 : WS63
static uint8_t g_sle_local_addr[SLE_ADDR_LEN] = {0x04, 0x01, 0x06, 0x08, 0x06, 0x03};

/**
 * 设置SLE地址
 */
static void example_sle_set_addr(void)
{
    uint8_t *addr = g_sle_local_addr;

    sle_addr_t sle_addr = {0};
    sle_addr.type = 0;
    if (memcpy_s(sle_addr.addr, SLE_ADDR_LEN, addr, SLE_ADDR_LEN) != EOK) {
        PRINT("[SLE Adv] addr memcpy fail \r\n");
    }

    if (sle_set_local_addr(&sle_addr) == ERRCODE_SUCC) {
        PRINT("[SLE Adv] set sle addr SUCC \r\n");
    }
}

// 本地设备名称
static uint8_t g_local_device_name[] = {'s', 'l', 'e', '_', 'l', 'e', 'd', '_', 's', 'e', 'r', 'v', 'e', 'r'};

/**
 * 设置设备名称
 */
static void example_sle_set_name(void)
{
    errcode_t ret = ERRCODE_SUCC;
    ret = sle_set_local_name(g_local_device_name, sizeof(g_local_device_name));
    if (ret != ERRCODE_SUCC) {
        PRINT("[SLE Adv] set local name fail, ret:%x\r\n", ret);
    }
}

/**
 * 设置默认广播参数
 * @return 错误码
 */
static errcode_t example_sle_set_default_announce_param(void)
{
    sle_announce_param_t param = {0};
    param.announce_mode = SLE_ANNOUNCE_MODE_CONNECTABLE_SCANABLE; // 可连接可扫描模式
    param.announce_handle = SLE_ADV_HANDLE_DEFAULT;               // 广播句柄
    param.announce_gt_role = SLE_ANNOUNCE_ROLE_T_CAN_NEGO;        // 广播角色
    param.announce_level = SLE_ANNOUNCE_LEVEL_NORMAL;             // 广播级别
    param.announce_channel_map = SLE_ADV_CHANNEL_MAP_DEFAULT;     // 广播通道映射
    param.announce_interval_min = SLE_ADV_INTERVAL_MIN_DEFAULT;   // 最小广播间隔
    param.announce_interval_max = SLE_ADV_INTERVAL_MAX_DEFAULT;   // 最大广播间隔
    param.conn_interval_min = SLE_CONN_INTV_MIN_DEFAULT;          // 最小连接间隔
    param.conn_interval_max = SLE_CONN_INTV_MAX_DEFAULT;          // 最大连接间隔
    param.conn_max_latency = SLE_CONN_MAX_LATENCY;                // 最大连接延迟
    param.conn_supervision_timeout = SLE_CONN_SUPERVISION_TIMEOUT_DEFAULT; // 连接监控超时

    // 拷贝本地地址
    if (memcpy_s(param.own_addr.addr, SLE_ADDR_LEN, g_sle_local_addr, SLE_ADDR_LEN) != EOK) {
        PRINT("[SLE Adv] set sle adv param addr memcpy fail\r\n");
        return ERRCODE_MEMCPY;
    }

    return sle_set_announce_param(param.announce_handle, &param);
}

/**
 * 设置默认广播数据
 * @return 错误码
 */
static errcode_t example_sle_set_default_announce_data(void)
{
    errcode_t ret = ERRCODE_FAIL;                      // 初始化返回值为失败
    uint8_t announce_data_len = 0;                     // 广播数据长度
    uint8_t seek_data_len = 0;                         // 扫描响应数据长度
    sle_announce_data_t data = {0};                    // 广播数据结构体
    uint8_t adv_handle = SLE_ADV_HANDLE_DEFAULT;       // 广播句柄
    uint8_t announce_data[SLE_ADV_DATA_LEN_MAX] = {0}; // 广播数据缓冲区
    uint8_t seek_rsp_data[SLE_ADV_DATA_LEN_MAX] = {0}; // 扫描响应数据缓冲区

    PRINT("[SLE Adv] set adv data default\r\n");
    announce_data_len = example_sle_set_adv_data(announce_data); // 设置广播数据
    data.announce_data = announce_data;
    data.announce_data_len = announce_data_len;

    seek_data_len = example_sle_set_scan_response_data(seek_rsp_data); // 设置扫描响应数据
    data.seek_rsp_data = seek_rsp_data;
    data.seek_rsp_data_len = seek_data_len;

    ret = sle_set_announce_data(adv_handle, &data);
    if (ret == ERRCODE_SUCC) {
        PRINT("[SLE Adv] set announce data success.");
    } else {
        PRINT("[SLE Adv] set adv param fail.");
    }
    return ERRCODE_SUCC;
}

/**
 * 广播启用回调函数
 * @param announce_id 广播ID
 * @param status 状态码
 */
void example_sle_announce_enable_cbk(uint32_t announce_id, errcode_t status)
{
    PRINT("[SLE Adv] sle announce enable id:%02x, state:%02x\r\n", announce_id, status);
}

/**
 * 广播禁用回调函数
 * @param announce_id 广播ID
 * @param status 状态码
 */
void example_sle_announce_disable_cbk(uint32_t announce_id, errcode_t status)
{
    PRINT("[SLE Adv] sle announce disable id:%02x, state:%02x\r\n", announce_id, status);
}

/**
 * 广播终止回调函数
 * @param announce_id 广播ID
 */
void example_sle_announce_terminal_cbk(uint32_t announce_id)
{
    PRINT("[SLE Adv] sle announce terminal id:%02x\r\n", announce_id);
}

/**
 * SLE启用回调函数
 * @param status 状态码
 */
void example_sle_enable_cbk(errcode_t status)
{
    PRINT("[SLE Adv] sle enable status:%02x\r\n", status);
}

/**
 * 注册广播回调函数
 */
// cbk:callbacks
void example_sle_announce_register_cbks(void)
{
    sle_announce_seek_callbacks_t seek_cbks = {0};
    seek_cbks.announce_enable_cb = example_sle_announce_enable_cbk;   // 广播启用回调
    seek_cbks.announce_disable_cb = example_sle_announce_disable_cbk; // 广播禁用回调
    seek_cbks.announce_terminal_cb = example_sle_announce_terminal_cbk; // 广播终止回调
    seek_cbks.sle_enable_cb = example_sle_enable_cbk;                 // SLE启用回调
    sle_announce_seek_register_callbacks(&seek_cbks);
}

/**
 * SLE服务器广播初始化
 * @return 错误码
 */
// advertise(广播)
errcode_t example_sle_server_adv_init(void)
{
    PRINT("[SLE Adv] example_sle_server_adv_init in\r\n");
    example_sle_announce_register_cbks(); // 注册广播回调
    example_sle_set_default_announce_param(); // 设置默认广播参数
    example_sle_set_default_announce_data(); // 设置默认广播数据

    example_sle_set_addr(); // 设置地址
    example_sle_set_name(); // 设置名称

    sle_start_announce(SLE_ADV_HANDLE_DEFAULT); // 开始广播
    PRINT("[SLE Adv] example_sle_server_adv_init out\r\n");
    return ERRCODE_SUCC;
}