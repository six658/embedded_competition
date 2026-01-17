/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023. All rights reserved.
 * Description: BLE RGB Display module for WeChat Mini Program - Real BLE Implementation
 * This version implements real BLE functionality for WS63
 */

#include "ble_rgb_display.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "errcode.h"
#include "bts_le_gap.h"
#include "bts_gatt_server.h"
#include "bts_gatt_stru.h"
#include "bts_def.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* 全局变量 */
static bool g_ble_connected = false;
static rgb_data_packet_t g_last_rgb_data = {0, 0, 0, 0};
static bool g_new_rgb_data = false;
uint32_t g_rgb_receive_count = 0;  // 全局可见，供main.c使用

/* BLE相关全局变量 */
static uint8_t g_server_id = 0;
static uint16_t g_conn_id = 0;
static uint16_t g_service_handle = 0;
static uint16_t g_char_handle = 0;

/* UUID定义 */
#define RGB_SERVICE_UUID        0xFFE0
#define RGB_CHAR_UUID           0xFFE1

/* 广播数据 */
static uint8_t g_device_name[] = "WS63_RGB_Display";

/* 蓝牙回调函数前向声明 */
static void ble_gap_register_callbacks(void);
static void ble_gatts_register_callbacks(void);
static errcode_t ble_rgb_create_service(void);
static errcode_t ble_rgb_start_advertising(void);

/* 模拟RGB颜色名称查找 */
static const char* get_color_name(uint8_t r, uint8_t g, uint8_t b) {
    if (r == 255 && g == 0 && b == 0) return "红色";
    if (r == 0 && g == 255 && b == 0) return "绿色";
    if (r == 0 && g == 0 && b == 255) return "蓝色";
    if (r == 255 && g == 255 && b == 0) return "黄色";
    if (r == 255 && g == 0 && b == 255) return "洋红";
    if (r == 0 && g == 255 && b == 255) return "青色";
    if (r == 255 && g == 255 && b == 255) return "白色";
    if (r == 0 && g == 0 && b == 0) return "黑色";
    if (r > 200 && g > 200 && b > 200) return "浅色";
    if (r < 50 && g < 50 && b < 50) return "深色";
    return "混合色";
}

/* 解析RGB数据字符串 */
static bool parse_rgb_string(const char* data, int len, rgb_data_packet_t* rgb) {
    if (!data || !rgb || len <= 0) {
        printf("[BLE_RGB] 解析参数错误\r\n");
        return false;
    }
    
    printf("[BLE_RGB] 原始数据长度: %d\r\n", len);
    printf("[BLE_RGB] 原始数据内容: ");
    for (int i = 0; i < len; i++) {
        printf("%02X ", (unsigned char)data[i]);
    }
    printf("\r\n");
    
    // 将数据转换为字符串（确保以\0结尾）
    char str_data[64] = {0};
    size_t max_len = sizeof(str_data) - 1;
    size_t copy_len = ((size_t)len < max_len) ? (size_t)len : max_len;
    memcpy(str_data, data, copy_len);
    str_data[copy_len] = '\0';
    
    printf("[BLE_RGB] 字符串内容: '%s'\r\n", str_data);
    
    // 解析 "RGB:255,128,64" 或 "255,128,64" 格式
    char* start = str_data;
    if (strncmp(str_data, "RGB:", 4) == 0) {
        start = str_data + 4;  // 跳过 "RGB:" 前缀
    }
    
    // 使用 strtok 分割字符串
    char* token;
    char temp_str[64];
    strcpy(temp_str, start);
    
    // 解析 R 值
    token = strtok(temp_str, ",");
    if (!token) {
        printf("[BLE_RGB] 解析R值失败\r\n");
        return false;
    }
    rgb->r = (uint8_t)atoi(token);
    
    // 解析 G 值
    token = strtok(NULL, ",");
    if (!token) {
        printf("[BLE_RGB] 解析G值失败\r\n");
        return false;
    }
    rgb->g = (uint8_t)atoi(token);
    
    // 解析 B 值
    token = strtok(NULL, ",");
    if (!token) {
        printf("[BLE_RGB] 解析B值失败\r\n");
        return false;
    }
    rgb->b = (uint8_t)atoi(token);
    
    rgb->reserved = 0;
    
    printf("[BLE_RGB] 解析成功: R=%d, G=%d, B=%d\r\n", rgb->r, rgb->g, rgb->b);
    return true;
}

