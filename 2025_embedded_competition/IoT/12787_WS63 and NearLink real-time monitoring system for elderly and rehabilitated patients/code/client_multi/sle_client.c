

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


#define SLE_MTU_SIZE_DEFAULT 512
#define SLE_SEEK_INTERVAL_DEFAULT 100
#define SLE_SEEK_WINDOW_DEFAULT 100
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16
#define DEFAULT_PAYLOAD_SIZE (SLE_MTU_SIZE_DEFAULT - 12)


#define HEALTH_DATA 0x01
#define UWB_DATA 0x02


#define SLE_HEALTH_SERVER_NAME "health_sl"

#define SLE_VEST_SERVER_NAME "vest_uwb_server"

#define SLE_UWB_SERVER_NAME "uwb_server_3"


#define SLE_UUID_HEALTH_SERVICE 0xABCD
#define SLE_UUID_VEST_SERVICE 0xABCE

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


static sle_announce_seek_callbacks_t g_sle_seek_cbk = {0};
static sle_connection_callbacks_t g_sle_connect_cbk = {0};
static ssapc_callbacks_t g_sle_ssapc_cbk = {0};
static uint8_t g_client_id = 0;
static sle_client_state_t g_client_state = CLIENT_STATE_INIT;


static connection_info_t g_connections[MAX_SLE_CONNECTIONS] = {0};
static uint8_t g_connected_count = 0;
static uint32_t g_total_data_received = 0;
static sle_addr_t g_target_addr = {0}; 
static device_type_t g_target_device_type = DEVICE_TYPE_UNKNOWN; 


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
static void sle_client_parse_health_data(uint8_t device_id, uint8_t *data, uint16_t length);
static uint8_t sle_client_find_free_device_slot(void);
static uint8_t sle_client_find_device_by_conn_id(uint16_t conn_id);
static device_type_t sle_client_detect_device_type(const char *device_name);
static void sle_client_init_connection_info(uint8_t device_id);


static void sle_client_start_scan(void)
{
    printf("[多连接客户端] 开始扫描设备...\r\n");
    
    
    sle_seek_param_t param = {0};
    param.own_addr_type = 0;              
    param.filter_duplicates = 0;          
    param.seek_filter_policy = 0;         
    param.seek_phys = 1;                  
    param.seek_type[0] = 1;              
    param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;  
    param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;      
    
    printf("[多连接客户端] 配置扫描参数: 间隔=%d, 窗口=%d\r\n", 
           param.seek_interval[0], param.seek_window[0]);
    
    errcode_t ret = sle_set_seek_param(&param);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 设置扫描参数失败: 0x%x\r\n", ret);
        
        
        osDelay(2000);
        if (g_connected_count < MAX_SLE_CONNECTIONS) {
            printf("[多连接客户端] 重试设置扫描参数...\r\n");
            sle_client_start_scan();
        }
        return;
    }
    
    ret = sle_start_seek();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 开始扫描失败: 0x%x\r\n", ret);
        
        
        osDelay(2000);
        if (g_connected_count < MAX_SLE_CONNECTIONS) {
            printf("[多连接客户端] 重试扫描...\r\n");
            sle_start_seek();
        }
    } else {
        printf("[多连接客户端] 扫描启动成功\r\n");
        g_client_state = CLIENT_STATE_SCANNING;
    }
}


static void sle_client_sle_enable_cbk(errcode_t status)
{
    printf("[多连接客户端] SLE使能状态: 0x%x\r\n", status);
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
        printf("[多连接客户端] 扫描使能失败: 0x%x\r\n", status);
        g_client_state = CLIENT_STATE_INIT;
    } else {
        printf("[多连接客户端] 扫描使能成功\r\n");
        g_client_state = CLIENT_STATE_SCANNING;
    }
}


