
#include "common_def.h"
#include "pinctrl.h"
#include "uart.h"
#include "soc_osal.h"
#include "app_init.h"
#include "securec.h"
#include "sle_errcode.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "sle_ssap_server.h"
#include "uapi_crc.h"
#include "sle_server.h"
#include "sle_server_adv.h"
#include "cmsis_os2.h"

#define OCTET_BIT_LEN 8
#define UUID_LEN_2 2
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16

unsigned long g_msg_queue = 0;
unsigned int g_msg_rev_size = sizeof(msg_data_t);


#define UART_RX_MAX 512
uint8_t g_uart_rx_buffer[UART_RX_MAX];
#define SLE_MTU_SIZE_DEFAULT 512
#define DEFAULT_PAYLOAD_SIZE (SLE_MTU_SIZE_DEFAULT - 12) 


#define SLE_UUID_SERVER_SERVICE 0xABCD

#define SLE_UUID_SERVER_NTF_REPORT 0xBCDE

#define SLE_ADV_HANDLE_DEFAULT 1


static uint8_t g_sle_uuid_app_uuid[UUID_128BIT_LEN] = {0x12, 0x34, 0x56, 0x78, 0x90, 0xab, 0xcd, 0xef,
                                                       0x12, 0x34, 0x56, 0x78, 0x90, 0xab, 0xcd, 0xef};

static uint16_t g_sle_conn_hdl = SLE_INVALID_CONN_ID;

static uint8_t g_server_id = 0;

static uint16_t g_service_handle = 0;

static uint16_t g_property_handle = 0;

static uint8_t g_is_connected = 0;

static uint8_t g_sle_base[] = {0x73, 0x6C, 0x65, 0x5F, 0x74, 0x65, 0x73, 0x74};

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
        printf("[%s] memcpy fail\n", __FUNCTION__);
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
    printf("[%s] ", __FUNCTION__);
    if (uuid == NULL) {
        printf("uuid is null\r\n");
        return;
    }
    if (uuid->len == UUID_16BIT_LEN) {
        printf("uuid: %02x %02x.\n", uuid->uuid[14], uuid->uuid[15]); 
    } else if (uuid->len == UUID_128BIT_LEN) {
        for (size_t i = 0; i < UUID_128BIT_LEN; i++) {
            
            printf("0x%02x ", uuid->uuid[i]);
        }
    }
}

static void ssaps_mtu_changed_cbk(uint8_t server_id, uint16_t conn_id, ssap_exchange_info_t *mtu_size, errcode_t status)
{
    printf("[%s] server_id:%d, conn_id:%d, mtu_size:%d, status:%d\r\n", __FUNCTION__, server_id, conn_id,
           mtu_size->mtu_size, status);
    
    
    if (status == ERRCODE_SLE_SUCCESS && mtu_size != NULL) {
        uint16_t effective_mtu = mtu_size->mtu_size - 12; 
        printf("[%s] MTU协商成功，有效载荷大小：%d字节\r\n", __FUNCTION__, effective_mtu);
        
        
        if (effective_mtu < 7) {
            printf("[%s] 警告：MTU过小(%d)，可能影响数据传输\r\n", __FUNCTION__, effective_mtu);
        }
    } else {
        printf("[%s] MTU协商失败，状态码：0x%x\r\n", __FUNCTION__, status);
    }
}

static void ssaps_start_service_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    printf("[%s] server_id:%d, handle:%x, status:%x\r\n", __FUNCTION__, server_id, handle, status);
}

static void ssaps_add_service_cbk(uint8_t server_id, sle_uuid_t *uuid, uint16_t handle, errcode_t status)
{
    printf("[%s] server_id:%x, handle:%x, status:%x\r\n", __FUNCTION__, server_id, handle, status);
    sle_uuid_print(uuid);
}

static void ssaps_add_property_cbk(uint8_t server_id,
                                   sle_uuid_t *uuid,
                                   uint16_t service_handle,
                                   uint16_t handle,
                                   errcode_t status)
{
    printf("[%s] server_id:%x, service_handle:%x,handle:%x, status:%x\r\n", __FUNCTION__, server_id, service_handle,
           handle, status);
    sle_uuid_print(uuid);
}

static void ssaps_add_descriptor_cbk(uint8_t server_id,
                                     sle_uuid_t *uuid,
                                     uint16_t service_handle,
                                     uint16_t property_handle,
                                     errcode_t status)
{
    printf("[%s] server_id:%x, service_handle:%x, property_handle:%x, status:%x\r\n", __FUNCTION__, server_id,
           service_handle, property_handle, status);
    sle_uuid_print(uuid);
}