/* 处理接收到的RGB数据 */
static void process_rgb_data_received(const uint8_t* data, int len) {
    rgb_data_packet_t new_rgb;
    
    printf("\r\n========== 蓝牙RGB数据接收 ==========\r\n");
    printf("[BLE_RGB] 收到数据，长度: %d 字节\r\n", len);
    
    if (parse_rgb_string((const char*)data, len, &new_rgb)) {
        g_last_rgb_data = new_rgb;
        g_new_rgb_data = true;
        g_rgb_receive_count++;
        
        const char* color_name = get_color_name(new_rgb.r, new_rgb.g, new_rgb.b);
        
        printf("[BLE_RGB] ✅ RGB数据解析成功!\r\n");
        printf("[BLE_RGB] 📊 数据详情:\r\n");
        printf("[BLE_RGB]   - 红色 (R): %3d (0x%02X) %s\r\n", 
               new_rgb.r, new_rgb.r, (new_rgb.r > 127) ? "🔴高" : "🔴低");
        printf("[BLE_RGB]   - 绿色 (G): %3d (0x%02X) %s\r\n", 
               new_rgb.g, new_rgb.g, (new_rgb.g > 127) ? "🟢高" : "🟢低");
        printf("[BLE_RGB]   - 蓝色 (B): %3d (0x%02X) %s\r\n", 
               new_rgb.b, new_rgb.b, (new_rgb.b > 127) ? "🔵高" : "🔵低");
        printf("[BLE_RGB] 🎨 颜色识别: %s\r\n", color_name);
        printf("[BLE_RGB] 📈 接收计数: %d\r\n", g_rgb_receive_count);
        
        // 显示颜色强度条
        printf("[BLE_RGB] 🌈 颜色强度:\r\n");
        
        printf("[BLE_RGB]   R [");
        for (int i = 0; i < 20; i++) {
            if (i < (new_rgb.r * 20 / 255)) printf("█");
            else printf("░");
        }
        printf("] %d\r\n", new_rgb.r);
        
        printf("[BLE_RGB]   G [");
        for (int i = 0; i < 20; i++) {
            if (i < (new_rgb.g * 20 / 255)) printf("█");
            else printf("░");
        }
        printf("] %d\r\n", new_rgb.g);
        
        printf("[BLE_RGB]   B [");
        for (int i = 0; i < 20; i++) {
            if (i < (new_rgb.b * 20 / 255)) printf("█");
            else printf("░");
        }
        printf("] %d\r\n", new_rgb.b);
        
    } else {
        printf("[BLE_RGB] ❌ RGB数据解析失败!\r\n");
    }
    
    printf("=====================================\r\n\r\n");
}

/* GAP事件回调函数 */
static void ble_enable_cb(errcode_t status) {
    printf("[BLE_RGB] 蓝牙启用回调: 状态=%d\r\n", status);
    if (status == ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ✅ 蓝牙协议栈启动成功\r\n");
        // 创建服务
        ble_rgb_create_service();
    } else {
        printf("[BLE_RGB] ❌ 蓝牙协议栈启动失败\r\n");
    }
}

static void ble_adv_enable_cb(uint8_t adv_id, adv_status_t status) {
    printf("[BLE_RGB] 广播启动回调: adv_id=%d, 状态=%d\r\n", adv_id, status);
    if (status == ADV_STATUS_ADVERTISING) {
        printf("[BLE_RGB] ✅ 蓝牙广播启动成功，等待小程序连接...\r\n");
    } else {
        printf("[BLE_RGB] ❌ 蓝牙广播启动失败\r\n");
    }
}

static void ble_conn_state_change_cb(uint16_t conn_id, bd_addr_t *addr,
                                     gap_ble_conn_state_t conn_state,
                                     gap_ble_pair_state_t pair_state,
                                     gap_ble_disc_reason_t disc_reason) {
    // 标记未使用的参数
    (void)addr;
    (void)pair_state;
    
    printf("[BLE_RGB] 连接状态改变: conn_id=%d, 状态=%d\r\n", conn_id, conn_state);
    g_conn_id = conn_id;
    
    if (conn_state == GAP_BLE_STATE_CONNECTED) {
        g_ble_connected = true;
        printf("[BLE_RGB] ✅ 小程序连接成功! conn_id=%d\r\n", conn_id);
    } else if (conn_state == GAP_BLE_STATE_DISCONNECTED) {
        g_ble_connected = false;
        printf("[BLE_RGB] ❌ 小程序断开连接, 原因=%d\r\n", disc_reason);
        // 重新启动广播
        ble_rgb_start_advertising();
    }
}

