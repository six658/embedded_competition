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
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "cmsis_os2.h"
#include "SLE_Server_adv.h"
#include "SLE_Server.h"
#include "debug_print.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include <stdio.h>
#include "watchdog.h"

#define OCTET_BIT_LEN 8 // 字节长度(8位)
#define UUID_LEN_2 2    // 2字节UUID长度
extern osMutexId_t sensor_mutex;

uint16_t SLE_MQ2, SLE_SoilHumidity, SLE_Flame, SLE_Photosensitive;
float SLE_Humidity, SLE_Temperature, SLE_HX711;

/*
 * 小端模式编码2字节数据
 * @param _ptr 目标指针
 * @param data 要编码的2字节数据
 */
#define encode2byte_little(_ptr, data)                     \
    do                                                     \
    {                                                      \
        *(uint8_t *)((_ptr) + 1) = (uint8_t)((data) >> 8); \
        *(uint8_t *)(_ptr) = (uint8_t)(data);              \
    } while (0)

/* 全局变量定义 */
static char g_sle_uuid_app_uuid[UUID_LEN_2] = {0x0, 0x0};                         // 应用UUID
static char g_sle_property_value[OCTET_BIT_LEN] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0}; // 属性值
static uint16_t g_conn_id = 0;                                                    // 连接ID
static uint8_t g_server_id = 0;                                                   // 服务器ID
static uint16_t g_service_handle = 0;                                             // 服务句柄
static uint16_t g_property_handle = 0;                                            // 属性句柄

/* 函数声明 */
errcode_t example_sle_server_send_string(const char *str);

/* 消息类型枚举 */
typedef enum
{
    EXAMPLE_MSG_EXIT = 0x00,  // 退出消息
    EXAMPLE_MSG_HELLO = 0x01, // Hello消息
    EXAMPLE_MSG_ECHO = 0x02,  // Echo消息
} example_msg_type_t;

/* 任务相关配置 */
#define MSG_CONTROL_TASK_STACK_SIZE 0x8000       // 任务栈大小
#define MSG_CONTROL_TASK_PRIO (osPriority_t)(17) // 任务优先级

void hex_to_string(const uint8_t *data, uint16_t len, char *output, bool show_ascii)
{
    char *ptr = output;
    const uint8_t *end = data + len;

    if (show_ascii)
    {
        // 格式: [HEX] ASCII
        char ascii[17] = {0};
        uint8_t ascii_idx = 0;

        for (; data < end; data++)
        {
            // 每16字节换行
            if (ascii_idx == 16)
            {
                sprintf(ptr, "  %s\n", ascii);
                ptr += strlen(ptr);
                ascii_idx = 0;
                memset(ascii, 0, sizeof(ascii));
            }

            // 添加HEX
            sprintf(ptr, "%02X ", *data);
            ptr += 3;

            // 添加ASCII
            ascii[ascii_idx] = (*data >= 32 && *data <= 126) ? *data : '.';
            ascii_idx++;
        }

        // 处理最后一行
        if (ascii_idx > 0)
        {
            // 对齐最后一行
            int spaces = (16 - ascii_idx) * 3;
            sprintf(ptr, "%*s  %s", spaces, "", ascii);
        }
    }
    else
    {
        // 仅HEX模式
        for (; data < end; data++)
        {
            sprintf(ptr, "%02X ", *data);
            ptr += 3;
        }
        // 移除最后一个空格
        if (len > 0)
            ptr[-1] = '\0';
    }
}

/**
 * @brief 打印接收到的消息内容
 *
 * @param write_cb_para 包含接收消息数据的回调参数结构体指针，
 *                      其中包含消息长度和消息内容数组
 */
static void example_print_received_msg(ssaps_req_write_cb_t *write_cb_para)
{
    printf("[SLE Server] Received message from Client:\r\n");

    bool is_text = true;
    for (uint16_t i = 0; i < write_cb_para->length; i++)
    {
        uint8_t c = write_cb_para->value[i];
        if (c < 32 || c > 126)
        { // 非可打印ASCII字符
            is_text = false;
            break;
        }
    }

    if (is_text && write_cb_para->length > 0)
    {
        char text_buf[256] = {0};
        uint16_t copy_len = (write_cb_para->length < sizeof(text_buf) - 1) ? write_cb_para->length : sizeof(text_buf) - 1;
        memcpy(text_buf, write_cb_para->value, copy_len);
        text_buf[copy_len] = '\0';
        printf("Text: %s\r\n", text_buf);
        memset(text_buf, 0, sizeof(text_buf));
    }
}

