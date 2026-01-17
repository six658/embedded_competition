

#include "common_def.h"
#include "soc_osal.h"
#include "securec.h"
#include "product.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_errcode.h"
#include "app_init.h"
#include "sle_client.h"
#include "cmsis_os2.h"
#include "ai_system.h"  
#include <stdint.h>     


extern void health_data_update_callback(health_data_t *data);


#define SLE_MTU_SIZE_DEFAULT 512
#define SLE_SEEK_INTERVAL_DEFAULT 100
#define SLE_SEEK_WINDOW_DEFAULT 100
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16
#define DEFAULT_PAYLOAD_SIZE (SLE_MTU_SIZE_DEFAULT - 12) 


#define HEALTH_DATA 0x01


#define SLE_SERVER_NAME "health_sl"


#define SLE_UUID_SERVER_SERVICE 0xABCD

#define SLE_UUID_SERVER_NTF_REPORT 0xBCDE


typedef enum {
    CLIENT_STATE_INIT,
    CLIENT_STATE_SCANNING,
    CLIENT_STATE_CONNECTING,
    CLIENT_STATE_CONNECTED,
    CLIENT_STATE_MTU_EXCHANGED,
    CLIENT_STATE_SERVICE_DISCOVERED,
    CLIENT_STATE_SUBSCRIBED,
} sle_client_state_t;


static ssapc_find_service_result_t g_sle_find_service_result = {0};
static sle_announce_seek_callbacks_t g_sle_seek_cbk = {0};
static sle_connection_callbacks_t g_sle_connect_cbk = {0};
static ssapc_callbacks_t g_sle_ssapc_cbk = {0};
static sle_addr_t g_sle_remote_addr = {0};
static uint16_t g_sle_conn_id = 0;
static uint8_t g_client_id = 0;
static bool g_is_connected = false;
static sle_client_state_t g_client_state = CLIENT_STATE_INIT;
static uint32_t g_last_data_time = 0;  


static health_data_t g_latest_health_data = {0};
static extended_health_data_t g_latest_extended_health_data = {0};


static uint16_t g_health_char_handle = 0;


static void sle_client_sle_enable_cbk(errcode_t status);
static void sle_client_seek_enable_cbk(errcode_t status);
static void sle_client_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data);
static void sle_client_seek_disable_cbk(errcode_t status);
static void sle_client_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr, 
                                                 sle_acb_state_t conn_state, sle_pair_state_t pair_state, 
                                                 sle_disc_reason_t disc_reason);
static void sle_client_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status);
static void sle_client_exchange_info_cbk(uint8_t client_id, uint16_t conn_id, 
                                         ssap_exchange_info_t *param, errcode_t status);
static void sle_client_find_structure_cbk(uint8_t client_id, uint16_t conn_id, 
                                          ssapc_find_service_result_t *service, errcode_t status);
static void sle_client_find_property_cbk(uint8_t client_id, uint16_t conn_id, 
                                         ssapc_find_property_result_t *property, errcode_t status);
static void sle_client_find_structure_cmp_cbk(uint8_t client_id, uint16_t conn_id, 
                                              ssapc_find_structure_result_t *structure_result, errcode_t status);
static void sle_client_notification_cbk(uint8_t client_id, uint16_t conn_id, 
                                        ssapc_handle_value_t *data, errcode_t status);
static void sle_client_indication_cbk(uint8_t client_id, uint16_t conn_id, 
                                      ssapc_handle_value_t *data, errcode_t status);
static void sle_client_parse_health_data(uint8_t *data, uint16_t length);


void sle_client_start_scan(void)
{
    sle_seek_param_t param = {0};
    param.own_addr_type = 0;
    param.filter_duplicates = 0;
    param.seek_filter_policy = 0;
    param.seek_phys = 1;
    param.seek_type[0] = 1;
    param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;
    param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;
    
    errcode_t ret = sle_set_seek_param(&param);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 设置扫描参数失败: 0x%x\r\n", __FUNCTION__, ret);
        return;
    }
    
    ret = sle_start_seek();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 开始扫描失败: 0x%x\r\n", __FUNCTION__, ret);
        return;
    }
    
    g_client_state = CLIENT_STATE_SCANNING;
    printf("[%s] 开始扫描健康监测设备...\r\n", __FUNCTION__);
}


