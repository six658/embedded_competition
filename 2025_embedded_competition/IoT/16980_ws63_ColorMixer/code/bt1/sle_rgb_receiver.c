/**
 * @file sle_rgb_receiver.c
 * @brief SLE RGB数据接收器模块实现 - 集成到bt1模块中
 * @version 1.0
 * @author AI Assistant
 * @date 2024
 */

#include "sle_rgb_receiver.h"
#include "soc_osal.h"
#include "osal_debug.h"
#include "app_init.h"
#include "systick.h"
#include "tcxo.h"
#include "los_memory.h"
#include "securec.h"
#include "common_def.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include <string.h>
#include <stdio.h>

/* SLE配置参数 */
#define SLE_MTU_SIZE_DEFAULT        1500
#define SLE_SEEK_INTERVAL_DEFAULT   100
#define SLE_SEEK_WINDOW_DEFAULT     100
#define SPEED_DEFAULT_CONN_INTERVAL 0x14
#define SPEED_DEFAULT_TIMEOUT_MULTIPLIER 0x1f4
#define SPEED_DEFAULT_SCAN_INTERVAL 400
#define SPEED_DEFAULT_SCAN_WINDOW 20

/* 任务配置 */
#define SLE_RGB_TASK_PRIO           26
#define SLE_RGB_TASK_STACK_SIZE     0x2000

/* 全局变量 */
static sle_rgb_receiver_state_t g_sle_rgb_state = SLE_RGB_STATE_IDLE;
static sle_rgb_data_packet_t g_latest_rgb_data = {0};
static bool g_new_rgb_data_available = false;
static sle_rgb_statistics_t g_sle_rgb_stats = {0};
static uint16_t g_sle_conn_id = 0;
static sle_addr_t g_remote_addr = {0};
static ssapc_find_service_result_t g_find_service_result = {0};

/* 回调函数指针 */
static void (*g_data_callback)(const sle_rgb_data_packet_t *data) = NULL;
static void (*g_connection_callback)(sle_rgb_receiver_state_t state) = NULL;

/* SLE回调结构体 */
static sle_announce_seek_callbacks_t g_seek_cbk = {0};
static sle_connection_callbacks_t g_connect_cbk = {0};
static ssapc_callbacks_t g_ssapc_cbk = {0};

/* 前向声明 */
static void sle_rgb_process_received_data(uint8_t *data, uint16_t len);
static void sle_rgb_set_state(sle_rgb_receiver_state_t new_state);
static void sle_rgb_start_scan_internal(void);

/* ============================================================================ */
/* 颜色识别函数                                                                 */
/* ============================================================================ */
const char* sle_rgb_receiver_get_color_name(uint8_t r, uint8_t g, uint8_t b) {
    uint16_t total = r + g + b;
    
    if (total < 50) {
        return "黑色";
    } else if (total > 600) {
        return "白色";
    } else if (r > g && r > b && r > 150) {
        return "红色";
    } else if (g > r && g > b && g > 150) {
        return "绿色";
    } else if (b > r && b > g && b > 150) {
        return "蓝色";
    } else if (r > 150 && g > 150 && b < 100) {
        return "黄色";
    } else if (r > 150 && g < 100 && b > 150) {
        return "紫色";
    } else if (r < 100 && g > 150 && b > 150) {
        return "青色";
    } else {
        return "混合色";
    }
}

