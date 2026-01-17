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
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "SLE_Client.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "debug_print.h"
#include "gpio.h"
#include "string.h"
#include "sle_errcode.h"
#include <stdio.h>

#define SLE_MTU_SIZE_DEFAULT 300      // 默认的SLE协议最大传输单元大小(300字节)
#define SLE_SEEK_INTERVAL_DEFAULT 100 // 默认的搜索间隔时间(100ms)
#define SLE_SEEK_WINDOW_DEFAULT 100   // 默认的搜索窗口大小(100ms)
#define UUID_16BIT_LEN 2              // 16位UUID长度(2字节)
#define UUID_128BIT_LEN 16            // 128位UUID长度(16字节)
#define MAX_SEND_STRING_LEN 40        // 最大发送字符串长度(40字节)
#define ACK_MESSAGE "ACK:"            // 回复消息前缀
#define MAX_ACK_LEN 30                // 最大回复长度(包含前缀)

float dataA[3] = {0.0, 0.0, 0.0};
int dataB[4] = {0, 0, 0, 0};

/* 全局回调函数结构体 */
sle_announce_seek_callbacks_t g_seek_cbk = {0}; // SLE搜索公告回调
sle_connection_callbacks_t g_connect_cbk = {0}; // SLE连接回调
ssapc_callbacks_t g_ssapc_cbk = {0};            // SSAPC协议回调

/* 全局变量 */
static sle_addr_t g_remote_addr = {0};                          // 远程地址存储
static uint16_t g_conn_id = 0;                                  // 当前连接ID
static ssapc_find_service_result_t g_find_service_result = {0}; // 服务发现结果

/* 函数声明 */
static void example_sle_start_scan(void); // 启动扫描的示例函数

/**
 * @brief 将二进制数据转换为HEX字符串形式，可选显示ASCII字符
 *
 * @param data 输入数据指针
 * @param len 输入数据长度
 * @param output 输出缓冲区指针
 * @param show_ascii 是否显示ASCII字符(true显示HEX和ASCII，false仅显示HEX)
 */
void hex_to_string(const uint8_t *data, uint16_t len, char *output, bool show_ascii)
{
    char *ptr = output;
    const uint8_t *end = data + len;

    if (show_ascii)
    {
        // 格式: [HEX] ASCII
        char ascii[17] = {0};
        uint8_t ascii_idx = 0;

        // 处理带ASCII显示模式
        for (; data < end; data++)
        {
            // 每16字节换行并显示ASCII部分
            if (ascii_idx == 16)
            {
                sprintf(ptr, "  %s\n", ascii);
                ptr += strlen(ptr);
                ascii_idx = 0;
                memset(ascii, 0, sizeof(ascii));
            }

            // 写入HEX格式数据
            sprintf(ptr, "%02X ", *data);
            ptr += 3;

            // 记录ASCII字符(非可打印字符显示为.)
            ascii[ascii_idx] = (*data >= 32 && *data <= 126) ? *data : '.';
            ascii_idx++;
        }

        // 处理最后不满16字节的行
        if (ascii_idx > 0)
        {
            int spaces = (16 - ascii_idx) * 3;
            sprintf(ptr, "%*s  %s", spaces, "", ascii);
        }
    }
    else
    {
        // 仅HEX模式处理
        for (; data < end; data++)
        {
            sprintf(ptr, "%02X ", *data);
            ptr += 3;
        }
        // 移除末尾多余空格
        if (len > 0)
            ptr[-1] = '\0';
    }
}

void find(char *buff, float dataA[3], int dataB[4])
{
    float ZL, SD, WD;
    int MQ, TR, HY, GM;
    printf("--------------------\r\n");
    printf("Received: %s\n", buff); // 安全打印
    printf("--------------------\r\n");
    if (sscanf(buff, "ZL:%f,SD:%f,WD:%f,MQ:%d,TR:%d,HY:%d,GM:%d",
               &ZL, &SD, &WD, &MQ, &TR, &HY, &GM) == 7)
    {
        dataA[0] = ZL;
        dataA[1] = SD;
        dataA[2] = WD;
        dataB[0] = MQ;
        dataB[1] = TR;
        dataB[2] = HY;
        dataB[3] = GM;
        printf("Parsed values: ZL=%.1f, SD=%.1f, WD=%.1f, MQ=%d, TR=%d, HY=%d, GM=%d\n",
               ZL, SD, WD, MQ, TR, HY, GM);
    }
    else
    {
        printf("Parsing failed! Check data format.\n");
    }
}