static void ssaps_delete_all_service_cbk(uint8_t server_id, errcode_t status)
{
    printf("[%s] server_id:%x, status:%x\r\n", __FUNCTION__, server_id, status);
}

static void ssaps_read_request_cbk(uint8_t server_id,
                                   uint16_t conn_id,
                                   ssaps_req_read_cb_t *read_cb_para,
                                   errcode_t status)
{
    printf("[%s] server_id:%x, conn_id:%x, handle:%x, status:%x\r\n", __FUNCTION__, server_id, conn_id,
           read_cb_para->handle, status);
}

static void ssaps_write_request_cbk(uint8_t server_id,
                                    uint16_t conn_id,
                                    ssaps_req_write_cb_t *write_cb_para,
                                    errcode_t status)
{
    
    printf("[%s] 服务ID: %d, 连接ID: %d, 状态: 0x%x\r\n", __FUNCTION__, server_id, conn_id, status);
    
    if (status != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 状态错误: 0x%x\r\n", __FUNCTION__, status);
        return;
    }
    
    printf("[%s] 句柄: 0x%04X, 长度: %d\r\n", __FUNCTION__, write_cb_para->handle, write_cb_para->length);
    
    
    if (write_cb_para->length > 0) {
        printf("[%s] 数据: ", __FUNCTION__);
        for (uint8_t i = 0; i < write_cb_para->length && i < 20; i++) {
            printf("0x%02X ", write_cb_para->value[i]);
        }
        printf("\r\n");
        
        
        if (write_cb_para->length == 2) {
            uint16_t cccd_value = write_cb_para->value[0] | (write_cb_para->value[1] << 8);
            if (cccd_value & 0x0001) {
                printf("[%s] 客户端已启用通知\r\n", __FUNCTION__);
            } else {
                printf("[%s] 客户端已禁用通知\r\n", __FUNCTION__);
            }
        }
    }
}

static errcode_t sle_ssaps_register_cbks(void)
{
    errcode_t ret;
    ssaps_callbacks_t ssaps_cbk = {0};
    ssaps_cbk.add_service_cb = ssaps_add_service_cbk;
    ssaps_cbk.add_property_cb = ssaps_add_property_cbk;
    ssaps_cbk.add_descriptor_cb = ssaps_add_descriptor_cbk;
    ssaps_cbk.start_service_cb = ssaps_start_service_cbk;
    ssaps_cbk.delete_all_service_cb = ssaps_delete_all_service_cbk;
    ssaps_cbk.mtu_changed_cb = ssaps_mtu_changed_cbk;
    ssaps_cbk.read_request_cb = ssaps_read_request_cbk;
    ssaps_cbk.write_request_cb = ssaps_write_request_cbk;
    ret = ssaps_register_callbacks(&ssaps_cbk);
    if (ret != ERRCODE_SUCC) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    return ERRCODE_SUCC;
}

static errcode_t sle_uuid_server_service_add(void)
{
    errcode_t ret;
    sle_uuid_t service_uuid = {0};
    sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, 1, &g_service_handle);
    if (ret != ERRCODE_SUCC) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        return ERRCODE_FAIL;
    }
    return ERRCODE_SUCC;
}

static errcode_t sle_uuid_server_property_add(void)
{
    errcode_t ret;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0}; 
    
    
    sle_uuid_t property_uuid = {0};
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &property_uuid);
    
    property.uuid = property_uuid;
    property.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    property.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_NOTIFY;
    
    
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);
    if (ret != ERRCODE_SUCC) {
        printf("[%s] 添加特征失败, ret:%x\r\n", __FUNCTION__, ret);
        return ERRCODE_FAIL;
    }
    
    printf("[%s] 添加特征成功，handle=0x%04X\r\n", __FUNCTION__, g_property_handle);
    
    
    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_CLIENT_CONFIGURATION;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.value = ntf_value;
    descriptor.value_len = sizeof(ntf_value);
    
    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SUCC) {
        printf("[%s] 添加CCCD描述符失败, ret:%x\r\n", __FUNCTION__, ret);
        return ERRCODE_FAIL;
    }
    
    printf("[%s] 添加CCCD描述符成功\r\n", __FUNCTION__);
    
    return ERRCODE_SUCC;
}