/* ============================================================================ */
/* RGB数据处理函数                                                             */
/* ============================================================================ */
static void sle_rgb_process_received_data(uint8_t *data, uint16_t len) {
    printf("[SLE_RGB] 🔍 开始处理接收数据: 长度=%d\r\n", len);
    
    if (!data || len < 9) { // 修改：期望最小9字节（服务器端数据包大小）
        printf("[SLE_RGB] ❌ 警告: 接收到的数据长度不足 (期望:>=9, 实际:%d)\r\n", len);
        g_sle_rgb_stats.error_packets++;
        return;
    }
    
    // 打印原始数据用于调试
    printf("[SLE_RGB] 📊 原始数据: ");
    for (int i = 0; i < (len > 20 ? 20 : len); i++) {
        printf("%02X ", data[i]);
    }
    printf("\r\n");
    
    // 解析服务器端的数据包格式（8字节）
    sle_rgb_data_packet_t rgb_data = {0};
    
    // 直接解析8字节数据包
    rgb_data.red = data[0];
    rgb_data.green = data[1];
    rgb_data.blue = data[2];
    rgb_data.reserved = 0; // 填充字段设为0
    
    // 解析时间戳（4字节，小端序）
    rgb_data.timestamp = (uint32_t)data[3] | 
                        ((uint32_t)data[4] << 8) | 
                        ((uint32_t)data[5] << 16) | 
                        ((uint32_t)data[6] << 24);
    
    // 解析亮度（2字节，小端序）
    if (len >= 9) {
        rgb_data.brightness = (uint16_t)data[7] | ((uint16_t)data[8] << 8);
    } else {
        rgb_data.brightness = 0;
    }
    
    // 更新统计信息
    g_sle_rgb_stats.total_packets++;
    g_sle_rgb_stats.valid_packets++;
    g_sle_rgb_stats.last_timestamp = rgb_data.timestamp;
    
    // 保存最新数据
    g_latest_rgb_data = rgb_data;
    g_new_rgb_data_available = true;
    
    const char* color_name = sle_rgb_receiver_get_color_name(rgb_data.red, rgb_data.green, rgb_data.blue);
    
    printf("\r\n========== SLE RGB数据接收 ==========\r\n");
    printf("[SLE_RGB] 📦 收到第%u个RGB数据包\r\n", g_sle_rgb_stats.total_packets);
    printf("[SLE_RGB] 🎨 RGB值: R=%d, G=%d, B=%d\r\n", rgb_data.red, rgb_data.green, rgb_data.blue);
    printf("[SLE_RGB] 💡 亮度: %d\r\n", rgb_data.brightness);
    printf("[SLE_RGB] 🏷️  颜色: %s\r\n", color_name);
    printf("[SLE_RGB] ⏰ 时间戳: %u\r\n", rgb_data.timestamp);
    printf("[SLE_RGB] ✅ 数据已保存，g_new_rgb_data_available = true\r\n");
    printf("=====================================\r\n");
    
    // 调用用户回调函数
    if (g_data_callback) {
        printf("[SLE_RGB] 📞 调用用户数据回调函数\r\n");
        g_data_callback(&rgb_data);
    } else {
        printf("[SLE_RGB] ⚠️  用户数据回调函数未设置\r\n");
    }
}

/* ============================================================================ */
/* 状态管理函数                                                                 */
/* ============================================================================ */
static void sle_rgb_set_state(sle_rgb_receiver_state_t new_state) {
    if (g_sle_rgb_state != new_state) {
        printf("[SLE_RGB] 状态变化: %d -> %d\r\n", g_sle_rgb_state, new_state);
        g_sle_rgb_state = new_state;
        
        // 调用用户回调函数
        if (g_connection_callback) {
            g_connection_callback(new_state);
        }
    }
}

/* ============================================================================ */
/* SLE事件回调函数                                                             */
/* ============================================================================ */

/* SLE使能回调 */
void sle_rgb_sle_enable_cbk(errcode_t status) {
    if (status == 0) {
        printf("[SLE_RGB] ✅ SLE使能成功，开始扫描设备...\r\n");
        sle_rgb_start_scan_internal();
    } else {
        printf("[SLE_RGB] ❌ SLE使能失败，状态码: %d\r\n", status);
        sle_rgb_set_state(SLE_RGB_STATE_IDLE);
    }
}

/* 扫描使能回调 */
void sle_rgb_seek_enable_cbk(errcode_t status) {
    if (status == 0) {
        printf("[SLE_RGB] ✅ 扫描启动成功\r\n");
        sle_rgb_set_state(SLE_RGB_STATE_SCANNING);
    } else {
        printf("[SLE_RGB] ❌ 扫描启动失败，状态码: %d\r\n", status);
    }
}

/* 扫描停止回调 */
void sle_rgb_seek_disable_cbk(errcode_t status) {
    printf("[SLE_RGB] 🔍 扫描停止回调被调用，状态: %d\r\n", status);
    if (status == 0) {
        printf("[SLE_RGB] 🔍 扫描停止成功，开始连接远程设备...\r\n");
        printf("[SLE_RGB] 🎯 连接目标地址: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
               g_remote_addr.addr[0], g_remote_addr.addr[1], g_remote_addr.addr[2],
               g_remote_addr.addr[3], g_remote_addr.addr[4], g_remote_addr.addr[5]);
        sle_rgb_set_state(SLE_RGB_STATE_CONNECTING);
        
        errcode_t conn_result = sle_connect_remote_device(&g_remote_addr);
        printf("[SLE_RGB] 🔗 连接请求结果: %d\r\n", conn_result);
    } else {
        printf("[SLE_RGB] ❌ 扫描停止失败，状态: %d\r\n", status);
    }
}