/**
 * @brief 示例消息通知回调函数
 *
 * @param client_id 客户端ID(未使用)
 * @param conn_id 连接ID(未使用)
 * @param data 接收到的数据
 */
static void example_message_notification_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data)
{
    printf("[SLE Client] Received message from Server:\r\n");
    bool is_text = true;
    for (uint16_t i = 0; i < data->data_len; i++)
    {
        uint8_t c = data->data[i];
        if (c < 32 || c > 126)
        { // 非可打印ASCII字符
            is_text = false;
            break;
        }
    }

    if (is_text && data->data_len > 0)
    {
        char text_buf[512] = {0};
        uint16_t copy_len = (data->data_len < sizeof(text_buf) - 1) ? data->data_len : sizeof(text_buf) - 1;
        memcpy(text_buf, data->data, copy_len);
        text_buf[copy_len] = '\0';
        printf("Text: %s\r\n", text_buf);
        find(text_buf, dataA, dataB);
        memset(text_buf, 0, sizeof(text_buf));
    }

    // Example: 将接收到的消息回传给服务器
    ssapc_write_param_t param = {0};
    param.handle = g_find_service_result.start_hdl;
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.data_len = data->data_len;
    param.data = osal_vmalloc(param.data_len);
    if (param.data == NULL)
    {
        printf("[SLE Client] write req mem fail\r\n");
        return;
    }
    if (memcpy_s(param.data, param.data_len, data->data, data->data_len) != EOK)
    {
        printf("[SLE Client] write req memcpy fail\r\n");
        osal_vfree(param.data);
        return;
    }
    if (ssapc_write_req(client_id, conn_id, &param) != ERRCODE_SUCC)
    {
        printf("[SLE Client] write req fail\r\n");
        osal_vfree(param.data);
        return;
    }
    osal_vfree(param.data);
}

/**
 * @brief SLE启用回调函数
 *
 * @param status 操作状态码
 */
static void example_sle_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC)
    {
        example_sle_start_scan();
    }
}

/**
 * @brief SLE搜索启用回调函数
 *
 * @param status 操作状态码
 */
static void example_sle_seek_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC)
    {
        return;
    }
}
/**
 * @brief 当SLE搜索被禁用时的回调函数
 * @param status 操作状态码，ERRCODE_SUCC表示成功
 * @note 如果禁用成功(status==ERRCODE_SUCC)，则尝试连接远程设备
 */
static void example_sle_seek_disable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC)
    {
        sle_connect_remote_device(&g_remote_addr);
    }
}

/* 预期的SLE设备地址，用于匹配搜索到的设备 */
static uint8_t g_sle_expected_addr[SLE_ADDR_LEN] = {0x04, 0x01, 0x06, 0x08, 0x06, 0x03};

/**
 * @brief SLE设备搜索结果回调函数
 * @param seek_result_data 指向搜索结果的指针，包含设备地址等信息
 * @note 如果找到与预期地址匹配的设备，则停止搜索并保存设备地址
 */
static void example_sle_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data == NULL)
    {
        printf("[SLE Client] seek result seek_result_data is NULL\r\n");
        return;
    }
    /* 检查是否找到预期地址的设备 */
    if (memcmp((void *)seek_result_data->addr.addr, (void *)g_sle_expected_addr, SLE_ADDR_LEN) == 0)
    {
        printf("[SLE Client] seek result find expected addr:%02x***%02x%02x\r\n", seek_result_data->addr.addr[0],
               seek_result_data->addr.addr[4], seek_result_data->addr.addr[5]);
        (void)memcpy_s(&g_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
        sle_stop_seek();
    }
}

/**
 * @brief 注册SLE搜索相关的回调函数
 * @note 将各个回调函数赋值给全局回调结构体g_seek_cbk
 */
void example_sle_seek_cbk_register(void)
{
    g_seek_cbk.sle_enable_cb = example_sle_enable_cbk;
    g_seek_cbk.seek_enable_cb = example_sle_seek_enable_cbk;
    g_seek_cbk.seek_disable_cb = example_sle_seek_disable_cbk;
    g_seek_cbk.seek_result_cb = example_sle_seek_result_info_cbk;
}

/**
 * @brief SLE连接状态变化回调函数
 * @param conn_id 连接ID
 * @param addr 设备地址
 * @param conn_state 连接状态
 * @param pair_state 配对状态
 * @param disc_reason 断开原因
 * @note 当连接建立且未配对时，发起配对请求
 */