static void sle_client_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data == NULL) {
        return;
    }
    
    printf("[多连接客户端] 扫描到设备，数据长度: %d\r\n", seek_result_data->data_length);
    
    
    printf("[多连接客户端] 原始广播数据: ");
    for (uint8_t i = 0; i < seek_result_data->data_length && i < 32; i++) {
        printf("0x%02X ", seek_result_data->data[i]);
    }
    printf("\r\n");
    
    
    char dev_name[32] = {0};
    bool name_found = false;
    
    
    for (uint8_t i = 0; i < seek_result_data->data_length - 1;) {
        uint8_t len = seek_result_data->data[i];
        if (len == 0 || i + len + 1 > seek_result_data->data_length) {
            i++;  
            continue;
        }
        uint8_t type = seek_result_data->data[i + 1];
        
        
        if ((type == 0x08 || type == 0x09) && len > 1 && len <= 31) {
            uint8_t name_len = len - 1;
            if (name_len < sizeof(dev_name)) {
                memcpy_s(dev_name, sizeof(dev_name) - 1, &seek_result_data->data[i + 2], name_len);
                dev_name[name_len] = '\0';  
                name_found = true;
                printf("[多连接客户端] 从AD结构解析到设备名称: %s\r\n", dev_name);
                break;
            }
        }
        i += (len + 1);
    }
    
    
    if (!name_found) {
        
        char data_str[256] = {0};
        uint16_t str_len = 0;
        for (uint16_t i = 0; i < seek_result_data->data_length && i < 255; i++) {
            if (seek_result_data->data[i] >= 0x20 && seek_result_data->data[i] <= 0x7E) {  
                data_str[str_len++] = seek_result_data->data[i];
            }
        }
        data_str[str_len] = '\0';
        
        if (strstr(data_str, SLE_HEALTH_SERVER_NAME) != NULL) {
            strcpy_s(dev_name, sizeof(dev_name), SLE_HEALTH_SERVER_NAME);
            name_found = true;
        } else if (strstr(data_str, SLE_VEST_SERVER_NAME) != NULL) {
            strcpy_s(dev_name, sizeof(dev_name), SLE_VEST_SERVER_NAME);
            name_found = true;
        } else if (strstr(data_str, SLE_UWB_SERVER_NAME) != NULL) {
            strcpy_s(dev_name, sizeof(dev_name), SLE_UWB_SERVER_NAME);
            name_found = true;
        }
    }
    
    if (name_found) {
        printf("设备名称: %s\r\n", dev_name);
        
        
        if (g_connected_count < MAX_SLE_CONNECTIONS) {
            device_type_t device_type = sle_client_detect_device_type(dev_name);
            
            if (device_type == DEVICE_TYPE_HEALTH_SERVER || device_type == DEVICE_TYPE_VEST_SERVER || device_type == DEVICE_TYPE_UWB_SERVER) {
                if (device_type == DEVICE_TYPE_HEALTH_SERVER) {
                    printf("发现目标健康服务端: %s\r\n", dev_name);
                } else if (device_type == DEVICE_TYPE_VEST_SERVER) {
                    printf("发现目标背心服务端: %s\r\n", dev_name);
                } else if (device_type == DEVICE_TYPE_UWB_SERVER) {
                    printf("发现目标UWB服务端: %s\r\n", dev_name);
                }
                
                
                memcpy_s(&g_target_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
                g_target_device_type = device_type; 
                
                printf("目标设备地址: %02x:**:**:**:%02x:%02x, 类型: %d\r\n", 
                       seek_result_data->addr.addr[0], 
                       seek_result_data->addr.addr[4], 
                       seek_result_data->addr.addr[5],
                       device_type);
                
                
                sle_stop_seek();
                return;
            }
        } else {
            printf("发现目标设备但连接槽位已满: %s\r\n", dev_name);
        }
    } else {
        
        printf("未解析到设备名称，原始数据: ");
        for (uint8_t i = 0; i < seek_result_data->data_length && i < 32; i++) {
            printf("0x%02X ", seek_result_data->data[i]);
        }
        printf("\r\n");
    }
}


static void sle_client_seek_disable_cbk(errcode_t status)
{
    printf("[多连接客户端] 扫描关闭，状态: 0x%x\r\n", status);
    
    if (status != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 扫描关闭失败: 0x%x\r\n", status);
        
        
        if (g_connected_count < MAX_SLE_CONNECTIONS) {
            osDelay(2000);
            sle_client_start_scan();
        }
        return;
    }
    
    
    bool has_target = false;
    for (int i = 0; i < 6; i++) {
        if (g_target_addr.addr[i] != 0) {
            has_target = true;
            break;
        }
    }
    
    if (has_target && g_connected_count < MAX_SLE_CONNECTIONS) {
        printf("[多连接客户端] 开始连接目标设备...\r\n");
        
        
        osDelay(200);
        
        
        errcode_t ret = sle_connect_remote_device(&g_target_addr);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("[多连接客户端] 连接设备失败: 0x%x\r\n", ret);
            
            
            memset_s(&g_target_addr, sizeof(sle_addr_t), 0, sizeof(sle_addr_t));
            g_target_device_type = DEVICE_TYPE_UNKNOWN;
            
            
            if (g_connected_count < MAX_SLE_CONNECTIONS) {
                osDelay(2000);
                sle_client_start_scan();
            }
        } else {
            printf("[多连接客户端] 连接请求发送成功\r\n");
        }
    } else {
        
        if (g_connected_count < MAX_SLE_CONNECTIONS) {
            printf("[多连接客户端] 继续扫描寻找设备...\r\n");
            osDelay(1000);
            sle_client_start_scan();
        } else {
            printf("[多连接客户端] 已达到最大连接数，停止扫描\r\n");
        }
    }
}