/* 扫描结果回调 */
void sle_rgb_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data) {
    if (seek_result_data != NULL) {
        printf("[SLE_RGB] 🔍 发现设备: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
               seek_result_data->addr.addr[0], seek_result_data->addr.addr[1],
               seek_result_data->addr.addr[2], seek_result_data->addr.addr[3],
               seek_result_data->addr.addr[4], seek_result_data->addr.addr[5]);
        
        // 检查设备名称是否匹配目标设备
        bool found_target = false;
        bool has_name_data = false;
        
        if (seek_result_data->data != NULL && seek_result_data->data_length > 0) {
            uint8_t *data = seek_result_data->data;
            uint16_t len = seek_result_data->data_length;
            uint16_t idx = 0;
            
            printf("[SLE_RGB] 📊 扫描数据长度: %d\r\n", len);
            
            while (idx < len) {
                uint8_t field_len = data[idx];
                if (field_len == 0 || idx + field_len > len) break;
                
                uint8_t field_type = data[idx + 1];
                printf("[SLE_RGB] 📋 字段类型: 0x%02X, 长度: %d\r\n", field_type, field_len);
                
                if (field_type == 0x09) { // Complete Local Name
                    uint8_t name_len = field_len - 1;
                    char device_name[64] = {0};
                    if (name_len < sizeof(device_name) - 1) {
                        memcpy(device_name, &data[idx + 2], name_len);
                        device_name[name_len] = '\0';
                        printf("[SLE_RGB] 📱 发现设备名称: '%s'\r\n", device_name);
                        has_name_data = true;
                        
                        // 更灵活的设备名称匹配
                        if (strstr(device_name, "RGB") != NULL ||
                            strstr(device_name, "TCS3200") != NULL ||
                            strstr(device_name, "Server") != NULL ||
                            strstr(device_name, "Color") != NULL) {
                            found_target = true;
                            printf("[SLE_RGB] ✅ 找到目标RGB服务器设备!\r\n");
                        }
                    }
                }
                idx += field_len + 1;
            }
        }
        
        // 如果没有找到设备名称数据，也尝试连接（可能是广播数据格式不同）
        if (!has_name_data) {
            printf("[SLE_RGB] ⚠️  未找到设备名称数据，尝试连接所有发现的设备...\r\n");
            found_target = true;
        }
        
        if (found_target) {
            // 保存远程设备地址并停止扫描
            g_remote_addr = seek_result_data->addr;
            printf("[SLE_RGB] 🎯 目标设备地址已保存: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
                   g_remote_addr.addr[0], g_remote_addr.addr[1], g_remote_addr.addr[2],
                   g_remote_addr.addr[3], g_remote_addr.addr[4], g_remote_addr.addr[5]);
            printf("[SLE_RGB] 🛑 停止扫描...\r\n");
            (void)sle_stop_seek();
        }
    }
}

/* 连接状态变化回调 */
void sle_rgb_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr,
                                       sle_acb_state_t conn_state, sle_pair_state_t pair_state, 
                                       sle_disc_reason_t disc_reason) {
    printf("[SLE_RGB] 🔗 连接状态变化回调被调用\r\n");
    printf("[SLE_RGB] 📊 连接ID: %d, 状态: %d, 配对状态: %d\r\n", conn_id, conn_state, pair_state);
    if (addr) {
        printf("[SLE_RGB] 📍 远程地址: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
               addr->addr[0], addr->addr[1], addr->addr[2],
               addr->addr[3], addr->addr[4], addr->addr[5]);
    }
    
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        printf("[SLE_RGB] ✅ 设备连接成功!\r\n");
        g_sle_conn_id = conn_id;
        sle_rgb_set_state(SLE_RGB_STATE_CONNECTED);
    } else if (conn_state == SLE_ACB_STATE_NONE) {
        printf("[SLE_RGB] ❌ 设备连接断开，断开原因: %d\r\n", disc_reason);
        sle_rgb_set_state(SLE_RGB_STATE_IDLE);
        g_sle_conn_id = 0;
    } else {
        printf("[SLE_RGB] 🔄 连接状态: %d (其他状态)\r\n", conn_state);
    }
}

