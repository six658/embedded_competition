/**
 * Copyright (c) @CompanyNameMagicTag 2023-2023. All rights reserved. \n
 *
 * Description: SLE uart sample of client. \n
 * Author: @CompanyNameTag \n
 * History: \n
 * 2023-04-03, Create file. \n
 */
#include "common_def.h"
#include "soc_osal.h"
#include "securec.h"
#include "product.h"
#include "bts_le_gap.h"
#include "bts_device_manager.h"
#include "sle_device_manager.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_client.h"
#include "sle_low_latency.h"

#include "pinctrl.h"
#include "gpio.h"

#define SLE_MTU_SIZE_DEFAULT            520
#define SLE_SEEK_INTERVAL_DEFAULT       100
#define SLE_SEEK_WINDOW_DEFAULT         50
#define UUID_16BIT_LEN                  2
#define UUID_128BIT_LEN                 16
//#define SLE_UART_TASK_DELAY_MS          100
//#define SLE_UART_WAIT_SLE_CORE_READY_MS 5000
//#define SLE_UART_RECV_CNT               1000
#define SLE_UART_LOW_LATENCY_RATE         SLE_LOW_LATENCY_2K
#ifndef SLE_UART_SERVER_NAME
#define SLE_UART_SERVER_NAME            "sle_ABO_tx"
#endif
#define SLE_UART_CLIENT_LOG             "[sle rx]"

static ssapc_find_service_result_t g_sle_uart_find_service_result = { 0 };//服务发现结果回调函数
static sle_dev_manager_callbacks_t g_sle_dev_mgr_cbk = { 0 };//SLE设备(协议)管理回调函数接口定义。
static sle_announce_seek_callbacks_t g_sle_uart_seek_cbk = { 0 };//SLE 设备公开(扫描)回调函数接口定义。
static sle_connection_callbacks_t g_sle_uart_connect_cbk = { 0 };//SLE连接管理回调函数接口定义。
static ssapc_callbacks_t g_sle_uart_ssapc_cbk = { 0 };//ssap client回调函数接口定义。
static sle_addr_t g_sle_uart_remote_addr = { 0 };//设备地址。
ssapc_write_param_t g_sle_uart_send_param = { 0 };//SSAP 句柄值
uint16_t g_sle_uart_conn_id = 0;//连接ID
uint8_t g_sle_con_state = 0;//连接状态
uint8_t g_sle_rx_raw_data[32];
uint8_t g_sle_rx_data_valid=0;

/*获取连接ID*/
uint16_t get_g_sle_uart_conn_id(void)
{
    return g_sle_uart_conn_id;
}
/*获取SSAP句柄的指针*/
ssapc_write_param_t *get_g_sle_uart_send_param(void)
{
    return &g_sle_uart_send_param;
}

/*SLE设备公开扫描*/
void sle_uart_start_scan(void)
{
    sle_seek_param_t param = { 0 };
    param.own_addr_type = 0;
    param.filter_duplicates = 0;
    param.seek_filter_policy = 0;
    param.seek_phys = 1;
    param.seek_type[0] = 1;
    param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;
    param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;
    sle_set_seek_param(&param);
    sle_start_seek();
}

/*SLE上电成功回调*/
static void sle_uart_client_sample_sle_power_on_cbk(uint8_t status)
{
    osal_printk("sle power on: %d\n", status);
    enable_sle();//使能SLE协议栈
}

// 通知类型的回调处理函数
static void sle_uart_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
unused(client_id);
unused(conn_id);
unused(data);
unused(status);

// 打印接收到的数据并通过UART输出
//osal_printk("\n sle uart recived data : %s\r\n", data->data);
//uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}


// 指示类型的回调处理函数
static void sle_uart_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
unused(client_id);
unused(conn_id);
unused(data);
unused(status);

// 打印接收到的数据并通过UART输出
//osal_printk("\n sle uart recived data : %s\r\n", data->data);
//uapi_uart_write(CONFIG_SLE_UART_BUS, (uint8_t *)(data->data), data->data_len, 0);
}

/*SLE协议栈使能成功回调*/
static void sle_uart_client_sample_sle_enable_cbk(uint8_t status)
{
    osal_printk("sle enable: %d\n", status);
    sle_uart_client_init(sle_uart_notification_cb, sle_uart_indication_cb);//初始化SLE客户端
    sle_uart_start_scan();//开始SLE设备公开扫描
}