static void sle_client_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr,
                                                sle_acb_state_t conn_state, sle_pair_state_t pair_state,
                                                sle_disc_reason_t disc_reason)
{
    unused(pair_state);
    printf("[多连接客户端] 连接状态变化: conn_id=0x%x, state=%d, disc_reason=0x%x\r\n", 
           conn_id, conn_state, disc_reason);
    
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        
        uint8_t device_id = sle_client_find_free_device_slot();
        if (device_id != INVALID_DEVICE_ID) {
            connection_info_t *conn = &g_connections[device_id];
            conn->conn_id = conn_id;
            conn->state = CONN_STATE_CONNECTED;
            
            
            memcpy_s(conn->device_addr, sizeof(conn->device_addr), 
                     addr->addr, sizeof(addr->addr));
            
            
            device_type_t detected_type = DEVICE_TYPE_UNKNOWN;
            
            
            if (memcmp(addr->addr, g_target_addr.addr, 6) == 0) {
                
                detected_type = g_target_device_type;
                printf("[多连接客户端] 使用扫描时检测的设备类型: %d\r\n", detected_type);
            } else {
                
                printf("[多连接客户端] 警告: 设备地址不匹配，使用默认类型检测\r\n");
                detected_type = DEVICE_TYPE_HEALTH_SERVER;  
            }
            
            conn->device_type = detected_type;
            g_connected_count++;
            
            printf("[多连接客户端] 设备 %d 连接成功，连接ID: 0x%x，已连接设备数: %d\r\n", 
                   device_id, conn_id, g_connected_count);
            printf("[多连接客户端] 设备地址: %02x:**:**:**:%02x:%02x\r\n", 
                   addr->addr[0], addr->addr[4], addr->addr[5]);
            
            
            memset_s(&g_target_addr, sizeof(sle_addr_t), 0, sizeof(sle_addr_t));
            g_target_device_type = DEVICE_TYPE_UNKNOWN;
            
            
            ssap_exchange_info_t info = {0};
            info.mtu_size = SLE_MTU_SIZE_DEFAULT;
            info.version = 1;
            
            errcode_t ret = ssapc_exchange_info_req(g_client_id, conn_id, &info);
            if (ret != ERRCODE_SLE_SUCCESS) {
                printf("[多连接客户端] 设备 %d MTU交换请求失败: 0x%x\r\n", device_id, ret);
                
                
                printf("[多连接客户端] 设备 %d 使用默认配置\r\n", device_id);
                conn->service_handle = 1;
                conn->char_handle = 2;
                conn->state = CONN_STATE_SUBSCRIBED;
            } else {
                printf("[多连接客户端] 已为设备 %d 发起MTU交换请求\r\n", device_id);
            }
        } else {
            printf("[多连接客户端] 警告: 无可用设备槽位，连接ID: 0x%x\r\n", conn_id);
            
            sle_disconnect_remote_device(addr);
        }
        
        
        if (g_connected_count < MAX_SLE_CONNECTIONS) {
            printf("[多连接客户端] 继续扫描寻找更多设备 (%d/%d)\r\n", 
                   g_connected_count, MAX_SLE_CONNECTIONS);
            osDelay(2000);  
            sle_client_start_scan();
        } else {
            printf("[多连接客户端] 已达到最大连接数量，停止扫描\r\n");
        }
        
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        
        uint8_t device_id = sle_client_find_device_by_conn_id(conn_id);
        if (device_id != INVALID_DEVICE_ID) {
            printf("[多连接客户端] 设备 %d 断开连接，连接ID: 0x%x，原因: 0x%x\r\n", 
                   device_id, conn_id, disc_reason);
            
            
            sle_client_init_connection_info(device_id);
            g_connected_count--;
            
            printf("[多连接客户端] 设备 %d 连接信息已重置，剩余连接数: %d\r\n", 
                   device_id, g_connected_count);
        } else {
            printf("[多连接客户端] 警告: 找不到断开连接的设备，连接ID: 0x%x\r\n", conn_id);
        }
        
        
        if (g_connected_count < MAX_SLE_CONNECTIONS) {
            printf("[多连接客户端] 设备断开后重新开始扫描\r\n");
            osDelay(3000);  
            sle_client_start_scan();
        }
        
    } else if (conn_state == SLE_ACB_STATE_NONE) {
        printf("[多连接客户端] 连接状态: NONE\r\n");
        
        
        memset_s(&g_target_addr, sizeof(sle_addr_t), 0, sizeof(sle_addr_t));
        g_target_device_type = DEVICE_TYPE_UNKNOWN;
        
        if (g_connected_count < MAX_SLE_CONNECTIONS) {
            printf("[多连接客户端] 连接失败，重新开始扫描\r\n");
            osDelay(2000);
            sle_client_start_scan();
        }
    } else {
        printf("[多连接客户端] 未知连接状态: %d\r\n", conn_state);
    }
}


static void sle_client_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    unused(addr);
    uint8_t device_id = sle_client_find_device_by_conn_id(conn_id);
    printf("[多连接客户端] 设备 %d 配对状态: 0x%x\r\n", device_id, status);
    
    if (status == ERRCODE_SLE_SUCCESS && device_id != INVALID_DEVICE_ID) {
        printf("设备 %d 配对成功！开始交换MTU信息...\r\n", device_id);
        
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        
        errcode_t ret = ssapc_exchange_info_req(g_client_id, conn_id, &info);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("[多连接客户端] 设备 %d MTU交换请求失败: 0x%x\r\n", device_id, ret);
        }
    } else {
        printf("设备 %d 配对失败: 0x%x\r\n", device_id, status);
    }
}


static uint8_t sle_client_find_free_device_slot(void)
{
    for (uint8_t i = 0; i < MAX_SLE_CONNECTIONS; i++) {
        if (g_connections[i].state == CONN_STATE_DISCONNECTED) {
            return i;
        }
    }
    return INVALID_DEVICE_ID;
}