/* GATTS事件回调函数 */
static void ble_service_add_cb(uint8_t server_id, bt_uuid_t *uuid, uint16_t handle, errcode_t status) {
    // 标记未使用的参数
    (void)uuid;
    
    printf("[BLE_RGB] 📋 服务添加回调详情:\r\n");
    printf("   - 服务器ID: %d\r\n", server_id);
    printf("   - 服务句柄: %d\r\n", handle);
    printf("   - 状态码: %d\r\n", status);
    
    if (status == ERRCODE_BT_SUCCESS) {
        g_service_handle = handle;
        printf("[BLE_RGB] ✅ RGB服务创建成功，句柄: %d\r\n", handle);
        
        // 现在添加特征值（异步安全）
        printf("[BLE_RGB] 🔧 开始添加特征值...\r\n");
        
        bt_uuid_t char_uuid = {
            .uuid_len = 2,
            .uuid = {0xE1, 0xFF}  // FFE1 小端格式
        };
        
        gatts_add_chara_info_t char_param = {
            .chara_uuid = char_uuid,
            .properties = GATT_CHARACTER_PROPERTY_BIT_WRITE | 
                         GATT_CHARACTER_PROPERTY_BIT_WRITE_NO_RSP | 
                         GATT_CHARACTER_PROPERTY_BIT_NOTIFY,
            .permissions = GATT_ATTRIBUTE_PERMISSION_READ | GATT_ATTRIBUTE_PERMISSION_WRITE,
            .value_len = 0,
            .value = NULL
        };
        
        printf("[BLE_RGB] 🔧 特征值配置:\r\n");
        printf("   - UUID: FFE1\r\n");
        printf("   - 属性: 写入+无响应写入+通知\r\n");
        printf("   - 权限: 读+写\r\n");
        
        errcode_t ret = gatts_add_characteristic(g_server_id, g_service_handle, &char_param);
        if (ret != ERRCODE_BT_SUCCESS) {
            printf("[BLE_RGB] ❌ 特征值添加失败: %d\r\n", ret);
        } else {
            printf("[BLE_RGB] ✅ 特征值添加请求已发送\r\n");
        }
    } else {
        printf("[BLE_RGB] ❌ RGB服务创建失败，错误码: %d\r\n", status);
    }
}

static void ble_char_add_cb(uint8_t server_id, bt_uuid_t *uuid, uint16_t service_handle,
                           gatts_add_character_result_t *result, errcode_t status) {
    // 标记未使用的参数
    (void)uuid;
    (void)service_handle;
    
    printf("[BLE_RGB] 📋 特征值添加回调详情:\r\n");
    printf("   - 服务器ID: %d\r\n", server_id);
    printf("   - 服务句柄: %d\r\n", service_handle);
    printf("   - 状态码: %d\r\n", status);
    
    if (status == ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ✅ 特征值创建成功!\r\n");
        printf("   - 📍 特征值句柄: %d\r\n", result->value_handle);
        
        g_char_handle = result->value_handle;
        
        // 启动服务（这是关键步骤！）
        printf("[BLE_RGB] 🚀 启动GATT服务...\r\n");
        errcode_t ret = gatts_start_service(g_server_id, g_service_handle);
        if (ret != ERRCODE_BT_SUCCESS) {
            printf("[BLE_RGB] ❌ 服务启动失败: %d\r\n", ret);
        } else {
            printf("[BLE_RGB] ✅ 服务启动成功，现在客户端应该能发现服务\r\n");
            
            // 启动广播
            printf("[BLE_RGB] 🚀 开始启动广播...\r\n");
            ble_rgb_start_advertising();
        }
    } else {
        printf("[BLE_RGB] ❌ 特征值创建失败，错误码: %d\r\n", status);
    }
}