/*SLE设备公开扫描使能失败回调*/
static void sle_uart_client_sample_seek_enable_cbk(errcode_t status)
{
    if (status != 0) {
        osal_printk("%s sle_client_seek_enable_cbk,status error\r\n", SLE_UART_CLIENT_LOG);
    }
}
/*SLE设备公开扫描结果信息回调*/
static void sle_uart_client_sample_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    
    if (seek_result_data == NULL) {
        osal_printk("status error\r\n");
    } 
    else if (strstr((const char *)seek_result_data->data, SLE_UART_SERVER_NAME) != NULL) //查找扫描结果有无SLE_UART_SERVER_NAME
    {
        osal_printk("%s sle uart scan data :%s\r\n", SLE_UART_CLIENT_LOG, seek_result_data->data);
        memcpy_s(&g_sle_uart_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
        sle_stop_seek();//SLE停止扫描
    }
}

/*SLE停止扫描回调*/
static void sle_uart_client_sample_seek_disable_cbk(errcode_t status)
{
    if (status != 0) {
        osal_printk("%s sle_client_seek_disable_cbk,status error = %x\r\n", SLE_UART_CLIENT_LOG, status);
    } else {
        sle_remove_paired_remote_device(&g_sle_uart_remote_addr);//先删除当前远端地址的配对
        sle_connect_remote_device(&g_sle_uart_remote_addr);//向当前远端地址发送连接请求
    }
}

/*SLE客户端设备管理回调函数注册*/
void sle_uart_client_sample_dev_cbk_register(void)
{
    g_sle_dev_mgr_cbk.sle_power_on_cb = sle_uart_client_sample_sle_power_on_cbk;//上电回调
    g_sle_dev_mgr_cbk.sle_enable_cb = sle_uart_client_sample_sle_enable_cbk;//SLE使能回调
    sle_dev_manager_register_callbacks(&g_sle_dev_mgr_cbk);//注册
#if (CORE_NUMS < 2)
    enable_sle();//使能SLE协议栈
    sle_low_latency_rx_enable();
#endif
}

/*SLE客户端公开扫描回调函数注册*/
static void sle_uart_client_sample_seek_cbk_register(void)
{
    g_sle_uart_seek_cbk.seek_enable_cb = sle_uart_client_sample_seek_enable_cbk;//扫描使能回调
    g_sle_uart_seek_cbk.seek_result_cb = sle_uart_client_sample_seek_result_info_cbk;//扫描结果回调
    g_sle_uart_seek_cbk.seek_disable_cb = sle_uart_client_sample_seek_disable_cbk;//扫描失能回调
    sle_announce_seek_register_callbacks(&g_sle_uart_seek_cbk);//注册
}

/*SLE客户端设置PHY参数*/
static void sle_uart_client_sample_set_phy_param(void)
{
    return;
}

/*SLE客户端连接状态改变回调*/
static void sle_uart_client_sample_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr,
                                                             sle_acb_state_t conn_state, sle_pair_state_t pair_state,
                                                             sle_disc_reason_t disc_reason)
{
    unused(addr);
    osal_printk("%s conn state changed disc_reason:0x%x\r\n", SLE_UART_CLIENT_LOG, disc_reason);
    g_sle_uart_conn_id = conn_id;
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        g_sle_con_state = 1;//连接状态标志位
        osal_printk("%s SLE_ACB_STATE_CONNECTED\r\n", SLE_UART_CLIENT_LOG);
         uapi_gpio_set_val(31, GPIO_LEVEL_HIGH);//SLE连接成功后点亮LED灯
        if (pair_state == SLE_PAIR_NONE) {
            sle_pair_remote_device(&g_sle_uart_remote_addr);
        }

        sle_uart_client_sample_set_phy_param();
        osal_msleep(100);
        sle_low_latency_rx_enable();
        sle_low_latency_set(get_g_sle_uart_conn_id(), true, SLE_UART_LOW_LATENCY_RATE);//设置低延迟回报率

        osal_printk("%s sle_low_latency_rx_enable \r\n", SLE_UART_CLIENT_LOG);
    } else if (conn_state == SLE_ACB_STATE_NONE) {
        osal_printk("%s SLE_ACB_STATE_NONE\r\n", SLE_UART_CLIENT_LOG);
        g_sle_con_state = 0;//连接状态标志位
        uapi_gpio_set_val(31, GPIO_LEVEL_LOW);//SLE连接失败后关闭LED灯
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        g_sle_con_state = 0;//连接状态标志位
        osal_printk("%s SLE_ACB_STATE_DISCONNECTED\r\n", SLE_UART_CLIENT_LOG);
        uapi_gpio_set_val(31, GPIO_LEVEL_LOW);//SLE连接失败后关闭LED灯
        sle_remove_paired_remote_device(&g_sle_uart_remote_addr);
        sle_uart_start_scan();
    } else {
        g_sle_con_state = 0;//连接状态标志位
        osal_printk("%s status error\r\n", SLE_UART_CLIENT_LOG);
        uapi_gpio_set_val(31, GPIO_LEVEL_LOW);//SLE连接失败后关闭LED灯
    }
}