static uint8_t sle_client_find_device_by_conn_id(uint16_t conn_id)
{
    for (uint8_t i = 0; i < MAX_SLE_CONNECTIONS; i++) {
        if (g_connections[i].conn_id == conn_id && 
            g_connections[i].state != CONN_STATE_DISCONNECTED) {
            return i;
        }
    }
    return INVALID_DEVICE_ID;
}


static device_type_t sle_client_detect_device_type(const char *device_name)
{
    if (device_name == NULL) {
        return DEVICE_TYPE_UNKNOWN;
    }
    
    if (strstr(device_name, SLE_HEALTH_SERVER_NAME) != NULL) {
        return DEVICE_TYPE_HEALTH_SERVER;
    } else if (strstr(device_name, SLE_VEST_SERVER_NAME) != NULL) {
        return DEVICE_TYPE_VEST_SERVER;
    } else if (strstr(device_name, SLE_UWB_SERVER_NAME) != NULL) {
        return DEVICE_TYPE_UWB_SERVER;
    }
    
    return DEVICE_TYPE_UNKNOWN;
}


static void sle_client_init_connection_info(uint8_t device_id)
{
    if (device_id >= MAX_SLE_CONNECTIONS) {
        return;
    }
    
    connection_info_t *conn = &g_connections[device_id];
    memset_s(conn, sizeof(connection_info_t), 0, sizeof(connection_info_t));
    
    conn->device_id = device_id;
    conn->conn_id = INVALID_CONN_ID;
    conn->state = CONN_STATE_DISCONNECTED;
    conn->device_type = DEVICE_TYPE_UNKNOWN;
    conn->service_handle = 0;
    conn->char_handle = 0;
    conn->last_data_time = 0;
    conn->has_valid_data = false;
    conn->has_valid_uwb_data = false;
}


static void sle_client_exchange_info_cbk(uint8_t client_id, uint16_t conn_id, 
                                         ssap_exchange_info_t *param, errcode_t status)
{
    unused(client_id);
    
    uint8_t device_id = sle_client_find_device_by_conn_id(conn_id);
    printf("[多连接客户端] 设备 %d MTU交换状态: 0x%x\r\n", device_id, status);
    
    if (device_id == INVALID_DEVICE_ID) {
        printf("[多连接客户端] 警告: 连接ID 0x%x 对应的设备ID无效\r\n", conn_id);
        return;
    }
    
    if (status == ERRCODE_SLE_SUCCESS && param != NULL) {
        printf("[多连接客户端] 设备 %d MTU交换成功！MTU大小: %d, 版本: %d\r\n", 
               device_id, param->mtu_size, param->version);
        g_connections[device_id].state = CONN_STATE_CONNECTED;
        
        
        osDelay(200);
        
        
        ssapc_find_structure_param_t find_param = {0};
        find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;  
        find_param.start_hdl = 1;
        find_param.end_hdl = 0xFFFF;
        
        errcode_t ret = ssapc_find_structure(g_client_id, conn_id, &find_param);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("[多连接客户端] 设备 %d 发现服务失败: 0x%x，尝试默认配置\r\n", device_id, ret);
            
            
            g_connections[device_id].service_handle = 1;
            g_connections[device_id].char_handle = 2;
            g_connections[device_id].state = CONN_STATE_SUBSCRIBED;
            printf("[多连接客户端] 设备 %d 使用默认句柄配置完成\r\n", device_id);
        } else {
            printf("[多连接客户端] 设备 %d 发现服务请求成功发送\r\n", device_id);
        }
    } else {
        printf("[多连接客户端] 设备 %d MTU交换失败: 0x%x\r\n", device_id, status);
        if (param != NULL) {
            printf("MTU信息：大小=%d, 版本=%d\r\n", param->mtu_size, param->version);
        }
        
        
        printf("[多连接客户端] 设备 %d 尝试使用默认配置\r\n", device_id);
        g_connections[device_id].service_handle = 1;
        g_connections[device_id].char_handle = 2;
        g_connections[device_id].state = CONN_STATE_SUBSCRIBED;
    }
}


static void sle_client_find_structure_cbk(uint8_t client_id, uint16_t conn_id, 
                                          ssapc_find_service_result_t *service, errcode_t status)
{
    unused(client_id);
    
    uint8_t device_id = sle_client_find_device_by_conn_id(conn_id);
    printf("[多连接客户端] 设备 %d 发现服务状态: 0x%x\r\n", device_id, status);
    
    if (status == ERRCODE_SLE_SUCCESS && device_id != INVALID_DEVICE_ID && service != NULL) {
        printf("[多连接客户端] 设备 %d 发现服务 - 起始句柄: 0x%04x, 结束句柄: 0x%04x\r\n", 
               device_id, service->start_hdl, service->end_hdl);
        
        
        g_connections[device_id].service_handle = service->start_hdl;
        
        
        if (service->uuid.len == 2) {
            uint16_t uuid_16 = service->uuid.uuid[14] | (service->uuid.uuid[15] << 8);
            printf("[多连接客户端] 设备 %d 服务UUID: 0x%04X\r\n", device_id, uuid_16);
        }
    } else {
        printf("[多连接客户端] 设备 %d 发现服务失败，状态: 0x%x\r\n", device_id, status);
    }
}