static void ble_write_req_cb(uint8_t server_id, uint16_t conn_id, 
                             gatts_req_write_cb_t *write_cb_para, errcode_t status) {
    // 标记未使用的参数
    (void)status;
    
    printf("[BLE_RGB] 写请求回调: server_id=%d, conn_id=%d, handle=%d\r\n", 
           server_id, conn_id, write_cb_para->handle);
    
    if (write_cb_para->handle == g_char_handle) {
        // 处理RGB数据
        process_rgb_data_received(write_cb_para->value, write_cb_para->length);
        
                 // 发送响应（如果需要）
         if (write_cb_para->need_rsp) {
             gatts_send_rsp_t rsp = {
                 .request_id = write_cb_para->request_id,
                 .status = 0,  // 成功
                 .offset = 0,
                 .value_len = 0,
                 .value = NULL
             };
             gatts_send_response(server_id, conn_id, &rsp);
         }
    }
}

/* 注册GAP回调函数 */
static void ble_gap_register_callbacks(void) {
    gap_ble_callbacks_t gap_cb = {0};
    
    gap_cb.ble_enable_cb = ble_enable_cb;
    gap_cb.start_adv_cb = ble_adv_enable_cb;
    gap_cb.conn_state_change_cb = ble_conn_state_change_cb;
    
    errcode_t ret = gap_ble_register_callbacks(&gap_cb);
    if (ret != ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ❌ GAP回调注册失败: %d\r\n", ret);
    } else {
        printf("[BLE_RGB] ✅ GAP回调注册成功\r\n");
    }
}

/* 注册GATTS回调函数 */
static void ble_gatts_register_callbacks(void) {
    gatts_callbacks_t gatts_cb = {0};
    
    gatts_cb.add_service_cb = ble_service_add_cb;
    gatts_cb.add_characteristic_cb = ble_char_add_cb;
    gatts_cb.write_request_cb = ble_write_req_cb;
    
    errcode_t ret = gatts_register_callbacks(&gatts_cb);
    if (ret != ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ❌ GATTS回调注册失败: %d\r\n", ret);
    } else {
        printf("[BLE_RGB] ✅ GATTS回调注册成功\r\n");
    }
}

/* 创建GATT服务 */
static errcode_t ble_rgb_create_service(void) {
    printf("[BLE_RGB] 开始创建GATT服务...\r\n");
    
    // 注册服务器
    bt_uuid_t app_uuid = {
        .uuid_len = 2,
        .uuid = {0xE0, 0xFF}  // FFE0 小端格式
    };
    
    errcode_t ret = gatts_register_server(&app_uuid, &g_server_id);
    if (ret != ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ❌ 服务器注册失败: %d\r\n", ret);
        return ret;
    }
    printf("[BLE_RGB] ✅ 服务器注册成功，服务器ID: %d\r\n", g_server_id);
    
    // 添加服务
    bt_uuid_t service_uuid = {
        .uuid_len = 2,
        .uuid = {0xE0, 0xFF}  // FFE0 小端格式
    };
    
    printf("[BLE_RGB] 🔧 服务配置:\r\n");
    printf("   - 服务UUID: FFE0\r\n");
    printf("   - 主服务: 是\r\n");
    
    ret = gatts_add_service(g_server_id, &service_uuid, true);
    if (ret != ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ❌ 服务添加失败: %d\r\n", ret);
        return ret;
    }
    
    printf("[BLE_RGB] ✅ 服务添加请求已发送，等待回调...\r\n");
    printf("[BLE_RGB] 💡 特征值将在服务添加成功后自动添加\r\n");
    
    return ERRCODE_BT_SUCCESS;
}