static void sle_client_sle_enable_cbk(errcode_t status)
{
    printf("[%s] SLE使能状态: 0x%x\r\n", __FUNCTION__, status);
    if (status == ERRCODE_SLE_SUCCESS) {
        printf("SLE协议栈使能成功，开始扫描设备\r\n");
        sle_client_start_scan();
    } else {
        printf("SLE协议栈使能失败\r\n");
    }
}


static void sle_client_seek_enable_cbk(errcode_t status)
{
    if (status != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 扫描使能失败: 0x%x\r\n", __FUNCTION__, status);
        g_client_state = CLIENT_STATE_INIT;
    } else {
        printf("[%s] 扫描使能成功\r\n", __FUNCTION__);
        g_client_state = CLIENT_STATE_SCANNING;
    }
}


static void sle_client_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data == NULL) {
        printf("[%s] 扫描结果数据为空\r\n", __FUNCTION__);
        return;
    }
    
    printf("[%s] 扫描到设备，数据长度: %d\r\n", __FUNCTION__, seek_result_data->data_length);
    printf("扫描数据: ");
    for (uint8_t i = 0; i < seek_result_data->data_length && i < 20; i++) { 
        printf("0x%02X ", seek_result_data->data[i]);
    }
    if (seek_result_data->data_length > 20) {
        printf("...");
    }
    printf("\r\n");
    
    
    char dev_name[32] = {0};
    bool name_found = false;
    
    
    for (uint8_t i = 0; i < seek_result_data->data_length - 1;) {
        uint8_t len = seek_result_data->data[i];
        if (len == 0 || i + len + 1 > seek_result_data->data_length) {
            break;
        }
        uint8_t type = seek_result_data->data[i + 1];
        
        
        if (type == 0x09 && len > 1 && len <= 31) {
            memcpy_s(dev_name, sizeof(dev_name) - 1, &seek_result_data->data[i + 2], len - 1);
            name_found = true;
            break;
        }
        i += (len + 1);
    }
    
    if (name_found) {
        printf("设备名称: %s\r\n", dev_name);
    }
    
    
    if ((name_found && strcmp(dev_name, SLE_SERVER_NAME) == 0) ||
        (!name_found && strstr((const char *)seek_result_data->data, SLE_SERVER_NAME) != NULL)) {
        printf("发现目标健康监测设备: %s\r\n", SLE_SERVER_NAME);
        
        
        memcpy_s(&g_sle_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
        
        printf("目标设备地址: %02x:**:**:**:%02x:%02x\r\n", 
               g_sle_remote_addr.addr[0], g_sle_remote_addr.addr[4], g_sle_remote_addr.addr[5]);
        
        
        sle_stop_seek();
    }
}


static void sle_client_seek_disable_cbk(errcode_t status)
{
    if (status != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 停止扫描失败: 0x%x\r\n", __FUNCTION__, status);
    } else {
        printf("[%s] 扫描已停止，准备连接设备\r\n", __FUNCTION__);
        g_client_state = CLIENT_STATE_CONNECTING;
        
        
        sle_remove_paired_remote_device(&g_sle_remote_addr);
        
        
        errcode_t ret = sle_connect_remote_device(&g_sle_remote_addr);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("[%s] 连接设备失败: 0x%x\r\n", __FUNCTION__, ret);
            g_client_state = CLIENT_STATE_INIT;
            
            
            osDelay(1000);
            sle_client_start_scan();
        } else {
            printf("[%s] 正在连接设备...\r\n", __FUNCTION__);
        }
    }
}