static void sle_client_find_property_cbk(uint8_t client_id, uint16_t conn_id, 
                                         ssapc_find_property_result_t *property, errcode_t status)
{
    unused(client_id);
    
    uint8_t device_id = sle_client_find_device_by_conn_id(conn_id);
    
    if (status != ERRCODE_SLE_SUCCESS || property == NULL || device_id == INVALID_DEVICE_ID) {
        printf("[多连接客户端] 设备 %d 特征查找失败，状态: 0x%x\r\n", device_id, status);
        return;
    }
    
    printf("[多连接客户端] 设备 %d 发现特征，句柄: 0x%04X, 操作: 0x%02X\r\n", 
           device_id, property->handle, property->operate_indication);
    
    
    bool is_notification = (property->operate_indication & 0x10) != 0;    
    bool is_indication = (property->operate_indication & 0x20) != 0;      
    bool is_read = (property->operate_indication & 0x02) != 0;           
    bool is_write = (property->operate_indication & 0x04) != 0;          
    
    if (is_notification || is_indication) {
        printf("[多连接客户端] 设备 %d 发现通知/指示特征，句柄: 0x%04X\r\n", 
               device_id, property->handle);
        g_connections[device_id].char_handle = property->handle;
    } else if (is_read || is_write) {
        
        if (g_connections[device_id].char_handle == 0 && property->handle >= 2) {
            printf("[多连接客户端] 设备 %d 保存读写特征，句柄: 0x%04X\r\n", 
                   device_id, property->handle);
            g_connections[device_id].char_handle = property->handle;
        }
    }
    
    
    if (g_connections[device_id].char_handle == 0 && property->handle >= 2) {
        printf("[多连接客户端] 设备 %d 保存第一个有效特征，句柄: 0x%04X\r\n", 
               device_id, property->handle);
        g_connections[device_id].char_handle = property->handle;
    }
}


static void sle_client_find_structure_cmp_cbk(uint8_t client_id, uint16_t conn_id, 
                                              ssapc_find_structure_result_t *structure_result, errcode_t status)
{
    unused(client_id);
    unused(structure_result);
    
    uint8_t device_id = sle_client_find_device_by_conn_id(conn_id);
    printf("[多连接客户端] 设备 %d 服务发现完成，状态: 0x%x\r\n", device_id, status);
    
    if (status == ERRCODE_SLE_SUCCESS && device_id != INVALID_DEVICE_ID) {
        
        if (g_connections[device_id].char_handle > 0) {
            g_connections[device_id].state = CONN_STATE_SUBSCRIBED;
            printf("[多连接客户端] 设备 %d 特征已找到(句柄:0x%04X)，设置为订阅状态\r\n", 
                   device_id, g_connections[device_id].char_handle);
        } else {
            
            printf("[多连接客户端] 设备 %d 未找到特征，尝试使用默认句柄2\r\n", device_id);
            g_connections[device_id].char_handle = 2;
            g_connections[device_id].state = CONN_STATE_SUBSCRIBED;
        }
        
        printf("[多连接客户端] 设备 %d 已准备好接收数据\r\n", device_id);
    } else {
        printf("[多连接客户端] 设备 %d 服务发现失败，使用默认配置\r\n", device_id);
        
        g_connections[device_id].service_handle = 1;
        g_connections[device_id].char_handle = 2;
        g_connections[device_id].state = CONN_STATE_SUBSCRIBED;
    }
}


static void sle_client_notification_cbk(uint8_t client_id, uint16_t conn_id, 
                                        ssapc_handle_value_t *data, errcode_t status)
{
    unused(client_id);
    
    uint8_t device_id = sle_client_find_device_by_conn_id(conn_id);
    
    printf("[多连接客户端] 设备 %d 收到通知，状态:0x%x\r\n", device_id, status);
    
    if (status != ERRCODE_SLE_SUCCESS || data == NULL || device_id == INVALID_DEVICE_ID) {
        printf("[多连接客户端] 设备 %d 通知回调出错或数据为NULL\r\n", device_id);
        return;
    }
    
    printf("[多连接客户端] 设备 %d 收到通知数据: handle:0x%02x, 数据长度:%d\r\n", 
           device_id, data->handle, data->data_len);
    
    
    printf("[多连接客户端] 设备 %d 原始数据: ", device_id);
    for (uint16_t i = 0; i < data->data_len && i < 20; i++) {
        printf("0x%02X ", data->data[i]);
    }
    printf("\r\n");
    
    
    sle_client_parse_health_data(device_id, data->data, data->data_len);
    
    
    g_connections[device_id].last_data_time = osKernelGetTickCount();
    g_total_data_received++;
}


static void sle_client_indication_cbk(uint8_t client_id, uint16_t conn_id, 
                                      ssapc_handle_value_t *data, errcode_t status)
{
    unused(client_id);
    
    uint8_t device_id = sle_client_find_device_by_conn_id(conn_id);
    printf("[多连接客户端] 设备 %d 收到指示，状态: 0x%x\r\n", device_id, status);
    
    if (status == ERRCODE_SLE_SUCCESS && data != NULL && device_id != INVALID_DEVICE_ID) {
        printf("设备 %d 收到健康数据指示，句柄: 0x%02X, 长度: %d\r\n", 
               device_id, data->handle, data->data_len);
        
        if (data->data_len > 0) {
            printf("设备 %d 原始数据: ", device_id);
            for (uint16_t i = 0; i < data->data_len; i++) {
                printf("0x%02X ", data->data[i]);
            }
            printf("\r\n");
            
            
            sle_client_parse_health_data(device_id, data->data, data->data_len);
            
            printf("[多连接客户端] 设备 %d 收到指示数据，处理完成\r\n", device_id);
        } else {
            printf("[多连接客户端] 警告: 设备 %d 收到空数据包\r\n", device_id);
        }
    } else {
        printf("[多连接客户端] 错误: 设备 %d 指示接收失败，错误码: 0x%x\r\n", device_id, status);
    }
}