/* 基础UUID值，用于SLE服务 */
static uint8_t sle_uuid_base[] = {0x37, 0xBE, 0xA8, 0x80, 0xFC, 0x70, 0x11, 0xEA, 0xB7, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};

/**
 * @brief 设置基础UUID值
 *
 * @param out 输出参数，用于存储生成的UUID结构体
 */
static void example_sle_uuid_set_base(sle_uuid_t *out)
{
    (void)memcpy_s(out->uuid, SLE_UUID_LEN, sle_uuid_base, SLE_UUID_LEN);
    out->len = UUID_LEN_2;
}

/**
 * @brief 设置带U2参数的UUID值
 *
 * @param u2  需要编码的16位值
 * @param out 输出参数，用于存储生成的UUID结构体
 */
static void example_sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    example_sle_uuid_set_base(out);
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[14], u2);
}

/**
 * @brief SSAPS读取请求回调函数
 *
 * @param server_id    服务器标识符
 * @param conn_id      连接标识符
 * @param read_cb_para 包含读取操作参数的回调结构体指针
 * @param status       操作状态码
 */
static void example_ssaps_read_request_cbk(uint8_t server_id,
                                           uint16_t conn_id,
                                           ssaps_req_read_cb_t *read_cb_para,
                                           errcode_t status)
{
    printf("[SLE Server] ssaps read request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, type:0x%x, status:0x%x\r\n",
           server_id, conn_id, read_cb_para->handle, read_cb_para->type, status);
}

/**
 * @brief SSAPS写入请求回调函数
 *
 * @param server_id     服务器标识符
 * @param conn_id       连接标识符
 * @param write_cb_para 包含写入数据和参数的回调结构体指针
 * @param status        操作状态码
 */
static void example_ssaps_write_request_cbk(uint8_t server_id,
                                            uint16_t conn_id,
                                            ssaps_req_write_cb_t *write_cb_para,
                                            errcode_t status)
{
    printf("[SLE Server] ssaps write request cbk server_id:0x%x, conn_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id,
           conn_id, write_cb_para->handle, status);
    example_print_received_msg(write_cb_para);
}
/**
 * @brief 当SSAPS协议MTU（最大传输单元）改变时的回调函数
 * @param server_id 服务器标识符
 * @param conn_id 连接标识符
 * @param mtu_size 包含MTU大小信息的结构体指针
 * @param status 操作状态码
 */
static void example_ssaps_mtu_changed_cbk(uint8_t server_id,
                                          uint16_t conn_id,
                                          ssap_exchange_info_t *mtu_size,
                                          errcode_t status)
{
    printf("[SLE Server] ssaps mtu changed cbk server_id:0x%x, conn_id:0x%x, mtu_size:0x%x, status:0x%x\r\n", server_id,
           conn_id, mtu_size->mtu_size, status);
}

/**
 * @brief 当SSAPS服务启动时的回调函数
 * @param server_id 服务器标识符
 * @param handle 服务句柄
 * @param status 操作状态码
 */
static void example_ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    printf("[SLE Server] start service cbk server_id:0x%x, handle:0x%x, status:0x%x\r\n", server_id, handle, status);
}

/**
 * @brief 注册SSAPS协议的所有回调函数
 * @return 操作结果状态码
 */
errcode_t example_sle_ssaps_register_cbks(void)
{
    ssaps_callbacks_t ssaps_cbk = {0};
    ssaps_cbk.start_service_cb = example_ssaps_start_service_cbk;
    ssaps_cbk.mtu_changed_cb = example_ssaps_mtu_changed_cbk;
    ssaps_cbk.read_request_cb = example_ssaps_read_request_cbk;
    ssaps_cbk.write_request_cb = example_ssaps_write_request_cbk;
    return ssaps_register_callbacks(&ssaps_cbk);
}

/**
 * @brief 添加SLE服务器服务
 * @return 操作结果状态码
 * @note 该函数会同步添加服务并获取服务句柄
 */