static errcode_t sle_server_add(void)
{
    errcode_t ret;
    sle_uuid_t app_uuid = {0};

    printf("[%s] in\r\n", __FUNCTION__);
    app_uuid.len = UUID_128BIT_LEN;
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, UUID_128BIT_LEN) != EOK) {
        return ERRCODE_FAIL;
    }
    ret = ssaps_register_server(&app_uuid, &g_server_id);
    if (ret != ERRCODE_SUCC) {
        printf("[%s] register server fail, ret:%x\r\n", __FUNCTION__, ret);
        return ERRCODE_FAIL;
    }

    if (sle_uuid_server_service_add() != ERRCODE_SUCC) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }
    if (sle_uuid_server_property_add() != ERRCODE_SUCC) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_FAIL;
    }
    printf("[%s] server_id:%x, service_handle:%x, property_handle:%x\r\n", __FUNCTION__, g_server_id, g_service_handle,
           g_property_handle);
    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SUCC) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        return ERRCODE_FAIL;
    }
    printf("[%s] out\r\n", __FUNCTION__);
    return ERRCODE_SUCC;
}


errcode_t sle_server_send_report_by_uuid(msg_data_t msg_data)
{
    
    if (msg_data.value == NULL || msg_data.value_len == 0) {
        printf("[%s] 无效的数据参数\r\n", __FUNCTION__);
        return ERRCODE_INVALID_PARAM;
    }

    
    if (g_sle_conn_hdl == 0) {
        printf("[%s] 星闪客户端未连接，无法发送数据 (conn_id=0)\r\n", __FUNCTION__);
        return ERRCODE_FAIL;
    }

    printf("[%s] 开始发送数据，连接ID: 0x%04X, 服务句柄: 0x%04X, 特征句柄: 0x%04X, 长度: %d\r\n", 
           __FUNCTION__, g_sle_conn_hdl, g_service_handle, g_property_handle, msg_data.value_len);
    
    
    printf("[%s] 数据内容: ", __FUNCTION__);
    for (uint16_t i = 0; i < msg_data.value_len && i < 20; i++) {
        printf("0x%02X ", msg_data.value[i]);
    }
    printf("\r\n");
    
    ssaps_ntf_ind_by_uuid_t param = {0};
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.start_handle = g_service_handle;
    param.end_handle = g_property_handle;
    param.value_len = msg_data.value_len;
    param.value = msg_data.value;
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &param.uuid);
    
    errcode_t ret = ssaps_notify_indicate_by_uuid(g_server_id, g_sle_conn_hdl, &param);
    if (ret != ERRCODE_SUCC) {
        printf("[%s] 发送失败, 错误码: 0x%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    
    printf("[%s] 发送数据成功!\r\n", __FUNCTION__);
    return ERRCODE_SUCC;
}


errcode_t sle_server_send_report_by_handle(msg_data_t msg_data)
{
    
    if (!g_is_connected) {
        printf("[%s] 客户端未连接，无法发送数据 (is_connected=%d)\r\n", 
            __FUNCTION__, g_is_connected);
        return ERRCODE_SLE_FAIL;
    }

    
    if (msg_data.value == NULL || msg_data.value_len == 0) {
        printf("[%s] 消息数据无效，无法发送\r\n", __FUNCTION__);
        return ERRCODE_SLE_FAIL;
    }

    ssaps_ntf_ind_t param = {0};
    param.handle = g_property_handle;
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.value = msg_data.value;
    param.value_len = msg_data.value_len;
    
    
    printf("[%s] 发送数据，连接ID: 0x%04X, 特征句柄: 0x%04X, 长度: %d, 内容: ", 
           __FUNCTION__, g_sle_conn_hdl, g_property_handle, msg_data.value_len);
    for (uint16_t i = 0; i < msg_data.value_len && i < 10; i++) {
        printf("0x%02X ", msg_data.value[i]);
    }
    printf("\r\n");
    
    errcode_t ret = ssaps_notify_indicate(g_server_id, g_sle_conn_hdl, &param);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] 发送数据失败: 0x%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    
    printf("[%s] 发送数据成功\r\n", __FUNCTION__);
    return ERRCODE_SLE_SUCCESS;
}


static void sle_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr, 
                                         sle_acb_state_t conn_state, sle_pair_state_t pair_state, 
                                         sle_disc_reason_t disc_reason)
{
    printf("[%s] conn_id:0x%02x, conn_state:0x%x, pair_state:0x%x, disc_reason:0x%x\r\n", 
          __FUNCTION__, conn_id, conn_state, pair_state, disc_reason);
    printf("[%s] addr:%02x:**:**:**:%02x:%02x\r\n", 
          __FUNCTION__, addr->addr[0], addr->addr[4], addr->addr[5]);
    
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        
        g_sle_conn_hdl = conn_id;
        g_is_connected = true;  
        printf("[%s] 设备连接成功，连接ID: 0x%02x\r\n", __FUNCTION__, conn_id);
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        
        printf("[%s] 设备断开连接，断开原因: 0x%x\r\n", __FUNCTION__, disc_reason);
        g_sle_conn_hdl = SLE_INVALID_CONN_ID;
        g_is_connected = false;  
        
        
        errcode_t ret = sle_start_announce(g_server_id);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("[%s] 重新开始广播失败: 0x%x\r\n", __FUNCTION__, ret);
        }
    }
}

