

#include <stdio.h>
#include "securec.h"
#include "errcode.h"
#include "osal_debug.h"
#include "soc_osal.h"
#include "common_def.h"
#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "vest_sle_server.h"
#include "vest_sle_server_adv.h"
#include "su03t_uart.h"
#include "cmsis_os2.h"


#define VEST_SLE_SERVER_CONN_INTERVAL_MIN_DEFAULT  100
#define VEST_SLE_SERVER_CONN_INTERVAL_MAX_DEFAULT  200 
#define VEST_SLE_SERVER_CONN_MAX_LATENCY           0
#define VEST_SLE_SERVER_CONN_SUPERVISION_TIMEOUT  400
#define VEST_SLE_SERVER_PAIR_TIMEOUT               10000
#define VEST_SLE_SERVER_LOG                        "[vest sle server]"


#define SLE_INVALID_CONN_ID    0xFFFF
#define UUID_LEN_2             2
#define UUID_16BIT_LEN         2
#define UUID_128BIT_LEN        16
#define DEFAULT_PAYLOAD_SIZE   251
#define UWB_DATA_PACKET_SIZE   sizeof(uwb_packet_t)
#define SLE_MTU_SIZE_DEFAULT   512
#define VEST_SLE_ADV_HANDLE_DEFAULT  1


#define SLE_UUID_VEST_SERVICE      0xABC0

#define SLE_UUID_VEST_NTF_REPORT   0xABC1


#define SLE_UUID_TEST_PROPERTIES  (SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE)


static uint8_t g_sle_uuid_app_uuid[SLE_UUID_LEN] = {
    0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
    0x00, 0x00, 0x00, 0x00, 0x12, 0x34, 0x56, 0x78,
};


static uint8_t g_sle_base[] = {0x76, 0x65, 0x73, 0x74, 0x5F, 0x75, 0x77, 0x62}; // "vest_uwb"


static uint8_t g_vest_property_value[] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};


static uint16_t g_sle_conn_hdl = SLE_INVALID_CONN_ID;
static uint8_t g_vest_server_id = 0;
static uint16_t g_vest_service_hdl = 0;
static uint16_t g_vest_property_hdl = 0;
static bool g_vest_server_init_flag = false;
static bool g_is_connected = false;


typedef struct {
    uint8_t header;        
    uint8_t data_type;     
    uint8_t heart_rate;    
    uint8_t spo2;          
    uint8_t systolic;      
    uint8_t diastolic;     
    uint8_t footer;        
    uint8_t fall_status;   
} health_packet_t;


typedef enum {
    FALL_STATE_NORMAL = 0,    
    FALL_STATE_POTENTIAL = 1, 
    FALL_STATE_CONFIRMED = 2, 
} fall_detection_state_t;


static void encode2byte_little(uint8_t *ptr, uint16_t data);
static void sle_uuid_set_base(sle_uuid_t *out);
static void sle_uuid_setu2(uint16_t u2, sle_uuid_t *out);
static void sle_uuid_print(sle_uuid_t *uuid);


static void ssaps_mtu_changed_cbk(uint8_t server_id, uint16_t conn_id, ssap_exchange_info_t *mtu_size, errcode_t status)
{
    osal_printk("[VEST SLE] MTU变更回调 server_id:%d, conn_id:%d, mtu_size:%d, status:%d\r\n", 
                server_id, conn_id, mtu_size->mtu_size, status);
    if (status != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] MTU变更失败\r\n");
    }
}

static void ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    osal_printk("[VEST SLE] 启动服务回调 server_id:%d, handle:%d, status:0x%x\r\n", server_id, handle, status);
}

static void ssaps_add_service_cbk(uint8_t server_id, sle_uuid_t *uuid, uint16_t handle, errcode_t status)
{
    osal_printk("[VEST SLE] 添加服务回调 server_id:%d, handle:%d, status:0x%x\r\n", server_id, handle, status);
    g_vest_service_hdl = handle;
    sle_uuid_print(uuid);
}