static void sle_client_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr, 
                                                 sle_acb_state_t conn_state, sle_pair_state_t pair_state, 
                                                 sle_disc_reason_t disc_reason)
{
    printf("[%s] 连接ID: %d, 连接状态: 0x%x, 配对状态: 0x%x, 断开原因: 0x%x\r\n", 
           __FUNCTION__, conn_id, conn_state, pair_state, disc_reason);
    
    printf("[%s] 设备地址: %02x:**:**:**:%02x:%02x\r\n", __FUNCTION__, 
           addr->addr[0], addr->addr[4], addr->addr[5]);
    
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        
        g_sle_conn_id = conn_id;
        g_is_connected = true;
        g_client_state = CLIENT_STATE_CONNECTED;
        
        
        memcpy_s(&g_sle_remote_addr, sizeof(sle_addr_t), addr, sizeof(sle_addr_t));
        
        printf("设备连接成功！\r\n");
        
        
        sle_set_data_len(conn_id, DEFAULT_PAYLOAD_SIZE);
        
        
        printf("开始交换MTU信息...\r\n");
        
        
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        
        errcode_t ret = ssapc_exchange_info_req(g_client_id, conn_id, &info);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("[%s] MTU交换请求失败: 0x%x\r\n", __FUNCTION__, ret);
        } else {
            printf("[%s] MTU交换请求成功发送\r\n", __FUNCTION__);
        }
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        
        printf("[%s] 设备已断开连接，断开原因: 0x%x\r\n", __FUNCTION__, disc_reason);
        
        
        g_sle_conn_id = 0;
        g_is_connected = false;
        g_client_state = CLIENT_STATE_INIT;
        g_health_char_handle = 0;
        
        
        printf("准备重新扫描...\r\n");
        
        
        osDelay(1000);
        sle_client_start_scan();
    }
}


static void sle_client_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    printf("[%s] 连接ID: %d, 配对状态: 0x%x\r\n", __FUNCTION__, conn_id, status);
    printf("[%s] 设备地址: %02x:**:**:**:%02x:%02x\r\n", 
           __FUNCTION__, addr->addr[0], addr->addr[4], addr->addr[5]);
    
    if (status == ERRCODE_SLE_SUCCESS) {
        printf("配对成功！开始交换MTU信息...\r\n");
        
        
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        
        errcode_t ret = ssapc_exchange_info_req(g_client_id, g_sle_conn_id, &info);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("[%s] MTU交换请求失败: 0x%x\r\n", __FUNCTION__, ret);
        }
    } else {
        printf("配对失败: 0x%x\r\n", status);
    }
}


static void sle_client_exchange_info_cbk(uint8_t client_id, uint16_t conn_id, 
                                         ssap_exchange_info_t *param, errcode_t status)
{
    printf("[%s] 客户端ID: %d, 连接ID: %d, 状态: 0x%x\r\n", __FUNCTION__, client_id, conn_id, status);
    printf("[%s] MTU大小: %d, 版本: %d\r\n", __FUNCTION__, param->mtu_size, param->version);
    
    if (status == ERRCODE_SLE_SUCCESS) {
        printf("MTU交换成功！开始发现服务...\r\n");
        g_client_state = CLIENT_STATE_MTU_EXCHANGED;
        
        
        osDelay(100);
        
        
        ssapc_find_structure_param_t find_param = {0};
        find_param.type = SSAP_FIND_TYPE_PROPERTY;
        find_param.start_hdl = 1;
        find_param.end_hdl = 0xFFFF;
        
        errcode_t ret = ssapc_find_structure(g_client_id, conn_id, &find_param);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("[%s] 发现服务失败: 0x%x\r\n", __FUNCTION__, ret);
            
            
            for (int i = 0; i < 3; i++) {
                osDelay(500);
                printf("重试发现服务 %d/3...\r\n", i + 1);
                ret = ssapc_find_structure(g_client_id, conn_id, &find_param);
                if (ret == ERRCODE_SLE_SUCCESS) {
                    printf("发现服务请求成功发送\r\n");
                    break;
                } else {
                    printf("发现服务请求失败: 0x%x\r\n", ret);
                }
            }
        } else {
            printf("发现服务请求成功发送\r\n");
        }
    } else {
        printf("MTU交换失败: 0x%x，重试...\r\n", status);
        
        
        osDelay(500);
        
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        
        errcode_t ret = ssapc_exchange_info_req(g_client_id, conn_id, &info);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("MTU交换重试失败: 0x%x\r\n", ret);
        } else {
            printf("MTU交换重试请求已发送\r\n");
        }
    }
}