/* 配对完成回调 */
void sle_rgb_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status) {
    (void)addr;
    printf("[SLE_RGB] 🔐 配对完成: conn_id=%d, 状态=%d\r\n", conn_id, status);
    if (status == 0) {
        printf("[SLE_RGB] ✅ 配对成功，开始接收数据...\r\n");
        sle_rgb_set_state(SLE_RGB_STATE_RECEIVING);
    }
}

/* 通知回调 */
static void sle_rgb_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
                                   errcode_t status) {
    (void)client_id;
    (void)conn_id;
    printf("[SLE_RGB] 📨 通知回调被调用: 状态=%d, 数据指针=%p, 数据长度=%d\r\n", 
           status, data, data ? data->data_len : 0);
    
    if (status == 0 && data != NULL && data->data_len > 0) {
        printf("[SLE_RGB] 📨 收到通知数据: 长度=%d\r\n", data->data_len);
        // 打印前几个字节用于调试
        printf("[SLE_RGB] 📨 数据内容: ");
        for (int i = 0; i < (data->data_len > 16 ? 16 : data->data_len); i++) {
            printf("%02X ", data->data[i]);
        }
        printf("\r\n");
        sle_rgb_process_received_data(data->data, data->data_len);
    } else {
        printf("[SLE_RGB] ❌ 通知回调数据无效: status=%d, data=%p, len=%d\r\n", 
               status, data, data ? data->data_len : 0);
    }
}

/* 指示回调 */
static void sle_rgb_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
                                 errcode_t status) {
    (void)client_id;
    (void)conn_id;
    if (status == 0 && data != NULL && data->data_len > 0) {
        printf("[SLE_RGB] 📧 收到指示数据: 长度=%d\r\n", data->data_len);
        sle_rgb_process_received_data(data->data, data->data_len);
    }
}

/* 信息交换回调 */
void sle_rgb_exchange_info_cbk(uint8_t client_id, uint16_t conn_id, ssap_exchange_info_t *param,
                              errcode_t status) {
    printf("[SLE_RGB] 📋 信息交换完成: 客户端ID=%d, 状态=%d\r\n", client_id, status);
    if (param) {
        printf("[SLE_RGB] MTU大小: %d, 版本: %d\r\n", param->mtu_size, param->version);
    }

    // 开始查找RGB服务 (使用特定的服务UUID)
    ssapc_find_structure_param_t find_param = {0};
    find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;
    find_param.start_hdl = 1;
    find_param.end_hdl = 0xFFFF;
    
    // 设置要查找的服务UUID (0xABCD)
    sle_uuid_t service_uuid = {0};
    service_uuid.len = 2; // 16-bit UUID
    service_uuid.uuid[0] = (SLE_UUID_SERVER_SERVICE & 0xFF);
    service_uuid.uuid[1] = ((SLE_UUID_SERVER_SERVICE >> 8) & 0xFF);
    find_param.uuid = service_uuid;
    
    printf("[SLE_RGB] 🔍 开始查找RGB服务 (UUID: 0x%04X)...\r\n", SLE_UUID_SERVER_SERVICE);
    (void)ssapc_find_structure(0, conn_id, &find_param);
}