static void ssaps_add_property_cbk(uint8_t server_id,
                                   sle_uuid_t *uuid,
                                   uint16_t service_handle,
                                   uint16_t handle,
                                   errcode_t status)
{
    osal_printk("[VEST SLE] 添加特征回调 server_id:%d, service_handle:%d, handle:%d, status:0x%x\r\n",
                server_id, service_handle, handle, status);
    g_vest_property_hdl = handle;
    sle_uuid_print(uuid);
}

static void ssaps_add_descriptor_cbk(uint8_t server_id,
                                     sle_uuid_t *uuid,
                                     uint16_t service_handle,
                                     uint16_t property_handle,
                                     errcode_t status)
{
    osal_printk("[VEST SLE] 添加描述符回调 server_id:%d, service_handle:%d, property_handle:%d, status:0x%x\r\n",
                server_id, service_handle, property_handle, status);
    sle_uuid_print(uuid);
}

static void ssaps_delete_all_service_cbk(uint8_t server_id, errcode_t status)
{
    osal_printk("[VEST SLE] 删除所有服务回调 server_id:%d, status:0x%x\r\n", server_id, status);
}

static void ssaps_read_request_cbk(uint8_t server_id,
                                   uint16_t conn_id,
                                   ssaps_req_read_cb_t *read_cb_para,
                                   errcode_t status)
{
    osal_printk("[VEST SLE] 读取请求回调 server_id:%d, conn_id:%d, handle:%d, status:0x%x\r\n",
                server_id, conn_id, read_cb_para->handle, status);
}