static void sle_client_parse_health_data(uint8_t device_id, uint8_t *data, uint16_t length)
{
    if (data == NULL || length < 3 || device_id >= MAX_SLE_CONNECTIONS) {
        printf("[多连接客户端] 设备 %d 数据无效或长度过短\r\n", device_id);
        return;
    }
    
    connection_info_t *conn = &g_connections[device_id];
    
    printf("[多连接客户端] 设备 %d 开始解析数据，长度: %d\r\n", device_id, length);
    
    
    if (length >= 7 && data[0] == 0x55) {
        bool data_valid = true;
        
        
        if (data[1] == HEALTH_DATA) {
            
            if (length == 7 && data[6] == 0xAA) {
                printf("[多连接客户端] 设备 %d 检测到7字节标准健康数据包\r\n", device_id);
                
                
                conn->last_health_data.header = data[0];           
                conn->last_health_data.data_type = data[1];        
                conn->last_health_data.heart_rate = data[2];       
                conn->last_health_data.spo2 = data[3];             
                conn->last_health_data.systolic = data[4];         
                conn->last_health_data.diastolic = data[5];        
                conn->last_health_data.footer = data[6];           
                conn->last_health_data.fall_status = FALL_STATE_NORMAL; 
                
                printf("[多连接客户端] 设备 %d 标准包解析结果: 心率=%d, 血氧=%d%%, 血压=%d/%d\r\n",
                       device_id, 
                       conn->last_health_data.heart_rate,
                       conn->last_health_data.spo2,
                       conn->last_health_data.systolic,
                       conn->last_health_data.diastolic);
                
                
                conn->has_valid_data = true;
                
                
                health_data_update_callback_multi(device_id, &conn->last_health_data);
                
            } else if (length == 25 && data[24] == 0xAA) {
                printf("[多连接客户端] 设备 %d 检测到25字节扩展健康数据包（包含IMU数据）\r\n", device_id);
                
                
                conn->last_ext_data.header = data[0];
                conn->last_ext_data.data_type = data[1];
                conn->last_ext_data.heart_rate = data[2];
                conn->last_ext_data.spo2 = data[3];
                conn->last_ext_data.systolic = data[4];
                conn->last_ext_data.diastolic = data[5];
                
                
                conn->last_ext_data.imu_data.acc_x = ((data[7] << 8) | data[6]);    
                conn->last_ext_data.imu_data.acc_y = ((data[9] << 8) | data[8]);    
                conn->last_ext_data.imu_data.acc_z = ((data[11] << 8) | data[10]);  
                conn->last_ext_data.imu_data.gyro_x = ((data[13] << 8) | data[12]); 
                conn->last_ext_data.imu_data.gyro_y = ((data[15] << 8) | data[14]); 
                conn->last_ext_data.imu_data.gyro_z = ((data[17] << 8) | data[16]); 
                conn->last_ext_data.imu_data.svm = ((data[19] << 8) | data[18]);   
                conn->last_ext_data.imu_data.omega = ((data[21] << 8) | data[20]); 
                conn->last_ext_data.imu_data.fall_state = data[22];   
                conn->last_ext_data.footer = data[24];       
                conn->last_ext_data.has_imu_data = true;           
                
                
                conn->last_health_data.header = conn->last_ext_data.header;
                conn->last_health_data.data_type = conn->last_ext_data.data_type;
                conn->last_health_data.heart_rate = conn->last_ext_data.heart_rate;
                conn->last_health_data.spo2 = conn->last_ext_data.spo2;
                conn->last_health_data.systolic = conn->last_ext_data.systolic;
                conn->last_health_data.diastolic = conn->last_ext_data.diastolic;
                conn->last_health_data.footer = conn->last_ext_data.footer;
                conn->last_health_data.fall_status = (fall_detection_state_t)conn->last_ext_data.imu_data.fall_state;
                
                printf("[多连接客户端] 设备 %d 扩展包解析结果: 心率=%d, 血氧=%d%%, 血压=%d/%d\r\n",
                       device_id, 
                       conn->last_health_data.heart_rate,
                       conn->last_health_data.spo2,
                       conn->last_health_data.systolic,
                       conn->last_health_data.diastolic);
                
                
                conn->has_valid_data = true;
                
                
                health_data_update_callback_multi(device_id, &conn->last_health_data);
                
            } else {
                printf("[多连接客户端] 设备 %d 健康数据包格式错误，长度=%d\r\n", device_id, length);
                data_valid = false;
            }
        } else if (data[1] == UWB_DATA) {
            
            if (length == 11 && data[10] == 0xAA) {
                printf("[多连接客户端] 设备 %d 检测到11字节UWB数据包\r\n", device_id);
                
                
                conn->last_uwb_data.header = data[0];                                    
                conn->last_uwb_data.data_type = data[1];                                 
                conn->last_uwb_data.distance = (data[3] << 8) | data[2];                
                conn->last_uwb_data.x_coord = (int16_t)((data[5] << 8) | data[4]);      
                conn->last_uwb_data.y_coord = (int16_t)((data[7] << 8) | data[6]);      
                conn->last_uwb_data.angle = (int16_t)((data[9] << 8) | data[8]);        
                conn->last_uwb_data.footer = data[10];                                  
                
                printf("[多连接客户端] 设备 %d UWB数据解析结果: 距离=%dcm, 坐标=(%d,%d), 角度=%d\r\n",
                       device_id, 
                       conn->last_uwb_data.distance,
                       conn->last_uwb_data.x_coord,
                       conn->last_uwb_data.y_coord,
                       conn->last_uwb_data.angle);
                
                
                conn->has_valid_uwb_data = true;
                
                
                uwb_data_update_callback_multi(device_id, &conn->last_uwb_data);
                
            } else {
                printf("[多连接客户端] 设备 %d UWB数据包格式错误，长度=%d\r\n", device_id, length);
                data_valid = false;
            }
        } else {
            printf("[多连接客户端] 设备 %d 未知数据类型: 0x%02X\r\n", device_id, data[1]);
            data_valid = false;
        }
        
        if (data_valid) {
            printf("[多连接客户端] 设备 %d 数据解析完成并已回调\r\n", device_id);
        }
    } else {
        printf("[多连接客户端] 设备 %d 数据包基本格式错误\r\n", device_id);
    }
}