/* 启动BLE广播 */
static errcode_t ble_rgb_start_advertising(void) {
    printf("[BLE_RGB] 开始启动BLE广播...\r\n");
    
    gap_ble_config_adv_data_t config_adv_data = {0};
    gap_ble_adv_params_t adv_params = {
        .min_interval = 0x20,
        .max_interval = 0x40,
        .adv_type = GAP_BLE_ADV_CONN_SCAN_UNDIR,
        .adv_filter_policy = GAP_BLE_ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
        .channel_map = 0x07,
        .tx_power = 0,
        .duration = 0
    };
    
    errcode_t ret = gap_ble_set_adv_param(0, &adv_params);
    if (ret != ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ❌ 广播参数设置失败: %d\r\n", ret);
        return ret;
    }
    
    // 设置广播数据
    uint8_t adv_data[31];
    uint8_t idx = 0;
    
    // 设备名称 (Name)
    uint8_t name_len = strlen((char*)g_device_name);
    adv_data[idx++] = name_len + 1;  // 长度
    adv_data[idx++] = 0x09;  // Complete Local Name
    memcpy(&adv_data[idx], g_device_name, name_len);
    idx += name_len;
    
    // 服务UUID (Service)
    adv_data[idx++] = 3;     // 长度
    adv_data[idx++] = 0x03;  // Complete 16-bit Service UUID
    adv_data[idx++] = 0xE0;  // FFE0 低字节
    adv_data[idx++] = 0xFF;  // FFE0 高字节
    
    config_adv_data.adv_length = idx;
    config_adv_data.adv_data = adv_data;
    
    ret = gap_ble_set_adv_data(0, &config_adv_data);
    if (ret != ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ❌ 广播数据设置失败: %d\r\n", ret);
        return ret;
    }
    
    // 启动广播
    ret = gap_ble_start_adv(0);
    if (ret != ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ❌ 广播启动失败: %d\r\n", ret);
        return ret;
    }
    
    printf("[BLE_RGB] ✅ 广播配置完成，等待设备名称为 '%s' 的连接\r\n", g_device_name);
    return ERRCODE_BT_SUCCESS;
}

/* 初始化BLE RGB显示模块 */
errcode_t ble_rgb_display_init(void) {
    printf("\r\n🚀 初始化BLE RGB显示模块 (真实BLE实现)\r\n");
    printf("================================\r\n");
    printf("📡 蓝牙配置信息:\r\n");
    printf("   - 服务UUID: 0000FFE0-0000-1000-8000-00805F9B34FB\r\n");
    printf("   - 特征UUID: 0000FFE1-0000-1000-8000-00805F9B34FB\r\n");
    printf("   - 设备名称: %s\r\n", g_device_name);
    printf("📱 小程序数据格式: 'RGB:255,128,64'\r\n");
    printf("💡 本版本使用真实的WS63 BLE协议栈\r\n");
    printf("================================\r\n");
    
    // 重置状态
    g_ble_connected = false;
    g_new_rgb_data = false;
    g_rgb_receive_count = 0;
    g_conn_id = 0;
    
    // 注册回调函数
    ble_gap_register_callbacks();
    ble_gatts_register_callbacks();
    
    printf("[BLE_RGB] 正在启动蓝牙协议栈...\r\n");
    
    // 启动蓝牙协议栈
    errcode_t ret = enable_ble();
    if (ret != ERRCODE_BT_SUCCESS) {
        printf("[BLE_RGB] ❌ 蓝牙协议栈启动失败: %d\r\n", ret);
        return ret;
    }
    
    printf("[BLE_RGB] ✅ BLE RGB显示模块初始化完成!\r\n");
    printf("[BLE_RGB] 📶 等待蓝牙协议栈就绪...\r\n\r\n");
    
    return ERRCODE_SUCC;
}

/* 获取当前连接状态 */
bool ble_rgb_display_is_connected(void) {
    return g_ble_connected;
}

/* 获取最后接收的RGB数据 */
bool ble_rgb_display_get_last_rgb(rgb_data_packet_t *rgb_data) {
    if (!rgb_data) {
        return false;
    }
    
    if (g_new_rgb_data) {
        *rgb_data = g_last_rgb_data;
        g_new_rgb_data = false;  // 标记已读取
        return true;
    }
    
    return false;
}

/* 这里删除了多余的send_status和send_rgb_ack函数 */

/* 启动BLE广播 */
errcode_t ble_rgb_display_start_adv(void) {
    return ble_rgb_start_advertising();
}

/* 停止BLE广播 */
errcode_t ble_rgb_display_stop_adv(void) {
    printf("📡 停止BLE广播\r\n");
    
    errcode_t ret = gap_ble_stop_adv(0);
    if (ret == ERRCODE_BT_SUCCESS) {
        printf("   - 广播已停止\r\n\r\n");
    } else {
        printf("   - 广播停止失败: %d\r\n\r\n", ret);
    }
    
    return ret;
} 