static void ssaps_write_request_cbk(uint8_t server_id,
                                    uint16_t conn_id,
                                    ssaps_req_write_cb_t *write_cb_para,
                                    errcode_t status)
{
    osal_printk("[VEST SLE] 写入请求回调 server_id:%d, conn_id:%d, handle:%d, status:0x%x\r\n",
                server_id, conn_id, write_cb_para->handle, status);
    
    if ((write_cb_para != NULL) && (write_cb_para->length > 0)) {
        osal_printk("[VEST SLE] 接收到客户端数据，长度:%d\r\n", write_cb_para->length);
        
        
        for (uint16_t i = 0; i < write_cb_para->length; i++) {
            osal_printk("0x%02x ", write_cb_para->value[i]);
        }
        osal_printk("\r\n");
        
        
        if (write_cb_para->length >= sizeof(health_packet_t)) {
            health_packet_t *health_data = (health_packet_t *)write_cb_para->value;
            
            
            if (health_data->header == 0x55 && health_data->footer == 0xAA) {
                osal_printk("[VEST SLE] ========== 健康数据解析结果 ==========\r\n");
                osal_printk("[VEST SLE] 数据包头: 0x%02x\r\n", health_data->header);
                osal_printk("[VEST SLE] 数据类型: 0x%02x (%s)\r\n", 
                           health_data->data_type, 
                           health_data->data_type == 0x01 ? "健康数据" : "未知数据");
                osal_printk("[VEST SLE] 心率: %d bpm\r\n", health_data->heart_rate);
                osal_printk("[VEST SLE] 血氧: %d%%\r\n", health_data->spo2);
                osal_printk("[VEST SLE] 收缩压: %d mmHg\r\n", health_data->systolic);
                osal_printk("[VEST SLE] 舒张压: %d mmHg\r\n", health_data->diastolic);
                osal_printk("[VEST SLE] 数据包尾: 0x%02x\r\n", health_data->footer);
                
                
                const char* fall_status_str = "正常";
                switch (health_data->fall_status) {
                    case FALL_STATE_NORMAL:
                        fall_status_str = "正常";
                        break;
                    case FALL_STATE_POTENTIAL:
                        fall_status_str = "潜在跌倒";
                        break;
                    case FALL_STATE_CONFIRMED:
                        fall_status_str = "确认跌倒";
                        break;
                    default:
                        fall_status_str = "未知状态";
                        break;
                }
                osal_printk("[VEST SLE] 跌倒状态: %d (%s)\r\n", health_data->fall_status, fall_status_str);
                
                
                osal_printk("[VEST SLE] ========== 健康状态评估 ==========\r\n");
                
                
                if (health_data->heart_rate > 0) {
                    if (health_data->heart_rate < 60) {
                        osal_printk("[VEST SLE] ⚠️  心率偏低: %d bpm (正常范围: 60-100)\r\n", health_data->heart_rate);
                    } else if (health_data->heart_rate > 100) {
                        osal_printk("[VEST SLE] ⚠️  心率偏高: %d bpm (正常范围: 60-100)\r\n", health_data->heart_rate);
                    } else {
                        osal_printk("[VEST SLE] ✅ 心率正常: %d bpm\r\n", health_data->heart_rate);
                    }
                } else {
                    osal_printk("[VEST SLE] ❓ 心率数据无效\r\n");
                }
                
                
                if (health_data->spo2 > 0) {
                    if (health_data->spo2 < 95) {
                        osal_printk("[VEST SLE] ⚠️  血氧偏低: %d%% (正常范围: 95-100%%)\r\n", health_data->spo2);
                    } else {
                        osal_printk("[VEST SLE] ✅ 血氧正常: %d%%\r\n", health_data->spo2);
                    }
                } else {
                    osal_printk("[VEST SLE] ❓ 血氧数据无效\r\n");
                }
                
                
                if (health_data->systolic > 0 && health_data->diastolic > 0) {
                    bool bp_normal = true;
                    if (health_data->systolic < 90 || health_data->systolic > 140) {
                        osal_printk("[VEST SLE] ⚠️  收缩压异常: %d mmHg (正常范围: 90-140)\r\n", health_data->systolic);
                        bp_normal = false;
                    }
                    if (health_data->diastolic < 60 || health_data->diastolic > 90) {
                        osal_printk("[VEST SLE] ⚠️  舒张压异常: %d mmHg (正常范围: 60-90)\r\n", health_data->diastolic);
                        bp_normal = false;
                    }
                    if (bp_normal) {
                        osal_printk("[VEST SLE] ✅ 血压正常: %d/%d mmHg\r\n", health_data->systolic, health_data->diastolic);
                    }
                } else {
                    osal_printk("[VEST SLE] ❓ 血压数据无效\r\n");
                }
                
                
                if (health_data->fall_status != FALL_STATE_NORMAL) {
                    osal_printk("[VEST SLE] 🚨 检测到跌倒风险: %s\r\n", fall_status_str);
                    
                    
                    if (health_data->fall_status == FALL_STATE_POTENTIAL || 
                        health_data->fall_status == FALL_STATE_CONFIRMED) {
                        su03t_send_fall_alert_with_data(health_data->heart_rate, 
                                                       health_data->systolic, 
                                                       health_data->diastolic, 
                                                       health_data->spo2);
                        osal_printk("[VEST SLE] 已触发SU-03T跌倒报警播报\r\n");
                    }
                } else {
                    osal_printk("[VEST SLE] ✅ 跌倒检测正常\r\n");
                }
                
                osal_printk("[VEST SLE] ======================================\r\n");
                
                
                su03t_update_health_data(health_data->heart_rate, 
                                       health_data->systolic, 
                                       health_data->diastolic, 
                                       health_data->spo2);
                
                
                osal_printk("[VEST SLE] ========== 异常检测和SU-03T指令发送 ==========\r\n");
                
                
                bool bp_abnormal = false;
                if (health_data->systolic > 0 && health_data->diastolic > 0) {
                    if (health_data->systolic < 60 || health_data->systolic > 180 ||
                        health_data->diastolic < 40 || health_data->diastolic > 110) {
                        bp_abnormal = true;
                        osal_printk("[VEST SLE] 🚨 检测到血压异常: %d/%d mmHg\r\n", 
                                   health_data->systolic, health_data->diastolic);
                    }
                }
                
                
                bool hr_abnormal = false;
                if (health_data->heart_rate > 0) {
                    if (health_data->heart_rate < 40 || health_data->heart_rate > 140) {
                        hr_abnormal = true;
                        osal_printk("[VEST SLE] 🚨 检测到心率异常: %d bpm\r\n", health_data->heart_rate);
                    }
                }
                
                
                bool spo2_abnormal = false;
                if (health_data->spo2 > 0) {
                    if (health_data->spo2 < 85) {
                        spo2_abnormal = true;
                        osal_printk("[VEST SLE] 🚨 检测到血氧异常: %d%%\r\n", health_data->spo2);
                    }
                }
                
                
                if (bp_abnormal || hr_abnormal || spo2_abnormal) {
                    osal_printk("[VEST SLE] 开始按优先级发送SU-03T异常指令...\r\n");
                    
                    
                    if (bp_abnormal) {
                        osal_printk("[VEST SLE] 发送血压异常指令: AA 55 07 00 00 55 AA\r\n");
                        su03t_send_blood_pressure_alert();
                        osal_printk("[VEST SLE] 血压异常指令已发送\r\n");
                        osDelay(1000); 
                    }
                    
                    
                    if (hr_abnormal) {
                        osal_printk("[VEST SLE] 发送心率异常指令: AA 55 08 00 55 AA\r\n");
                        su03t_send_heart_rate_alert();
                        osal_printk("[VEST SLE] 心率异常指令已发送\r\n");
                        osDelay(1000); 
                    }
                    
                    
                    if (spo2_abnormal) {
                        osal_printk("[VEST SLE] 发送血氧异常指令: AA 55 09 00 55 AA\r\n");
                        su03t_send_spo2_alert();
                        osal_printk("[VEST SLE] 血氧异常指令已发送\r\n");
                        osDelay(1000); 
                    }
                    
                    osal_printk("[VEST SLE] SU-03T异常指令发送完成\r\n");
                } else {
                    osal_printk("[VEST SLE] ✅ 所有健康指标正常，无需发送异常指令\r\n");
                }
                
                osal_printk("[VEST SLE] ==========================================\r\n");
                
                
                bool is_critical = (health_data->heart_rate > 0 && (health_data->heart_rate < 50 || health_data->heart_rate > 120)) ||
                                 (health_data->spo2 > 0 && health_data->spo2 < 90) ||
                                 (health_data->fall_status != FALL_STATE_NORMAL);
                
                if (is_critical) {
                    osal_printk("[VEST SLE] 🚨 检测到危急健康状态，建议立即关注！\r\n");
                }
                
            } else {
                osal_printk("[VEST SLE] ❌ 数据包格式错误: header=0x%02x, footer=0x%02x\r\n", 
                           health_data->header, health_data->footer);
            }
        } else {
            osal_printk("[VEST SLE] ❌ 数据长度不足，无法解析健康数据\r\n");
        }
    }
}