errcode_t sle_client_start_scanning(void)
{
    printf("[多连接客户端] 准备开始扫描设备...\r\n");
    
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
        printf("[多连接客户端] 设置扫描参数失败: 0x%x\r\n", ret);
        return ret;
    }
    
    ret = sle_start_seek();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 开始扫描失败: 0x%x\r\n", ret);
        return ret;
    }
    
    printf("[多连接客户端] 扫描参数设置完成，开始寻找健康监测设备...\r\n");
    return ERRCODE_SLE_SUCCESS;
}


errcode_t sle_client_init(void)
{
    errcode_t ret;
    
    printf("[多连接客户端] 开始初始化星闪客户端\r\n");
    
    
    for (uint8_t i = 0; i < MAX_SLE_CONNECTIONS; i++) {
        sle_client_init_connection_info(i);
    }
    g_connected_count = 0;
    g_total_data_received = 0;
    
    
    g_sle_seek_cbk.sle_enable_cb = sle_client_sle_enable_cbk;
    g_sle_seek_cbk.seek_enable_cb = sle_client_seek_enable_cbk;
    g_sle_seek_cbk.seek_result_cb = sle_client_seek_result_info_cbk;
    g_sle_seek_cbk.seek_disable_cb = sle_client_seek_disable_cbk;
    
    ret = sle_announce_seek_register_callbacks(&g_sle_seek_cbk);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 注册扫描回调失败: 0x%x\r\n", ret);
        return ret;
    }
    
    
    g_sle_connect_cbk.connect_state_changed_cb = sle_client_connect_state_changed_cbk;
    g_sle_connect_cbk.pair_complete_cb = sle_client_pair_complete_cbk;
    
    ret = sle_connection_register_callbacks(&g_sle_connect_cbk);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 注册连接回调失败: 0x%x\r\n", ret);
        return ret;
    }
    
    
    g_sle_ssapc_cbk.exchange_info_cb = sle_client_exchange_info_cbk;
    g_sle_ssapc_cbk.find_structure_cb = sle_client_find_structure_cbk;
    g_sle_ssapc_cbk.ssapc_find_property_cbk = sle_client_find_property_cbk;
    g_sle_ssapc_cbk.find_structure_cmp_cb = sle_client_find_structure_cmp_cbk;
    g_sle_ssapc_cbk.notification_cb = sle_client_notification_cbk;
    g_sle_ssapc_cbk.indication_cb = sle_client_indication_cbk;
    
    ret = ssapc_register_callbacks(&g_sle_ssapc_cbk);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 注册SSAPC回调失败: 0x%x\r\n", ret);
        return ret;
    }
    
    
    uint8_t app_uuid_data[16] = {0x9E, 0xCA, 0xDC, 0x24, 0x0E, 0xE5, 0xA9, 0xE0,
                                 0x93, 0xF3, 0xA3, 0xB5, 0x01, 0x00, 0x40, 0x6E};
    sle_uuid_t app_uuid;
    app_uuid.len = 16;
    memcpy_s(app_uuid.uuid, sizeof(app_uuid.uuid), app_uuid_data, 16);
    
    
    ret = ssapc_register_client(&app_uuid, &g_client_id);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 注册客户端失败: 0x%x\r\n", ret);
        return ret;
    }
    
    printf("[多连接客户端] 客户端注册成功，客户端ID: %d\r\n", g_client_id);
    
    
    ret = enable_sle();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] SLE协议栈使能失败: 0x%x\r\n", ret);
        return ret;
    }
    
    
    osDelay(500);
    
    printf("[多连接客户端] 初始化成功，客户端ID: %d\r\n", g_client_id);
    return ERRCODE_SUCC;
}