/* 发现服务回调 */
void sle_rgb_find_structure_cbk(uint8_t client_id, uint16_t conn_id, ssapc_find_service_result_t *service,
                               errcode_t status) {
    printf("[SLE_RGB] 🔍 发现结构: 客户端=%d, 连接=%d, 状态=%d\r\n", client_id, conn_id, status);
    if (service) {
        printf("[SLE_RGB] 结构句柄范围: 0x%02x - 0x%02x\r\n", service->start_hdl, service->end_hdl);
        
        // 判断是服务还是特征
        if (service->uuid.len == 2 && 
            service->uuid.uuid[0] == (SLE_UUID_SERVER_SERVICE & 0xFF) &&
            service->uuid.uuid[1] == ((SLE_UUID_SERVER_SERVICE >> 8) & 0xFF)) {
            // 这是RGB服务
            printf("[SLE_RGB] ✅ 找到RGB服务!\r\n");
            g_find_service_result.start_hdl = service->start_hdl;
            g_find_service_result.end_hdl = service->end_hdl;
            (void)memcpy_s(&g_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
        } else if (service->uuid.len == 2 && 
                   service->uuid.uuid[0] == (SLE_UUID_SERVER_NTF_REPORT & 0xFF) &&
                   service->uuid.uuid[1] == ((SLE_UUID_SERVER_NTF_REPORT >> 8) & 0xFF)) {
            // 这是RGB通知特征
            printf("[SLE_RGB] ✅ 找到RGB通知特征!\r\n");
            
            // 启用通知
            uint8_t ntf_enable[] = {0x01, 0x00}; // 启用通知
            ssapc_write_param_t param = {0};
            param.handle = service->start_hdl + 1; // 客户端配置描述符通常在特征后面
            param.type = SSAP_PROPERTY_TYPE_VALUE;
            param.data_len = sizeof(ntf_enable);
            param.data = ntf_enable;
            
            printf("[SLE_RGB] 🚀 启用RGB数据通知...\r\n");
            (void)ssapc_write_req(0, g_sle_conn_id, &param);
        }
    }
}

/* 服务发现完成回调 */
void sle_rgb_find_structure_cmp_cbk(uint8_t client_id, uint16_t conn_id,
                                   ssapc_find_structure_result_t *structure_result, errcode_t status) {
    (void)structure_result;
    printf("[SLE_RGB] ✅ 服务发现完成: 客户端=%d, 状态=%d\r\n", client_id, status);
    
    if (status == 0) {
        printf("[SLE_RGB] 🔍 开始查找RGB通知特征 (UUID: 0x%04X)...\r\n", SLE_UUID_SERVER_NTF_REPORT);
        
        // 查找RGB通知特征
        ssapc_find_structure_param_t find_char_param = {0};
        find_char_param.type = SSAP_FIND_TYPE_PROPERTY;
        find_char_param.start_hdl = g_find_service_result.start_hdl;
        find_char_param.end_hdl = g_find_service_result.end_hdl;
        
        // 设置要查找的特征UUID (0x1122)
        sle_uuid_t char_uuid = {0};
        char_uuid.len = 2; // 16-bit UUID
        char_uuid.uuid[0] = (SLE_UUID_SERVER_NTF_REPORT & 0xFF);
        char_uuid.uuid[1] = ((SLE_UUID_SERVER_NTF_REPORT >> 8) & 0xFF);
        find_char_param.uuid = char_uuid;
        
        (void)ssapc_find_structure(0, conn_id, &find_char_param);
    } else {
        printf("[SLE_RGB] ❌ 服务发现失败，状态=%d\r\n", status);
    }
}

/* 写入确认回调 */
void sle_rgb_write_cfm_cbk(uint8_t client_id, uint16_t conn_id, ssapc_write_result_t *write_result,
                          errcode_t status) {
    (void)conn_id;
    (void)write_result;
    printf("[SLE_RGB] ✍️  写入确认: 客户端=%d, 状态=%d\r\n", client_id, status);
    if (status == 0) {
        printf("[SLE_RGB] ✅ 通知启用成功，开始接收RGB数据...\r\n");
        sle_rgb_set_state(SLE_RGB_STATE_RECEIVING);
    } else {
        printf("[SLE_RGB] ❌ 通知启用失败，状态=%d\r\n", status);
    }
}

/* ============================================================================ */
/* 回调注册函数                                                                 */
/* ============================================================================ */
static void sle_rgb_register_seek_callbacks(void) {
    g_seek_cbk.sle_enable_cb = sle_rgb_sle_enable_cbk;
    g_seek_cbk.seek_enable_cb = sle_rgb_seek_enable_cbk;
    g_seek_cbk.seek_disable_cb = sle_rgb_seek_disable_cbk;
    g_seek_cbk.seek_result_cb = sle_rgb_seek_result_info_cbk;
}

static void sle_rgb_register_connect_callbacks(void) {
    g_connect_cbk.connect_state_changed_cb = sle_rgb_connect_state_changed_cbk;
    g_connect_cbk.pair_complete_cb = sle_rgb_pair_complete_cbk;
}

static void sle_rgb_register_ssapc_callbacks(void) {
    g_ssapc_cbk.exchange_info_cb = sle_rgb_exchange_info_cbk;
    g_ssapc_cbk.find_structure_cb = sle_rgb_find_structure_cbk;
    g_ssapc_cbk.find_structure_cmp_cb = sle_rgb_find_structure_cmp_cbk;
    g_ssapc_cbk.write_cfm_cb = sle_rgb_write_cfm_cbk;
    g_ssapc_cbk.notification_cb = sle_rgb_notification_cb;
    g_ssapc_cbk.indication_cb = sle_rgb_indication_cb;
}

/* ============================================================================ */
/* 内部功能函数                                                                 */
/* ============================================================================ */
static void sle_rgb_start_scan_internal(void) {
    printf("[SLE_RGB] 🔍 开始扫描SLE设备...\r\n");
    
    sle_seek_param_t param = {0};
    param.own_addr_type = 0;
    param.filter_duplicates = 0;
    param.seek_filter_policy = 0;
    param.seek_phys = 1;
    param.seek_type[0] = 0;
    param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;
    param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;
    (void)sle_set_seek_param(&param);
    (void)sle_start_seek();
}

static void sle_rgb_speed_connect_param_init(void) {
    sle_default_connect_param_t param = {0};
    param.enable_filter_policy = 0;
    param.gt_negotiate = 0;
    param.initiate_phys = 1;
    param.max_interval = SPEED_DEFAULT_CONN_INTERVAL;
    param.min_interval = SPEED_DEFAULT_CONN_INTERVAL;
    param.scan_interval = SPEED_DEFAULT_SCAN_INTERVAL;
    param.scan_window = SPEED_DEFAULT_SCAN_WINDOW;
    param.timeout = SPEED_DEFAULT_TIMEOUT_MULTIPLIER;
    (void)sle_default_connection_param_set(&param);
}

/* ============================================================================ */
/* 公开API实现                                                                  */
/* ============================================================================ */

errcode_t sle_rgb_receiver_init(void) {
    printf("[SLE_RGB] 🚀 初始化SLE RGB接收器...\r\n");
    
    // 初始化统计信息
    memset(&g_sle_rgb_stats, 0, sizeof(g_sle_rgb_stats));
    memset(&g_latest_rgb_data, 0, sizeof(g_latest_rgb_data));
    g_new_rgb_data_available = false;
    g_sle_conn_id = 0;
    
    // 设置本地地址
    uint8_t local_addr[6] = {0x13, 0x67, 0x5c, 0x07, 0x00, 0x53}; // 与客户端稍有不同
    sle_addr_t local_address;
    local_address.type = 0;
    (void)memcpy_s(local_address.addr, 6, local_addr, 6);
    
    // 注册回调函数
    sle_rgb_register_seek_callbacks();
    sle_rgb_register_connect_callbacks();
    sle_rgb_register_ssapc_callbacks();
    sle_rgb_speed_connect_param_init();
    
    // 注册SLE回调
    (void)sle_announce_seek_register_callbacks(&g_seek_cbk);
    (void)sle_connection_register_callbacks(&g_connect_cbk);
    (void)ssapc_register_callbacks(&g_ssapc_cbk);
    
    // 启用SLE并设置地址
    (void)enable_sle();
    (void)sle_set_local_addr(&local_address);
    
    sle_rgb_set_state(SLE_RGB_STATE_IDLE);
    printf("[SLE_RGB] ✅ SLE RGB接收器初始化完成\r\n");
    
    return ERRCODE_SUCC;
}

errcode_t sle_rgb_receiver_deinit(void) {
    printf("[SLE_RGB] 🛑 反初始化SLE RGB接收器...\r\n");
    
    // 停止当前操作
    sle_rgb_receiver_stop();
    
    // 清理状态
    g_sle_rgb_state = SLE_RGB_STATE_IDLE;
    g_new_rgb_data_available = false;
    g_sle_conn_id = 0;
    g_data_callback = NULL;
    g_connection_callback = NULL;
    
    printf("[SLE_RGB] ✅ SLE RGB接收器反初始化完成\r\n");
    return ERRCODE_SUCC;
}

errcode_t sle_rgb_receiver_start(void) {
    printf("[SLE_RGB] 🚀 启动SLE RGB接收功能...\r\n");
    
    if (g_sle_rgb_state != SLE_RGB_STATE_IDLE) {
        printf("[SLE_RGB] ⚠️  当前状态不允许启动: %d\r\n", g_sle_rgb_state);
        return ERRCODE_FAIL;
    }
    
    // 重置统计信息
    sle_rgb_receiver_reset_statistics();
    
    // 启动扫描(通过SLE使能回调自动触发)
    printf("[SLE_RGB] ⏳ 等待SLE使能完成后自动开始扫描...\r\n");
    
    return ERRCODE_SUCC;
}

errcode_t sle_rgb_receiver_stop(void) {
    printf("[SLE_RGB] 🛑 停止SLE RGB接收功能...\r\n");
    
    // 断开连接
    if (g_sle_conn_id != 0) {
        (void)sle_disconnect_remote_device(&g_remote_addr);
        g_sle_conn_id = 0;
    }
    
    // 停止扫描
    if (g_sle_rgb_state == SLE_RGB_STATE_SCANNING) {
        (void)sle_stop_seek();
    }
    
    sle_rgb_set_state(SLE_RGB_STATE_IDLE);
    printf("[SLE_RGB] ✅ SLE RGB接收功能已停止\r\n");
    
    return ERRCODE_SUCC;
}

sle_rgb_receiver_state_t sle_rgb_receiver_get_state(void) {
    return g_sle_rgb_state;
}

bool sle_rgb_receiver_is_connected(void) {
    return (g_sle_rgb_state == SLE_RGB_STATE_CONNECTED || g_sle_rgb_state == SLE_RGB_STATE_RECEIVING);
}

bool sle_rgb_receiver_get_latest_rgb(sle_rgb_data_packet_t *rgb_data) {
    if (!rgb_data) {
        return false;
    }
    
    if (g_new_rgb_data_available) {
        *rgb_data = g_latest_rgb_data;
        g_new_rgb_data_available = false; // 标记数据已被读取
        return true;
    }
    
    return false;
}

errcode_t sle_rgb_receiver_get_statistics(sle_rgb_statistics_t *stats) {
    if (!stats) {
        return ERRCODE_FAIL;
    }
    
    *stats = g_sle_rgb_stats;
    return ERRCODE_SUCC;
}

void sle_rgb_receiver_reset_statistics(void) {
    memset(&g_sle_rgb_stats, 0, sizeof(g_sle_rgb_stats));
    printf("[SLE_RGB] 📊 统计信息已重置\r\n");
}

void sle_rgb_receiver_set_data_callback(void (*callback)(const sle_rgb_data_packet_t *data)) {
    g_data_callback = callback;
    printf("[SLE_RGB] 📝 数据回调函数已设置\r\n");
}

void sle_rgb_receiver_set_connection_callback(void (*callback)(sle_rgb_receiver_state_t state)) {
    g_connection_callback = callback;
    printf("[SLE_RGB] 📝 连接回调函数已设置\r\n");
}

errcode_t sle_rgb_receiver_rescan(void) {
    printf("[SLE_RGB] 🔄 强制重新扫描SLE设备...\r\n");
    
    // 先停止当前扫描
    if (g_sle_rgb_state == SLE_RGB_STATE_SCANNING) {
        (void)sle_stop_seek();
        osal_msleep(100); // 等待停止完成
    }
    
    // 重新开始扫描
    sle_rgb_start_scan_internal();
    
    return ERRCODE_SUCC;
}

errcode_t sle_rgb_receiver_manual_connect(const sle_addr_t *target_addr) {
    if (!target_addr) {
        printf("[SLE_RGB] ❌ 手动连接失败：目标地址为空\r\n");
        return ERRCODE_FAIL;
    }
    
    printf("[SLE_RGB] 🔗 手动连接目标设备: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
           target_addr->addr[0], target_addr->addr[1], target_addr->addr[2],
           target_addr->addr[3], target_addr->addr[4], target_addr->addr[5]);
    
    // 保存目标地址
    g_remote_addr = *target_addr;
    
    // 停止当前扫描
    if (g_sle_rgb_state == SLE_RGB_STATE_SCANNING) {
        (void)sle_stop_seek();
        osal_msleep(100);
    }
    
    // 设置连接状态并尝试连接
    sle_rgb_set_state(SLE_RGB_STATE_CONNECTING);
    errcode_t result = sle_connect_remote_device(&g_remote_addr);
    printf("[SLE_RGB] 🔗 手动连接请求结果: %d\r\n", result);
    
    return result;
} 