static errcode_t sle_ssaps_register_cbks(void)
{
    ssaps_callbacks_t ssaps_cbks = {0};
    ssaps_cbks.start_service_cb = ssaps_start_service_cbk;
    ssaps_cbks.add_service_cb = ssaps_add_service_cbk;
    ssaps_cbks.add_property_cb = ssaps_add_property_cbk;
    ssaps_cbks.add_descriptor_cb = ssaps_add_descriptor_cbk;
    ssaps_cbks.delete_all_service_cb = ssaps_delete_all_service_cbk;
    ssaps_cbks.read_request_cb = ssaps_read_request_cbk;
    ssaps_cbks.write_request_cb = ssaps_write_request_cbk;
    ssaps_cbks.mtu_changed_cb = ssaps_mtu_changed_cbk;

    return ssaps_register_callbacks(&ssaps_cbks);
}


static errcode_t sle_uuid_server_service_add(void)
{
    sle_uuid_t service_uuid = {0};
    sle_uuid_setu2(SLE_UUID_VEST_SERVICE, &service_uuid);

    osal_printk("[VEST SLE] 添加服务，UUID: 0x%04x\r\n", SLE_UUID_VEST_SERVICE);
    sle_uuid_print(&service_uuid);

    return ssaps_add_service_sync(g_vest_server_id, &service_uuid, true, &g_vest_service_hdl);
}