static void sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    printf("[%s] conn_id:%02x, status:%x\r\n", __FUNCTION__, conn_id, status);
    printf("[%s] addr:%02x:**:**:**:%02x:%02x\r\n", __FUNCTION__, addr->addr[0], addr->addr[4], addr->addr[5]); 
    
    if (status == ERRCODE_SLE_SUCCESS) {
        printf("[%s] 设备配对成功!\r\n", __FUNCTION__);
    } else {
        printf("[%s] 设备配对失败: 0x%x\r\n", __FUNCTION__, status);
    }
}

static errcode_t sle_conn_register_cbks(void)
{
    errcode_t ret;
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = sle_pair_complete_cbk;
    ret = sle_connection_register_callbacks(&conn_cbks);
    if (ret != ERRCODE_SUCC) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    return ERRCODE_SUCC;
}


errcode_t sle_server_init(void)
{
    errcode_t ret;

    
    if (enable_sle() != ERRCODE_SUCC) {
        printf("sle enbale fail !\r\n");
        return ERRCODE_FAIL;
    }

    ret = sle_announce_register_cbks();
    if (ret != ERRCODE_SUCC) {
        printf("[%s] sle_announce_register_cbks fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ret = sle_conn_register_cbks();
    if (ret != ERRCODE_SUCC) {
        printf("[%s] sle_conn_register_cbks fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ret = sle_ssaps_register_cbks();
    if (ret != ERRCODE_SUCC) {
        printf("[%s] sle_ssaps_register_cbks fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ret = sle_server_add();
    if (ret != ERRCODE_SUCC) {
        printf("[%s] sle_server_add fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ssap_exchange_info_t parameter = {0};
    parameter.mtu_size = SLE_MTU_SIZE_DEFAULT;
    parameter.version = 1;
    ssaps_set_info(g_server_id, &parameter);
    ret = sle_server_adv_init();
    if (ret != ERRCODE_SUCC) {
        printf("[%s] sle_server_adv_init fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    printf("[%s] 星闪服务器初始化完成\r\n", __FUNCTION__);
    return ERRCODE_SUCC;
}


uint8_t sle_client_is_connected(void)
{
    
    return g_is_connected ? 1 : 0;
}


uint16_t get_connect_id(void)
{
    return g_sle_conn_hdl;
}


void sle_server_read_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);

    msg_data_t msg_data = {0};
    void *buffer_cpy = osal_vmalloc(length);
    if (memcpy_s(buffer_cpy, length, buffer, length) != EOK) {
        osal_vfree(buffer_cpy);
        return;
    }
    msg_data.value = (uint8_t *)buffer_cpy;
    msg_data.value_len = length;
    osal_msg_queue_write_copy(g_msg_queue, (void *)&msg_data, g_msg_rev_size, 0);
}


void app_uart_init_config(void)
{
    uart_pin_config_t pin_config = {
        .tx_pin = 17,  
        .rx_pin = 18,  
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    
    uart_attr_t attr = {
        .baud_rate = 115200,
        .data_bits = UART_DATA_BIT_8,
        .stop_bits = UART_STOP_BIT_1,
        .parity = UART_PARITY_NONE
    };
    
    uart_extra_attr_t extra_attr = {0};
    uart_buffer_config_t buffer_config = {0};
    
    
    errcode_t ret = uapi_uart_init(UART_BUS_0, &pin_config, &attr, &extra_attr, &buffer_config);
    if (ret != ERRCODE_SUCC) {
        printf("[%s] UART0初始化失败，错误码: 0x%x\r\n", __FUNCTION__, ret);
        return;
    }
    
    printf("[%s] UART0初始化成功\r\n", __FUNCTION__);
}


void sle_server_print_status(void)
{
    printf("\n=============== 星闪服务器状态 ===============\n");
    printf("服务器ID: 0x%02X\n", g_server_id);
    printf("服务句柄: 0x%04X\n", g_service_handle);
    printf("特征句柄: 0x%04X\n", g_property_handle);
    printf("连接ID: 0x%04X\n", g_sle_conn_hdl);
    printf("客户端连接: %s\n", sle_client_is_connected() ? "已连接" : "未连接");
    printf("=============================================\n\n");
}