static errcode_t example_sle_server_service_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t service_uuid = {0};

    /* 设置服务UUID并同步添加服务 */
    example_sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, true, &g_service_handle);

    if (ret != ERRCODE_SUCC)
    {
        printf("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }
    printf("[SLE Server] sle uuid add service service_handle: %u\r\n", g_service_handle);
    return ERRCODE_SUCC;
}

/**
 * @brief 添加SLE服务器属性及其描述符
 * @return 操作结果状态码
 * @note 该函数会同步添加属性和描述符，并处理内存分配和拷贝
 */
errcode_t example_sle_server_property_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};

    /* 初始化属性信息 */
    property.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    example_sle_uuid_setu2(SLE_UUID_SERVER_PROPERTY, &property.uuid);

    /* 为属性值分配内存并拷贝数据 */
    property.value = osal_vmalloc(sizeof(g_sle_property_value));
    if (property.value == NULL)
    {
        printf("[SLE Server] sle property mem fail\r\n");
        return ERRCODE_MALLOC;
    }
    if (memcpy_s(property.value, sizeof(g_sle_property_value), g_sle_property_value, sizeof(g_sle_property_value)) != EOK)
    {
        osal_vfree(property.value);
        printf("[SLE Server] sle property mem cpy fail\r\n");
        return ERRCODE_MEMCPY;
    }

    /* 同步添加属性 */
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);
    if (ret != ERRCODE_SUCC)
    {
        printf("[SLE Server] sle uuid add property fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        return ERRCODE_FAIL;
    }
    printf("[SLE Server] sle uuid add property property_handle: %u\r\n", g_property_handle);

    /* 初始化描述符信息 */
    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_USER_DESCRIPTION;
    descriptor.value = ntf_value;
    descriptor.value_len = sizeof(ntf_value);

    /* 同步添加描述符 */
    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SUCC)
    {
        printf("[SLE Server] sle uuid add descriptor fail, ret:0x%x\r\n", ret);
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_FAIL;
    }

    /* 释放临时分配的内存 */
    osal_vfree(property.value);
    osal_vfree(descriptor.value);
    return ERRCODE_SUCC;
}

/**
 * @brief 添加SLE服务器服务
 *
 * 该函数完成以下操作：
 * 1. 注册服务器UUID
 * 2. 添加服务
 * 3. 添加属性
 * 4. 启动服务
 *
 * @return errcode_t 返回执行状态码：
 *   - ERRCODE_SUCC: 成功
 *   - ERRCODE_MEMCPY: 内存拷贝失败
 *   - ERRCODE_FAIL: 其他失败情况
 */
errcode_t example_sle_server_add(void)
{
    errcode_t ret = ERRCODE_FAIL;
    sle_uuid_t app_uuid = {0};

    printf("[SLE Server] sle uuid add service in\r\n");

    // 初始化并拷贝UUID
    app_uuid.len = sizeof(g_sle_uuid_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, sizeof(g_sle_uuid_app_uuid)) != EOK)
    {
        return ERRCODE_MEMCPY;
    }

    // 注册服务器
    ssaps_register_server(&app_uuid, &g_server_id);

    // 添加服务，失败则注销服务器
    if (example_sle_server_service_add() != ERRCODE_SUCC)
    {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }

    // 添加属性，失败则注销服务器
    if (example_sle_server_property_add() != ERRCODE_SUCC)
    {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }

    printf("[SLE Server] sle uuid add service, server_id:0x%x, service_handle:0x%x, property_handle:0x%x\r\n",
           g_server_id, g_service_handle, g_property_handle);

    // 启动服务
    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SUCC)
    {
        printf("[SLE Server] sle uuid add service fail, ret:0x%x\r\n", ret);
        return ERRCODE_FAIL;
    }

    printf("[SLE Server] sle uuid add service out\r\n");
    return ERRCODE_SUCC;
}

/**
 * @brief 通过属性句柄发送通知
 *
 * @param data 要发送的数据指针
 * @param len 数据长度
 * @return errcode_t 返回执行状态码：
 *   - ERRCODE_SUCC: 成功
 *   - ERRCODE_MALLOC: 内存分配失败
 *   - ERRCODE_MEMCPY: 内存拷贝失败
 *   - ERRCODE_FAIL: 通知发送失败
 */