static void sle_client_find_structure_cbk(uint8_t client_id, uint16_t conn_id, 
                                          ssapc_find_service_result_t *service, errcode_t status)
{
    printf("[%s] 客户端ID: %d, 连接ID: %d, 状态: 0x%x\r\n", __FUNCTION__, client_id, conn_id, status);
    printf("[%s] 发现服务 - 起始句柄: 0x%02x, 结束句柄: 0x%02x, UUID长度: %d\r\n", 
           __FUNCTION__, service->start_hdl, service->end_hdl, service->uuid.len);
    
    
    g_sle_find_service_result.start_hdl = service->start_hdl;
    g_sle_find_service_result.end_hdl = service->end_hdl;
    memcpy_s(&g_sle_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
}


static void sle_client_find_property_cbk(uint8_t client_id, uint16_t conn_id, 
                                         ssapc_find_property_result_t *property, errcode_t status)
{
    if (status != ERRCODE_SLE_SUCCESS || property == NULL) {
        printf("[%s] 客户端ID: %d, 连接ID: %d, 状态: 0x%x, 属性查找失败\r\n", 
               __FUNCTION__, client_id, conn_id, status);
        return;
    }
    
    printf("[%s] 客户端ID: %d, 连接ID: %d, 操作指示: %d, 状态: 0x%x, 句柄: %d\r\n", 
           __FUNCTION__, client_id, conn_id, property->operate_indication, status, property->handle);
    
    
    if (property->handle == 2) {
        printf("[%s] 发现健康数据特征，句柄: 0x%02X\r\n", __FUNCTION__, property->handle);
        
        
        g_health_char_handle = property->handle;
        
        
        g_client_state = CLIENT_STATE_SUBSCRIBED;
        printf("[%s] 发现特征成功，已准备好接收服务器通知\r\n", __FUNCTION__);
    }
}


static void sle_client_find_structure_cmp_cbk(uint8_t client_id, uint16_t conn_id, 
                                              ssapc_find_structure_result_t *structure_result, errcode_t status)
{
    printf("[%s] 客户端ID: %d, 连接ID: %d, 状态: 0x%x\r\n", __FUNCTION__, client_id, conn_id, status);
    
    if (status != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 服务发现完成但有错误\r\n", __FUNCTION__);
        return;
    }
    
    
    if (structure_result != NULL) {
        printf("[%s] 结构类型: %d\r\n", __FUNCTION__, structure_result->type);
    }
    
    printf("[%s] 服务发现完成\r\n", __FUNCTION__);
    
    
    g_client_state = CLIENT_STATE_SERVICE_DISCOVERED;
    
    
    if (g_health_char_handle > 0) {
        g_client_state = CLIENT_STATE_SUBSCRIBED;
        printf("[%s] 特征已找到(句柄:0x%02X)，设置为订阅状态\r\n", 
               __FUNCTION__, g_health_char_handle);
    } else {
        printf("[%s] 警告: 未找到健康数据特征，可能无法接收通知\r\n", __FUNCTION__);
    }
}


static void sle_client_notification_cbk(uint8_t client_id, uint16_t conn_id, 
                                        ssapc_handle_value_t *data, errcode_t status)
{
    
    printf("[%s] client_id:%d, conn_id:%d, status:0x%x\r\n", 
           __FUNCTION__, client_id, conn_id, status);
    
    if (status != ERRCODE_SLE_SUCCESS || data == NULL) {
        printf("[%s] 通知回调出错或数据为NULL\r\n", __FUNCTION__);
        return;
    }
    
    printf("[%s] 收到通知数据: handle:0x%02x, 数据长度:%d\r\n", 
           __FUNCTION__, data->handle, data->data_len);
    
    
    printf("[%s] 原始数据: ", __FUNCTION__);
    for (uint16_t i = 0; i < data->data_len && i < 20; i++) {
        printf("0x%02X ", data->data[i]);
    }
    printf("\r\n");
    
    
    if (data->data_len >= 7 && data->data[0] == 0x55 && data->data[1] == 0x01) {
        bool is_valid_packet = false;
        
        
        if (data->data_len == 7 && data->data[6] == 0xAA) {
            printf("[%s] 收到7字节标准健康数据包\r\n", __FUNCTION__);
            is_valid_packet = true;
            
            
            health_data_t health_data = {0};
            health_data.header = data->data[0];      
            health_data.data_type = data->data[1];   
            health_data.heart_rate = data->data[2];  
            health_data.spo2 = data->data[3];        
            health_data.systolic = data->data[4];    
            health_data.diastolic = data->data[5];   
            health_data.footer = data->data[6];      
            
            printf("[%s] 标准包数据: 心率=%d bpm, 血氧=%d%%, 血压=%d/%d mmHg\r\n",
                   __FUNCTION__, health_data.heart_rate, health_data.spo2,
                   health_data.systolic, health_data.diastolic);
            
            
            memcpy_s(&g_latest_health_data, sizeof(health_data_t), &health_data, sizeof(health_data_t));
            health_data_update_callback(&health_data);
        }
        
        else if (data->data_len == 25 && data->data[24] == 0xAA) {
            printf("[%s] 收到25字节扩展健康数据包（包含IMU数据）\r\n", __FUNCTION__);
            is_valid_packet = true;
            
            
            extended_health_data_t ext_health_data = {0};
            ext_health_data.header = data->data[0];      
            ext_health_data.data_type = data->data[1];   
            ext_health_data.heart_rate = data->data[2];  
            ext_health_data.spo2 = data->data[3];        
            ext_health_data.systolic = data->data[4];    
            ext_health_data.diastolic = data->data[5];   
            
            
            ext_health_data.imu_data.acc_x = ((data->data[7] << 8) | data->data[6]);    
            ext_health_data.imu_data.acc_y = ((data->data[9] << 8) | data->data[8]);    
            ext_health_data.imu_data.acc_z = ((data->data[11] << 8) | data->data[10]);  
            ext_health_data.imu_data.gyro_x = ((data->data[13] << 8) | data->data[12]); 
            ext_health_data.imu_data.gyro_y = ((data->data[15] << 8) | data->data[14]); 
            ext_health_data.imu_data.gyro_z = ((data->data[17] << 8) | data->data[16]); 
            ext_health_data.imu_data.svm = ((data->data[19] << 8) | data->data[18]);   
            ext_health_data.imu_data.omega = ((data->data[21] << 8) | data->data[20]); 
            ext_health_data.imu_data.fall_state = data->data[22];   
            ext_health_data.footer = data->data[24];       
            ext_health_data.has_imu_data = true;           
            
            printf("[%s] 扩展包数据: 心率=%d bpm, 血氧=%d%%, 血压=%d/%d mmHg\r\n",
                   __FUNCTION__, ext_health_data.heart_rate, ext_health_data.spo2,
                   ext_health_data.systolic, ext_health_data.diastolic);
            printf("[%s] IMU数据: 加速度(mg)=(%d,%d,%d), 陀螺仪(0.1°/s)=(%d,%d,%d)\r\n",
                   __FUNCTION__, ext_health_data.imu_data.acc_x, ext_health_data.imu_data.acc_y, ext_health_data.imu_data.acc_z,
                   ext_health_data.imu_data.gyro_x, ext_health_data.imu_data.gyro_y, ext_health_data.imu_data.gyro_z);
            printf("[%s] 跌倒数据: SVM=%d mg, 角速度幅值=%d (0.1°/s), 状态=%d\r\n",
                   __FUNCTION__, ext_health_data.imu_data.svm, ext_health_data.imu_data.omega,
                   ext_health_data.imu_data.fall_state);
            
            
            memcpy_s(&g_latest_extended_health_data, sizeof(extended_health_data_t), &ext_health_data, sizeof(extended_health_data_t));
            
            
            g_latest_health_data.header = ext_health_data.header;
            g_latest_health_data.data_type = ext_health_data.data_type;
            g_latest_health_data.heart_rate = ext_health_data.heart_rate;
            g_latest_health_data.spo2 = ext_health_data.spo2;
            g_latest_health_data.systolic = ext_health_data.systolic;
            g_latest_health_data.diastolic = ext_health_data.diastolic;
            g_latest_health_data.footer = ext_health_data.footer;
            g_latest_health_data.fall_status = (fall_detection_state_t)g_latest_extended_health_data.imu_data.fall_state;
            health_data_update_callback(&g_latest_health_data);
        } else {
            printf("[%s] 数据包长度不匹配: %d字节，期望7或25字节\r\n", __FUNCTION__, data->data_len);
        }
        
        if (is_valid_packet) {
            
            g_last_data_time = osKernelGetTickCount();
        }
    } else {
        printf("[%s] 数据格式无效，头部验证失败\r\n", __FUNCTION__);
        
        
        printf("[%s] 原始数据内容: ", __FUNCTION__);
        for (uint16_t i = 0; i < data->data_len; i++) {
            printf("[%d]=0x%02X ", i, data->data[i]);
        }
        printf("\r\n");
    }
}


static void sle_client_indication_cbk(uint8_t client_id, uint16_t conn_id, 
                                      ssapc_handle_value_t *data, errcode_t status)
{
    printf("[%s] 客户端ID: %d, 连接ID: %d, 状态: 0x%x\r\n", __FUNCTION__, client_id, conn_id, status);
    
    if (status == ERRCODE_SLE_SUCCESS && data != NULL) {
        printf("收到健康数据指示，句柄: 0x%02X, 长度: %d\r\n", data->handle, data->data_len);
        
        
        if (data->handle != g_health_char_handle) {
            printf("[%s] 警告: 指示句柄 (0x%02X) 与预期健康数据特征句柄 (0x%02X) 不匹配\r\n", 
                   __FUNCTION__, data->handle, g_health_char_handle);
        }
        
        if (data->data_len > 0) {
            printf("原始数据: ");
            for (uint16_t i = 0; i < data->data_len; i++) {
                printf("0x%02X ", data->data[i]);
            }
            printf("\r\n");
            
            
            sle_client_parse_health_data(data->data, data->data_len);
            
            
            
            printf("[%s] 收到指示数据，处理完成\r\n", __FUNCTION__);
        } else {
            printf("[%s] 警告: 收到空数据包\r\n", __FUNCTION__);
        }
    } else if (status != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 错误: 指示接收失败，错误码: 0x%x\r\n", __FUNCTION__, status);
    } else {
        printf("[%s] 错误: 收到空的指示\r\n", __FUNCTION__);
    }
}


static void sle_client_parse_health_data(uint8_t *data, uint16_t length)
{
    if (data == NULL || length < 3) {
        printf("[%s] 数据无效或长度过短\r\n", __FUNCTION__);
        return;
    }
    
    
    printf("[%s] 开始解析健康数据，长度: %d\r\n", __FUNCTION__, length);
    printf("原始数据: ");
    for (uint16_t i = 0; i < length && i < 20; i++) {
        printf("0x%02X ", data[i]);
    }
    printf("\r\n");
    
    
    if (length >= 7 && data[0] == 0x55 && data[1] == HEALTH_DATA) {
        bool data_valid = true;
        
        
        if (length == 7 && data[6] == 0xAA) {
            printf("[%s] 检测到7字节标准健康数据包\r\n", __FUNCTION__);
            
            
            g_latest_health_data.header = data[0];           
            g_latest_health_data.data_type = data[1];        
            g_latest_health_data.heart_rate = data[2];       
            g_latest_health_data.spo2 = data[3];             
            g_latest_health_data.systolic = data[4];         
            g_latest_health_data.diastolic = data[5];        
            g_latest_health_data.footer = data[6];           
            
            printf("[%s] 标准包解析结果: 心率=%d, 血氧=%d%%, 血压=%d/%d\r\n",
                   __FUNCTION__, 
                   g_latest_health_data.heart_rate,
                   g_latest_health_data.spo2,
                   g_latest_health_data.systolic,
                   g_latest_health_data.diastolic);
        }
        
        else if (length == 25 && data[24] == 0xAA) {
            printf("[%s] 检测到25字节扩展健康数据包（包含IMU数据）\r\n", __FUNCTION__);
            
            
            g_latest_extended_health_data.header = data[0];
            g_latest_extended_health_data.data_type = data[1];
            g_latest_extended_health_data.heart_rate = data[2];
            g_latest_extended_health_data.spo2 = data[3];
            g_latest_extended_health_data.systolic = data[4];
            g_latest_extended_health_data.diastolic = data[5];
            
            
            g_latest_extended_health_data.imu_data.acc_x = ((data[7] << 8) | data[6]);    
            g_latest_extended_health_data.imu_data.acc_y = ((data[9] << 8) | data[8]);    
            g_latest_extended_health_data.imu_data.acc_z = ((data[11] << 8) | data[10]);  
            g_latest_extended_health_data.imu_data.gyro_x = ((data[13] << 8) | data[12]); 
            g_latest_extended_health_data.imu_data.gyro_y = ((data[15] << 8) | data[14]); 
            g_latest_extended_health_data.imu_data.gyro_z = ((data[17] << 8) | data[16]); 
            g_latest_extended_health_data.imu_data.svm = ((data[19] << 8) | data[18]);   
            g_latest_extended_health_data.imu_data.omega = ((data[21] << 8) | data[20]); 
            g_latest_extended_health_data.imu_data.fall_state = data[22];   
            g_latest_extended_health_data.footer = data[24];       
            g_latest_extended_health_data.has_imu_data = true;           
            
            
            g_latest_health_data.header = g_latest_extended_health_data.header;
            g_latest_health_data.data_type = g_latest_extended_health_data.data_type;
            g_latest_health_data.heart_rate = g_latest_extended_health_data.heart_rate;
            g_latest_health_data.spo2 = g_latest_extended_health_data.spo2;
            g_latest_health_data.systolic = g_latest_extended_health_data.systolic;
            g_latest_health_data.diastolic = g_latest_extended_health_data.diastolic;
            g_latest_health_data.footer = g_latest_extended_health_data.footer;
             g_latest_health_data.fall_status = (fall_detection_state_t)g_latest_extended_health_data.imu_data.fall_state;
            printf("[%s] 扩展包解析结果: 心率=%d, 血氧=%d%%, 血压=%d/%d\r\n",
                   __FUNCTION__, 
                   g_latest_health_data.heart_rate,
                   g_latest_health_data.spo2,
                   g_latest_health_data.systolic,
                   g_latest_health_data.diastolic);
            printf("[%s] IMU数据解析: 加速度(mg)=(%d,%d,%d), 陀螺仪(0.1°/s)=(%d,%d,%d)\r\n",
                   __FUNCTION__,
                   g_latest_extended_health_data.imu_data.acc_x,
                   g_latest_extended_health_data.imu_data.acc_y,
                   g_latest_extended_health_data.imu_data.acc_z,
                   g_latest_extended_health_data.imu_data.gyro_x,
                   g_latest_extended_health_data.imu_data.gyro_y,
                   g_latest_extended_health_data.imu_data.gyro_z);
            printf("[%s] 跌倒检测解析: SVM=%d mg, 角速度幅值=%d (0.1°/s), 状态=%d\r\n",
                   __FUNCTION__,
                   g_latest_extended_health_data.imu_data.svm,
                   g_latest_extended_health_data.imu_data.omega,
                   g_latest_extended_health_data.imu_data.fall_state);
        } else {
            printf("[%s] 数据包格式错误，长度=%d, 头部=0x%02X, 尾部=0x%02X, 类型=0x%02X\r\n", 
                   __FUNCTION__, length, data[0], data[length-1], data[1]);
            data_valid = false;
        }
        
        if (data_valid) {
            
            if (g_latest_health_data.heart_rate == 0 || g_latest_health_data.heart_rate > 220) {
                printf("[%s] 警告: 心率值异常 (%d bpm)\r\n", __FUNCTION__, g_latest_health_data.heart_rate);
                data_valid = false;
            }
            
            if (g_latest_health_data.spo2 == 0 || g_latest_health_data.spo2 > 100) {
                printf("[%s] 警告: 血氧值异常 (%d%%)\r\n", __FUNCTION__, g_latest_health_data.spo2);
                data_valid = false;
            }
            
            if ((g_latest_health_data.systolic == 0 && g_latest_health_data.diastolic == 0) ||
                g_latest_health_data.systolic > 250 || g_latest_health_data.diastolic > 150 ||
                g_latest_health_data.systolic <= g_latest_health_data.diastolic) {
                printf("[%s] 警告: 血压值异常 (%d/%d mmHg)\r\n", 
                       __FUNCTION__, g_latest_health_data.systolic, g_latest_health_data.diastolic);
                data_valid = false;
            }
            
            
            health_data_update_callback(&g_latest_health_data);
            
            
            if (g_latest_extended_health_data.has_imu_data) {
                ai_system_process_extended_data(&g_latest_extended_health_data);
            }
            
            if (data_valid) {
                printf("[%s] 健康数据有效，已更新显示\r\n", __FUNCTION__);
            } else {
                printf("[%s] 健康数据存在异常值，但已尝试更新显示\r\n", __FUNCTION__);
            }
            
            return;
        }
    } else {
        printf("[%s] 数据包基本格式错误，头部=0x%02X, 类型=0x%02X\r\n", 
               __FUNCTION__, (length > 0) ? data[0] : 0, (length > 1) ? data[1] : 0);
    }
    
    
    printf("[%s] 无法识别完整数据包，尝试按单个值解析\r\n", __FUNCTION__);
    
    
    for (uint16_t i = 0; i < length; i++) {
        uint8_t value = data[i];
        
        
        if (value > 0 && value <= 220) {
            
            if (value >= 40) {
                g_latest_health_data.heart_rate = value;
                printf("[%s] 可能的心率值: %d bpm\r\n", __FUNCTION__, value);
            }
            
            
            if (value >= 90 && value <= 100) {
                g_latest_health_data.spo2 = value;
                printf("[%s] 可能的血氧值: %d%%\r\n", __FUNCTION__, value);
            }
            
            
            if (value >= 60 && value <= 90) {
                g_latest_health_data.diastolic = value;
                printf("[%s] 可能的舒张压: %d mmHg\r\n", __FUNCTION__, value);
            }
            
            
            if (value >= 90 && value <= 180) {
                g_latest_health_data.systolic = value;
                printf("[%s] 可能的收缩压: %d mmHg\r\n", __FUNCTION__, value);
            }
        } else {
            printf("[%s] 跳过无效值: 0x%02X\r\n", __FUNCTION__, value);
        }
    }
    
    
    if (g_latest_health_data.heart_rate > 0 || g_latest_health_data.spo2 > 0 || 
        g_latest_health_data.systolic > 0 || g_latest_health_data.diastolic > 0) {
        printf("[%s] 发现部分有效数据，尝试更新显示\r\n", __FUNCTION__);
        health_data_update_callback(&g_latest_health_data);
    } else {
        printf("[%s] 未发现任何有效健康数据\r\n", __FUNCTION__);
    }
}


static void sle_client_seek_cbk_register(void)
{
    g_sle_seek_cbk.sle_enable_cb = sle_client_sle_enable_cbk;
    g_sle_seek_cbk.seek_enable_cb = sle_client_seek_enable_cbk;
    g_sle_seek_cbk.seek_result_cb = sle_client_seek_result_info_cbk;
    g_sle_seek_cbk.seek_disable_cb = sle_client_seek_disable_cbk;
    
    errcode_t ret = sle_announce_seek_register_callbacks(&g_sle_seek_cbk);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 注册扫描回调失败: 0x%x\r\n", __FUNCTION__, ret);
    } else {
        printf("[%s] 注册扫描回调成功\r\n", __FUNCTION__);
    }
}