/*SLE客户端配对完成回调*/
void  sle_uart_client_sample_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    osal_printk("%s pair complete conn_id:%d, addr:%02x***%02x%02x\n", SLE_UART_CLIENT_LOG, conn_id,
                addr->addr[0], addr->addr[4], addr->addr[5]);
    if (status == 0) {
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        ssapc_exchange_info_req(0, g_sle_uart_conn_id, &info);
    }
}

/*SLE客户端连接管理回调函数注册*/
static void sle_uart_client_sample_connect_cbk_register(void)
{
    g_sle_uart_connect_cbk.connect_state_changed_cb = sle_uart_client_sample_connect_state_changed_cbk;//连接状态改变回调
    g_sle_uart_connect_cbk.pair_complete_cb =  sle_uart_client_sample_pair_complete_cbk;//配对完成回调
    sle_connection_register_callbacks(&g_sle_uart_connect_cbk);
}

/*SLE信息改变回调*/
static void sle_uart_client_sample_exchange_info_cbk(uint8_t client_id, uint16_t conn_id, ssap_exchange_info_t *param,
                                                     errcode_t status)
{
    osal_printk("%s exchange_info_cbk,pair complete client id:%d status:%d\r\n",
                SLE_UART_CLIENT_LOG, client_id, status);
    osal_printk("%s exchange mtu, mtu size: %d, version: %d.\r\n", SLE_UART_CLIENT_LOG,
                param->mtu_size, param->version);
    ssapc_find_structure_param_t find_param = { 0 };
    find_param.type = SSAP_FIND_TYPE_PROPERTY;
    find_param.start_hdl = 1;
    find_param.end_hdl = 0xFFFF;
    ssapc_find_structure(0, conn_id, &find_param);//查找服务、特征、描述符
}