bool sle_client_is_connected(void)
{
    return g_connected_count > 0;
}


uint8_t sle_client_get_connected_count(void)
{
    return g_connected_count;
}


uint16_t sle_client_get_conn_id_by_device(uint8_t device_id)
{
    if (device_id >= MAX_SLE_CONNECTIONS) {
        return INVALID_CONN_ID;
    }
    
    if (g_connections[device_id].state == CONN_STATE_DISCONNECTED) {
        return INVALID_CONN_ID;
    }
    
    return g_connections[device_id].conn_id;
}


uint8_t sle_client_get_device_id_by_conn(uint16_t conn_id)
{
    return sle_client_find_device_by_conn_id(conn_id);
}


connection_info_t* sle_client_get_connection_info(uint8_t device_id)
{
    if (device_id >= MAX_SLE_CONNECTIONS) {
        return NULL;
    }
    
    if (g_connections[device_id].state == CONN_STATE_DISCONNECTED) {
        return NULL;
    }
    
    return &g_connections[device_id];
}


errcode_t sle_client_get_health_data(uint8_t device_id, health_data_t *health_data)
{
    if (device_id >= MAX_SLE_CONNECTIONS || health_data == NULL) {
        return ERRCODE_INVALID_PARAM;
    }
    
    if (g_connections[device_id].state == CONN_STATE_DISCONNECTED) {
        return ERRCODE_FAIL;
    }
    
    if (!g_connections[device_id].has_valid_data) {
        return ERRCODE_FAIL;
    }
    
    memcpy_s(health_data, sizeof(health_data_t), 
             &g_connections[device_id].last_health_data, sizeof(health_data_t));
    
    return ERRCODE_SUCC;
}


errcode_t sle_client_send_data(uint8_t device_id, uint8_t *data, uint16_t length)
{
    if (device_id >= MAX_SLE_CONNECTIONS || data == NULL || length == 0) {
        return ERRCODE_INVALID_PARAM;
    }
    
    if (g_connections[device_id].state != CONN_STATE_SUBSCRIBED) {
        printf("[多连接客户端] 设备 %d 未处于可发送状态\r\n", device_id);
        return ERRCODE_FAIL;
    }
    
    uint16_t conn_id = g_connections[device_id].conn_id;
    uint16_t char_handle = g_connections[device_id].char_handle;
    
    if (conn_id == INVALID_CONN_ID || char_handle == 0) {
        printf("[多连接客户端] 设备 %d 连接信息无效\r\n", device_id);
        return ERRCODE_FAIL;
    }
    
    ssapc_write_param_t write_param = {0};
    write_param.handle = char_handle;
    write_param.type = SSAP_PROPERTY_TYPE_VALUE;
    write_param.data_len = length;
    write_param.data = data;
    
    errcode_t ret = ssapc_write_req(g_client_id, conn_id, &write_param);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 发送数据到设备 %d 失败: 0x%x\r\n", device_id, ret);
        return ret;
    }
    
    printf("[多连接客户端] 成功发送 %d 字节数据到设备 %d\r\n", length, device_id);
    return ERRCODE_SUCC;
}


errcode_t sle_client_disconnect_device(uint8_t device_id)
{
    if (device_id >= MAX_SLE_CONNECTIONS) {
        return ERRCODE_INVALID_PARAM;
    }
    
    if (g_connections[device_id].state == CONN_STATE_DISCONNECTED) {
        printf("[多连接客户端] 设备 %d 已经断开连接\r\n", device_id);
        return ERRCODE_SUCC;
    }
    
    uint16_t conn_id = g_connections[device_id].conn_id;
    if (conn_id == INVALID_CONN_ID) {
        printf("[多连接客户端] 设备 %d 连接ID无效\r\n", device_id);
        return ERRCODE_FAIL;
    }
    
    
    sle_addr_t addr;
    memcpy_s(addr.addr, sizeof(addr.addr), g_connections[device_id].device_addr, sizeof(g_connections[device_id].device_addr));
    
    errcode_t ret = sle_disconnect_remote_device(&addr);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[多连接客户端] 断开设备 %d 连接失败: 0x%x\r\n", device_id, ret);
        return ret;
    }
    
    printf("[多连接客户端] 开始断开设备 %d 的连接\r\n", device_id);
    return ERRCODE_SUCC;
}


void sle_client_disconnect_all(void)
{
    printf("[多连接客户端] 开始断开所有设备连接\r\n");
    
    for (uint8_t i = 0; i < MAX_SLE_CONNECTIONS; i++) {
        if (g_connections[i].state != CONN_STATE_DISCONNECTED) {
            sle_client_disconnect_device(i);
        }
    }
    
    printf("[多连接客户端] 所有设备断开连接请求已发送\r\n");
}


void sle_client_get_statistics(uint8_t *connected_count, uint32_t *total_data_received)
{
    if (connected_count != NULL) {
        *connected_count = g_connected_count;
    }
    
    if (total_data_received != NULL) {
        *total_data_received = g_total_data_received;
    }
} 