static errcode_t sle_uuid_server_property_add(void)
{
    errcode_t ret;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};

    
    property.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    property.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_NOTIFY;
    sle_uuid_setu2(SLE_UUID_VEST_NTF_REPORT, &property.uuid);
    
    property.value = (uint8_t *)osal_vmalloc(sizeof(g_vest_property_value));
    if (property.value == NULL) {
        osal_printk("[VEST SLE] 特征内存分配失败\r\n");
        return ERRCODE_SLE_FAIL;
    }
    
    if (memcpy_s(property.value, sizeof(g_vest_property_value), g_vest_property_value, 
                 sizeof(g_vest_property_value)) != EOK) {
        osal_printk("[VEST SLE] 特征内存复制失败\r\n");
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    
    property.value_len = sizeof(g_vest_property_value);
    
    ret = ssaps_add_property_sync(g_vest_server_id, g_vest_service_hdl, &property, &g_vest_property_hdl);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 添加特征失败: 0x%x\r\n", ret);
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    
    
    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_USER_DESCRIPTION;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.value = ntf_value;
    descriptor.value_len = sizeof(ntf_value);
    
    ret = ssaps_add_descriptor_sync(g_vest_server_id, g_vest_service_hdl, g_vest_property_hdl, &descriptor);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 添加描述符失败: 0x%x\r\n", ret);
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    
    osal_vfree(property.value);
    osal_printk("[VEST SLE] 特征和描述符添加成功\r\n");
    return ERRCODE_SLE_SUCCESS;
}


static errcode_t sle_server_add(void)
{
    sle_uuid_t app_uuid = {0};
    
    
    app_uuid.len = UUID_128BIT_LEN;
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, UUID_128BIT_LEN) != EOK) {
        osal_printk("[VEST SLE] UUID内存复制失败\r\n");
        return ERRCODE_FAIL;
    }
    
    errcode_t ret = ssaps_register_server(&app_uuid, &g_vest_server_id);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 注册服务端失败: 0x%x\r\n", ret);
        return ret;
    }

    ret = sle_uuid_server_service_add();
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 添加服务失败: 0x%x\r\n", ret);
        ssaps_unregister_server(g_vest_server_id);
        return ret;
    }

    ret = sle_uuid_server_property_add();
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 添加特征失败: 0x%x\r\n", ret);
        ssaps_unregister_server(g_vest_server_id);
        return ret;
    }

    ret = ssaps_start_service(g_vest_server_id, g_vest_service_hdl);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 启动服务失败: 0x%x\r\n", ret);
        ssaps_unregister_server(g_vest_server_id);
        return ret;
    }

    osal_printk("[VEST SLE] SLE服务端添加成功，server_id:%d\r\n", g_vest_server_id);
    return ERRCODE_SLE_SUCCESS;
}

errcode_t vest_sle_server_send_report_by_uuid(msg_data_t msg_data)
{
    if (g_sle_conn_hdl == SLE_INVALID_CONN_ID) {
        osal_printk("[VEST SLE] 客户端未连接\r\n");
        return ERRCODE_SLE_FAIL;
    }

    if (msg_data.value == NULL || msg_data.value_len == 0) {
        osal_printk("[VEST SLE] 数据无效\r\n");
        return ERRCODE_SLE_FAIL;
    }

    sle_uuid_t uuid = {0};
    sle_uuid_setu2(SLE_UUID_VEST_NTF_REPORT, &uuid);

    ssaps_ntf_ind_by_uuid_t param = {0};
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.uuid = uuid;
    param.value = msg_data.value;
    param.value_len = msg_data.value_len;

    errcode_t ret = ssaps_notify_indicate_by_uuid(g_vest_server_id, g_sle_conn_hdl, &param);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 发送通知失败: 0x%x\r\n", ret);
        return ret;
    }

    return ERRCODE_SLE_SUCCESS;
}

errcode_t vest_sle_server_send_report_by_handle(msg_data_t msg_data)
{
    if (!g_is_connected) {
        osal_printk("[VEST SLE] 客户端未连接\r\n");
        return ERRCODE_SLE_FAIL;
    }

    if (msg_data.value == NULL || msg_data.value_len == 0) {
        osal_printk("[VEST SLE] 数据无效\r\n");
        return ERRCODE_SLE_FAIL;
    }

    ssaps_ntf_ind_t param = {0};
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.handle = g_vest_property_hdl;
    param.value = msg_data.value;
    param.value_len = msg_data.value_len;

    errcode_t ret = ssaps_notify_indicate(g_vest_server_id, g_sle_conn_hdl, &param);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 发送通知失败: 0x%x\r\n", ret);
        return ret;
    }

    return ERRCODE_SLE_SUCCESS;
}