errcode_t example_sle_server_send_notify_by_handle(const uint8_t *data, uint8_t len)
{
    ssaps_ntf_ind_t param = {0};
    param.handle = g_property_handle;
    param.type = 0;

    // 分配内存并拷贝数据
    param.value = osal_vmalloc(len);
    param.value_len = len;
    if (param.value == NULL)
    {
        printf("[SLE Server] send notify mem fail\r\n");
        return ERRCODE_MALLOC;
    }

    if (memcpy_s(param.value, param.value_len, data, len) != EOK)
    {
        printf("[SLE Server] send notify memcpy fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_MEMCPY;
    }

    // 发送通知
    if (ssaps_notify_indicate(g_server_id, g_conn_id, &param) != ERRCODE_SUCC)
    {
        printf("[SLE Server] ssaps notify indicate fail\r\n");
        osal_vfree(param.value);
        return ERRCODE_FAIL;
    }

    osal_vfree(param.value);
    return ERRCODE_SUCC;
}

/**
 * @brief 连接状态改变回调函数
 *
 * @param conn_id 连接ID
 * @param addr 地址信息
 * @param conn_state 连接状态
 * @param pair_state 配对状态
 * @param disc_reason 断开原因
 */
static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
                                                  const sle_addr_t *addr,
                                                  sle_acb_state_t conn_state,
                                                  sle_pair_state_t pair_state,
                                                  sle_disc_reason_t disc_reason)
{
    printf("[SLE Server] connect state changed conn_id:0x%02x, conn_state:0x%x, pair_state:0x%x, disc_reason:0x%x\r\n",
           conn_id, conn_state, pair_state, disc_reason);
    g_conn_id = conn_id;
}

/*
 * 消息控制任务
 * @param arg 任务参数(未使用)
 * @return 任务返回值(总是0)
 *
 * 该任务每2秒循环发送HELLO和ECHO消息
 */
static int example_msg_control_task(const char *arg)
{
    unused(arg);
    char strA[512];
    printf("[SLE Server] start message control task\r\n");
    while (1)
    {
        osDelay(500);
        osMutexAcquire(sensor_mutex, osWaitForever);
        unsigned int ret = snprintf(strA, sizeof(strA), "ZL:%.1f,SD:%.1f,WD:%.1f,MQ:%d,TR:%d,HY:%d,GM:%d",
                                    SLE_HX711, SLE_Humidity, SLE_Temperature, SLE_MQ2,
                                    SLE_SoilHumidity, SLE_Flame, SLE_Photosensitive);
        if (ret < 0 || ret >= sizeof(strA))
        {
            printf("[ERROR] String buffer overflow!\n");
            continue; // 避免发送无效数据
        }
        osMutexRelease(sensor_mutex);
        example_sle_server_send_string(strA);
        uapi_watchdog_kick();
    }
    return 0;
}

/**
 * @brief 创建并配置消息控制任务
 *
 * 该函数在操作系统抽象层（OSAL）中创建一个新的内核线程用于消息控制，
 * 并设置其优先级。完成后释放任务句柄资源。
 * 整个过程在锁保护下进行以避免竞态条件。
 */
static void example_msg_control_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)example_msg_control_task, 0, "MsgControlTask", MSG_CONTROL_TASK_STACK_SIZE);
    if (task_handle != NULL)
    {
        osal_kthread_set_priority(task_handle, MSG_CONTROL_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/**
 * @brief 配对完成回调函数
 *
 * @param conn_id 连接ID
 * @param addr 地址信息
 * @param status 配对状态
 */
static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    printf("[SLE Server] pair complete conn_id:0x%02x, status:0x%x\r\n", conn_id, status);
    if (status == ERRCODE_SUCC)
    {
        example_msg_control_entry();
    }
}

/**
 * @brief 注册连接回调函数
 *
 * @return errcode_t 返回执行状态码
 */
errcode_t example_sle_conn_register_cbks(void)
{
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = example_sle_pair_complete_cbk;
    return sle_connection_register_callbacks(&conn_cbks);
}

/**
 * @brief 发送字符串数据
 *
 * @param str 要发送的字符串
 * @return errcode_t 返回执行状态码：
 *   - ERRCODE_SUCC: 成功
 *   - ERRCODE_INVALID_PARAM: 无效参数
 *   - 其他来自example_sle_server_send_notify_by_handle的错误码
 */
errcode_t example_sle_server_send_string(const char *str)
{
    if (str == NULL)
    {
        return ERRCODE_INVALID_PARAM;
    }

    size_t len = strlen(str);
    if (len == 0)
    {
        return ERRCODE_INVALID_PARAM;
    }

    return example_sle_server_send_notify_by_handle((const uint8_t *)str, len);
}