static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
                                                  const sle_addr_t *addr,
                                                  sle_acb_state_t conn_state,
                                                  sle_pair_state_t pair_state,
                                                  sle_disc_reason_t disc_reason)
{
    printf("[SLE Client] conn state changed conn_id:0x%x, addr:%02x***%02x%02x\r\n", conn_id, addr->addr[0],
           addr->addr[4], addr->addr[5]);
    /* 处理连接成功的情况 */
    if (conn_state == SLE_ACB_STATE_CONNECTED)
    {
        if (pair_state == SLE_PAIR_NONE)
        {
            sle_pair_remote_device(&g_remote_addr);
        }
        g_conn_id = conn_id;
    }
}

/**
 * @brief SLE配对完成回调函数
 * @param conn_id 连接ID
 * @param addr 设备地址
 * @param status 配对状态码
 * @note 如果配对成功，则发起SSAP信息交换请求
 */
static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    printf("[SLE Client] pair complete conn_id:0x%x, status:0x%x, addr:%02x***%02x%02x\r\n", conn_id, status,
           addr->addr[0], addr->addr[4], addr->addr[5]);
    /* 处理配对成功的情况 */
    if (status == ERRCODE_SUCC)
    {
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        ssapc_exchange_info_req(1, conn_id, &info);
    }
}
/**
 * @brief 注册SLE连接相关的回调函数
 *
 * 将全局连接回调结构体g_connect_cbk的两个回调函数指针分别设置为：
 * - 连接状态变化回调：example_sle_connect_state_changed_cbk
 * - 配对完成回调：example_sle_pair_complete_cbk
 */
void example_sle_connect_cbk_register(void)
{
    g_connect_cbk.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    g_connect_cbk.pair_complete_cb = example_sle_pair_complete_cbk;
}

/**
 * @brief SLE信息交换回调函数
 *
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param param 信息交换参数，包含MTU大小和版本号
 * @param status 操作状态码
 *
 * 打印MTU和版本信息，如果操作成功则发起查找主服务请求
 */
static void example_sle_exchange_info_cbk(uint8_t client_id,
                                          uint16_t conn_id,
                                          ssap_exchange_info_t *param,
                                          errcode_t status)
{
    printf("[SLE Client] exchange mtu, mtu size:0x%x, version:0x%x.\r\n", param->mtu_size, param->version);
    if (status == ERRCODE_SUCC)
    {
        ssapc_find_structure_param_t find_param = {0};
        find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;
        find_param.start_hdl = 1;
        find_param.end_hdl = 0xFFFF;
        ssapc_find_structure(0, conn_id, &find_param);
    }
}

/**
 * @brief SLE查找服务结构回调函数
 *
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param service 查找到的服务结果
 * @param status 操作状态码
 *
 * 打印查找结果，如果成功则保存服务句柄和UUID信息
 */