static void sle_client_connect_cbk_register(void)
{
    g_sle_connect_cbk.connect_state_changed_cb = sle_client_connect_state_changed_cbk;
    g_sle_connect_cbk.pair_complete_cb = sle_client_pair_complete_cbk;
    
    errcode_t ret = sle_connection_register_callbacks(&g_sle_connect_cbk);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 注册连接回调失败: 0x%x\r\n", __FUNCTION__, ret);
    } else {
        printf("[%s] 注册连接回调成功\r\n", __FUNCTION__);
    }
}


static void sle_client_ssapc_cbk_register(void)
{
    g_sle_ssapc_cbk.exchange_info_cb = sle_client_exchange_info_cbk;
    g_sle_ssapc_cbk.find_structure_cb = sle_client_find_structure_cbk;
    g_sle_ssapc_cbk.ssapc_find_property_cbk = sle_client_find_property_cbk;
    g_sle_ssapc_cbk.find_structure_cmp_cb = sle_client_find_structure_cmp_cbk;
    g_sle_ssapc_cbk.notification_cb = sle_client_notification_cbk;
    g_sle_ssapc_cbk.indication_cb = sle_client_indication_cbk;
    
    errcode_t ret = ssapc_register_callbacks(&g_sle_ssapc_cbk);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 注册SSAPC回调失败: 0x%x\r\n", __FUNCTION__, ret);
    } else {
        printf("[%s] 注册SSAPC回调成功\r\n", __FUNCTION__);
    }
}


errcode_t sle_client_init(void)
{
    printf("[%s] 开始初始化星闪客户端...\r\n", __FUNCTION__);
    
    
    sle_client_seek_cbk_register();
    sle_client_connect_cbk_register();
    sle_client_ssapc_cbk_register();
    
    
    errcode_t ret = enable_sle();
    if (ret != ERRCODE_SUCC) {
        printf("[%s] SLE使能失败: 0x%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    
    printf("[%s] 星闪客户端初始化完成\r\n", __FUNCTION__);
    return ERRCODE_SUCC;
}


bool sle_client_is_connected(void)
{
    return g_is_connected;
}


uint16_t sle_client_get_conn_id(void)
{
    return g_sle_conn_id;
}