static void sle_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr,
                                          sle_acb_state_t conn_state, sle_pair_state_t pair_state,
                                          sle_disc_reason_t disc_reason)
{
    unused(addr);
    osal_printk("[VEST SLE] 连接状态变更回调 conn_id:%d, conn_state:%d, pair_state:%d, disc_reason:%d\r\n",
                conn_id, conn_state, pair_state, disc_reason);

    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        g_sle_conn_hdl = conn_id;
        g_is_connected = true;
        osal_printk("[VEST SLE] 客户端已连接，conn_id:%d\r\n", conn_id);
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        g_sle_conn_hdl = SLE_INVALID_CONN_ID;
        g_is_connected = false;
        osal_printk("[VEST SLE] 客户端已断开连接\r\n");
    }
}

static void sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    unused(addr);
    osal_printk("[VEST SLE] 配对完成回调 conn_id:%d, status:0x%x\r\n", conn_id, status);
}

static errcode_t sle_conn_register_cbks(void)
{
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = sle_pair_complete_cbk;

    errcode_t ret = sle_connection_register_callbacks(&conn_cbks);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 连接回调注册失败: 0x%x\r\n", ret);
        return ret;
    }

    return ERRCODE_SLE_SUCCESS;
}

errcode_t vest_sle_server_init(void)
{
    if (g_vest_server_init_flag) {
        return ERRCODE_SLE_SUCCESS;
    }

    osal_printk("[VEST SLE] 开始初始化VEST SLE服务端...\r\n");

    
    
    

    
    errcode_t ret = enable_sle();
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 错误: enable_sle() 失败, ret=0x%x\r\n", ret);
        return ret;
    }
    osal_printk("[VEST SLE] 步骤 1: enable_sle() 成功\r\n");

    
    ret = vest_announce_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 错误: vest_announce_register_cbks() 失败, ret=0x%x\r\n", ret);
        return ret;
    }
    osal_printk("[VEST SLE] 步骤 2: 注册广播回调成功\r\n");

    
    sle_addr_t local_addr = {0};
    local_addr.type = 0;
    
    uint8_t mac[SLE_ADDR_LEN] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x02 };
    if (memcpy_s(local_addr.addr, SLE_ADDR_LEN, mac, SLE_ADDR_LEN) != EOK) {
        osal_printk("[VEST SLE] 错误: MAC地址内存复制失败\r\n");
        return ERRCODE_SLE_FAIL;
    }
    
    ret = sle_set_local_addr(&local_addr);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 错误: sle_set_local_addr() 失败, ret=0x%x\r\n", ret);
        return ret;
    }
    osal_printk("[VEST SLE] 步骤 3: 设置本地MAC地址成功: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
               local_addr.addr[0], local_addr.addr[1], local_addr.addr[2],
               local_addr.addr[3], local_addr.addr[4], local_addr.addr[5]);

    
    
    

    
    ret = sle_conn_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 错误: sle_conn_register_cbks() 失败, ret=0x%x\r\n", ret);
        return ret;
    }
    osal_printk("[VEST SLE] 步骤 4: 注册连接回调成功\r\n");

    
    ret = sle_ssaps_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 错误: sle_ssaps_register_cbks() 失败, ret=0x%x\r\n", ret);
        return ret;
    }
    osal_printk("[VEST SLE] 步骤 5: 注册SSAP回调成功\r\n");

    
    ret = sle_server_add();
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] 错误: sle_server_add() 失败, ret=0x%x\r\n", ret);
        return ret;
    }
    osal_printk("[VEST SLE] 步骤 6: 服务端添加成功, server_id=%d\r\n", g_vest_server_id);

    
    ssap_exchange_info_t parameter = {0};
    parameter.mtu_size = SLE_MTU_SIZE_DEFAULT;
    parameter.version = 1;
    ssaps_set_info(g_vest_server_id, &parameter);
    osal_printk("[VEST SLE] 步骤 7: 设置MTU信息成功\r\n");

    g_vest_server_init_flag = true;
    osal_printk("[VEST SLE] ========================================\r\n");
    osal_printk("[VEST SLE] VEST SLE服务端初始化完成!\r\n");
    osal_printk("[VEST SLE] 服务端ID: %d\r\n", g_vest_server_id);
    osal_printk("[VEST SLE] 服务句柄: %d\r\n", g_vest_service_hdl);
    osal_printk("[VEST SLE] 特征句柄: %d\r\n", g_vest_property_hdl);
    osal_printk("[VEST SLE] ========================================\r\n");

    return ERRCODE_SLE_SUCCESS;
}