static void example_sle_find_structure_cbk(uint8_t client_id,
                                           uint16_t conn_id,
                                           ssapc_find_service_result_t *service,
                                           errcode_t status)
{
    printf("[SLE Client] find structure cbk client:0x%x conn_id:0x%x status:0x%x \r\n", client_id, conn_id, status);
    if (status == ERRCODE_SUCC)
    {
        g_find_service_result.start_hdl = service->start_hdl;
        g_find_service_result.end_hdl = service->end_hdl;
        memcpy_s(&g_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
    }
}

/**
 * @brief SLE查找结构完成回调函数
 *
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param structure_result 查找结构结果
 * @param status 操作状态码
 *
 * 打印查找完成信息，包括结构类型和UUID长度
 */
static void example_sle_find_structure_cmp_cbk(uint8_t client_id,
                                               uint16_t conn_id,
                                               ssapc_find_structure_result_t *structure_result,
                                               errcode_t status)
{
    printf("[SLE Client] find structure cmp cbk client id:0x%x conn_id:0x%x status:0x%x type:%d uuid len:0x%x \r\n",
           client_id, conn_id, status, structure_result->type, structure_result->uuid.len);
}

/**
 * @brief SLE查找属性回调函数
 *
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param property 查找到的属性结果
 * @param status 操作状态码
 *
 * 打印查找属性结果，包括操作指示、句柄和描述符数量
 */
static void example_sle_find_property_cbk(uint8_t client_id,
                                          uint16_t conn_id,
                                          ssapc_find_property_result_t *property,
                                          errcode_t status)
{
    printf("[SLE Client] find property cbk, client id:0x%x, conn id:0x%x, operate ind:0x%x, handle:0x%x, descriptors count:0x%x status:0x%x.\r\n",
           client_id, conn_id, property->operate_indication, property->handle, property->descriptors_count, status);
}

/**
 * @brief SLE写操作确认回调函数
 *
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param write_result 写操作结果
 * @param status 操作状态码
 *
 * 打印写操作确认状态
 */
static void example_sle_write_cfm_cbk(uint8_t client_id,
                                      uint16_t conn_id,
                                      ssapc_write_result_t *write_result,
                                      errcode_t status)
{
    printf("[SLE Client] write cfm cbk client id:0x%x conn_id:0x%x status:0x%x.\r\n", client_id, conn_id, status);
}

/**
 * @brief SLE读操作确认回调函数
 *
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param read_data 读取到的数据
 * @param status 操作状态码
 *
 * 打印读操作确认状态
 */
static void example_sle_read_cfm_cbk(uint8_t client_id,
                                     uint16_t conn_id,
                                     ssapc_handle_value_t *read_data,
                                     errcode_t status)
{
    printf("[SLE Client] read cfm cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);
}

/**
 * @brief SLE通知回调函数
 *
 * @param client_id 客户端ID
 * @param conn_id 连接ID
 * @param data 通知数据
 * @param status 操作状态码
 *
 * 打印通知状态并转发给消息通知回调处理
 */
static void example_sle_notification_cbk(uint8_t client_id,
                                         uint16_t conn_id,
                                         ssapc_handle_value_t *data,
                                         errcode_t status)
{
    printf("[SLE Client] notification cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);
    example_message_notification_cbk(client_id, conn_id, data);
}
/**
 * @brief SLE客户端指示回调函数
 * @param client_id 客户端标识符
 * @param conn_id 连接标识符
 * @param data 包含属性值数据的结构体指针
 * @param status 操作状态码
 * @note 该回调用于打印SLE客户端指示信息
 */
static void example_sle_indication_cbk(uint8_t client_id,
                                       uint16_t conn_id,
                                       ssapc_handle_value_t *data,
                                       errcode_t status)
{
    printf("[SLE Client] indication cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);
}

/**
 * @brief 注册SLE SSAPC模块的所有回调函数
 * @note 将各个功能回调函数注册到全局回调结构体g_ssapc_cbk中
 */
void example_sle_ssapc_cbk_register(void)
{
    g_ssapc_cbk.exchange_info_cb = example_sle_exchange_info_cbk;
    g_ssapc_cbk.find_structure_cb = example_sle_find_structure_cbk;
    g_ssapc_cbk.find_structure_cmp_cb = example_sle_find_structure_cmp_cbk;
    g_ssapc_cbk.ssapc_find_property_cbk = example_sle_find_property_cbk;
    g_ssapc_cbk.write_cfm_cb = example_sle_write_cfm_cbk;
    g_ssapc_cbk.read_cfm_cb = example_sle_read_cfm_cbk;
    g_ssapc_cbk.notification_cb = example_sle_notification_cbk;
    g_ssapc_cbk.indication_cb = example_sle_indication_cbk;
}

/**
 * @brief 启动SLE扫描功能
 * @note 初始化扫描参数并启动扫描，使用默认间隔和窗口参数
 */
static void example_sle_start_scan(void)
{
    sle_seek_param_t param = {0};
    param.own_addr_type = 0;
    param.filter_duplicates = 0;
    param.seek_filter_policy = 0;
    param.seek_phys = 1;
    param.seek_type[0] = 0;
    param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;
    param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;
    sle_set_seek_param(&param);
    sle_start_seek();
}

/**
 * @brief SLE客户端发送字符串数据
 * @param str 待发送的字符串数据
 * @return 操作状态码
 * @retval ERRCODE_INVALID_PARAM 参数无效
 * @retval ERRCODE_MALLOC 内存分配失败
 * @retval ERRCODE_MEMCPY 内存拷贝失败
 * @note 通过SSAP协议将字符串数据写入服务属性
 */
errcode_t example_sle_client_send_string(const char *str)
{
    if (g_conn_id == 0 || str == NULL)
    {
        return ERRCODE_INVALID_PARAM;
    }

    size_t len = strlen(str);
    if (len == 0)
    {
        return ERRCODE_INVALID_PARAM;
    }

    /* 准备写入参数并分配内存 */
    ssapc_write_param_t param = {0};
    param.handle = g_find_service_result.start_hdl;
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.data_len = len;
    param.data = osal_vmalloc(len);
    if (param.data == NULL)
    {
        return ERRCODE_MALLOC;
    }

    /* 执行数据拷贝并发送请求 */
    if (memcpy_s(param.data, len, str, len) != EOK)
    {
        osal_vfree(param.data);
        return ERRCODE_MEMCPY;
    }

    errcode_t ret = ssapc_write_req(0, g_conn_id, &param);
    osal_vfree(param.data);
    return ret;
}