/*SLE查找服务、特征、描述符回调*/
static void sle_uart_client_sample_find_structure_cbk(uint8_t client_id, uint16_t conn_id,
                                                      ssapc_find_service_result_t *service,
                                                      errcode_t status)
{
    osal_printk("%s find structure cbk client: %d conn_id:%d status: %d \r\n", SLE_UART_CLIENT_LOG,
                client_id, conn_id, status);
    osal_printk("%s find structure start_hdl:[0x%02x], end_hdl:[0x%02x], uuid len:%d\r\n", SLE_UART_CLIENT_LOG,
                service->start_hdl, service->end_hdl, service->uuid.len);
    g_sle_uart_find_service_result.start_hdl = service->start_hdl;
    g_sle_uart_find_service_result.end_hdl = service->end_hdl;
    memcpy_s(&g_sle_uart_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
}

/*SLE发现特征值回调*/
static void sle_uart_client_sample_find_property_cbk(uint8_t client_id, uint16_t conn_id,
                                                     ssapc_find_property_result_t *property, errcode_t status)
{
    osal_printk("%s sle_uart_client_sample_find_property_cbk, client id: %d, conn id: %d, operate ind: %d, "
                "descriptors count: %d status:%d property->handle %d\r\n", SLE_UART_CLIENT_LOG,
                client_id, conn_id, property->operate_indication,
                property->descriptors_count, status, property->handle);
    g_sle_uart_send_param.handle = property->handle;
    g_sle_uart_send_param.type = SSAP_PROPERTY_TYPE_VALUE;
}

/*SLE查找服务、特征、描述符完成回调*/
static void sle_uart_client_sample_find_structure_cmp_cbk(uint8_t client_id, uint16_t conn_id,
                                                          ssapc_find_structure_result_t *structure_result,
                                                          errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(structure_result);
    unused(status);

     osal_printk("%s sle_uart_client_sample_find_structure_cmp_cbk,client id:%d status:%d type:%d uuid len:%d \r\n",
                 SLE_UART_CLIENT_LOG, client_id, status, structure_result->type, structure_result->uuid.len);
}

static void sle_uart_client_sample_write_cfm_cb(uint8_t client_id, uint16_t conn_id,
                                                ssapc_write_result_t *write_result, errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(write_result);
    unused(status);
    osal_printk("%s sle_uart_client_sample_write_cfm_cb, conn_id:%d client id:%d status:%d handle:%02x type:%02x\r\n",
                SLE_UART_CLIENT_LOG, conn_id, client_id, status, write_result->handle, write_result->type);
}

/*SLE SSAP协议回调函数注册*/
static void sle_uart_client_sample_ssapc_cbk_register(ssapc_notification_callback notification_cb,
                                                      ssapc_notification_callback indication_cb)
{
    g_sle_uart_ssapc_cbk.exchange_info_cb = sle_uart_client_sample_exchange_info_cbk;
    g_sle_uart_ssapc_cbk.find_structure_cb = sle_uart_client_sample_find_structure_cbk;
    g_sle_uart_ssapc_cbk.ssapc_find_property_cbk = sle_uart_client_sample_find_property_cbk;
    g_sle_uart_ssapc_cbk.find_structure_cmp_cb = sle_uart_client_sample_find_structure_cmp_cbk;
    g_sle_uart_ssapc_cbk.write_cfm_cb = sle_uart_client_sample_write_cfm_cb;
    g_sle_uart_ssapc_cbk.notification_cb = notification_cb;
    g_sle_uart_ssapc_cbk.indication_cb = indication_cb;
    ssapc_register_callbacks(&g_sle_uart_ssapc_cbk);
}

#include "uart.h"
void sle_uart_client_low_latency_recv_data_cbk(uint16_t len, uint8_t *value)
{
    if(value == NULL || len <= 0)
    {
        return;
    }
    /*获取SLE接收到的数据*/
    if(value[0] == 0xA5 && value[len - 1] == 0x5A && len==7) //检查数据包头和尾
    {
            memcpy_s(g_sle_rx_raw_data,sizeof(g_sle_rx_raw_data),&value[1],5);
            osal_printk("%d,%d\n",(int8_t)value[3],(int8_t)value[4]);
            if(g_sle_rx_data_valid==0)g_sle_rx_data_valid = 1;
            uapi_gpio_set_val(31, GPIO_LEVEL_HIGH);//SLE通信成功后点亮LED灯   
    }
    else
    {
        uapi_uart_write(0, value, len, 0);
        osal_printk("EER\n");
        uapi_gpio_set_val(31, GPIO_LEVEL_LOW);//SLE通信失败后关闭LED灯
    }

}

void sle_uart_client_low_latency_recv_data_cbk_register(void)
{
    //osal_printk("uart recv low latency data register success\r\n");
    sle_low_latency_rx_callbacks_t cbk_func = { NULL };
    cbk_func.low_latency_rx_cb = (low_latency_general_rx_callback)sle_uart_client_low_latency_recv_data_cbk;
    sle_low_latency_rx_register_callbacks(&cbk_func);
}

/*SLE客户端初始化*/
void sle_uart_client_init(ssapc_notification_callback notification_cb, ssapc_indication_callback indication_cb)
{
    sle_uart_client_sample_seek_cbk_register();
    sle_uart_client_sample_connect_cbk_register();
    sle_uart_client_sample_ssapc_cbk_register(notification_cb, indication_cb);

    sle_uart_client_low_latency_recv_data_cbk_register();

    uapi_pin_init();
    uapi_pin_set_mode(31, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(31, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(31, GPIO_LEVEL_LOW);//设置GPIO31为高电平关闭LED灯，表示SLE尚未连接
}