uint8_t vest_sle_client_is_connected(void)
{
    return g_is_connected ? 1 : 0;
}

uint16_t vest_get_connect_id(void)
{
    return g_sle_conn_hdl;
}

void vest_sle_server_print_status(void)
{
    osal_printk("[VEST SLE] ========== VEST SLE服务端状态 ==========\r\n");
    osal_printk("[VEST SLE] 初始化状态: %s\r\n", g_vest_server_init_flag ? "已初始化" : "未初始化");
    osal_printk("[VEST SLE] 服务端ID: %d\r\n", g_vest_server_id);
    osal_printk("[VEST SLE] 服务句柄: %d\r\n", g_vest_service_hdl);
    osal_printk("[VEST SLE] 特征句柄: %d\r\n", g_vest_property_hdl);
    osal_printk("[VEST SLE] 连接状态: %s\r\n", vest_sle_client_is_connected() ? "已连接" : "未连接");
    osal_printk("[VEST SLE] 连接句柄: %d\r\n", g_sle_conn_hdl);
    osal_printk("[VEST SLE] =====================================\r\n");
}

errcode_t vest_send_uwb_data(uint16_t distance, int16_t x_coord, int16_t y_coord, int16_t angle)
{
    if (!vest_sle_client_is_connected()) {
        osal_printk("[VEST SLE] 客户端未连接，无法发送UWB数据\r\n");
        return ERRCODE_SLE_FAIL;
    }

    
    uwb_packet_t uwb_packet = {0};
    uwb_packet.header = 0x55;
    uwb_packet.data_type = 0x02;
    uwb_packet.distance = distance;
    uwb_packet.x_coord = x_coord;
    uwb_packet.y_coord = y_coord;
    uwb_packet.angle = angle;
    uwb_packet.footer = 0xAA;

    
    msg_data_t msg_data = {0};
    msg_data.value = (uint8_t *)&uwb_packet;
    msg_data.value_len = sizeof(uwb_packet_t);

    
    errcode_t ret = vest_sle_server_send_report_by_handle(msg_data);
    if (ret != ERRCODE_SLE_SUCCESS) {
        osal_printk("[VEST SLE] UWB数据发送失败: 0x%x\r\n", ret);
        return ret;
    }

    return ERRCODE_SLE_SUCCESS;
}


static void encode2byte_little(uint8_t *ptr, uint16_t data)
{
    *(uint8_t *)((ptr) + 1) = (uint8_t)((data) >> 0x8);
    *(uint8_t *)(ptr) = (uint8_t)(data);
}


static void sle_uuid_set_base(sle_uuid_t *out)
{
    errcode_t ret;
    ret = memcpy_s(out->uuid, SLE_UUID_LEN, g_sle_base, SLE_UUID_LEN);
    if (ret != EOK) {
        osal_printk("[VEST SLE] memcpy fail\r\n");
        out->len = 0;
        return;
    }
    out->len = UUID_LEN_2;
}


static void sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    sle_uuid_set_base(out);
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[14], u2); 
}


static void sle_uuid_print(sle_uuid_t *uuid)
{
    osal_printk("[VEST SLE] UUID: ");
    if (uuid == NULL) {
        osal_printk("uuid is null\r\n");
        return;
    }
    if (uuid->len == UUID_16BIT_LEN) {
        osal_printk("uuid: %02x %02x.\r\n", uuid->uuid[14], uuid->uuid[15]); 
    } else if (uuid->len == UUID_128BIT_LEN) {
        for (size_t i = 0; i < UUID_128BIT_LEN; i++) {
            osal_printk("0x%02x ", uuid->uuid[i]);
        }
        osal_printk("\r\n");
    }
} 