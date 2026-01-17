/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2022. All rights reserved.
 *
 * Description: SLE private service register sample of client.
 */
#include "securec.h"
#include "soc_osal.h"
#include "app_init.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_uuid_client.h"
#include "MQTTClient.h"
#include <time.h>
#include "cmsis_os2.h" 

extern MQTTClient client;
void publish(MQTTClient client, char *topic, char *payload);
int mqtt_init(void);

#undef THIS_FILE_ID
#define THIS_FILE_ID BTH_GLE_SAMPLE_UUID_CLIENT

#define SLE_MTU_SIZE_DEFAULT        300
#define SLE_SEEK_INTERVAL_DEFAULT   100
#define SLE_SEEK_WINDOW_DEFAULT     100
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16

#define SLE_SCAN_INTERVAL_MS 60000 // 1分钟
#define SLE_SCAN_DURATION_MS 11000 // 11秒

sle_announce_seek_callbacks_t g_seek_cbk = {0};
sle_connection_callbacks_t    g_connect_cbk = {0};
ssapc_callbacks_t             g_ssapc_cbk = {0};
sle_addr_t                    g_remote_addr = {0};
uint16_t                      g_conn_id = 0;
ssapc_find_service_result_t   g_find_service_result = {0};


void sle_sample_sle_enable_cbk(errcode_t status)
{
    if (status == 0) {
        sle_start_scan();
    }
}

void sle_sample_seek_enable_cbk(errcode_t status)
{
    if (status == 0) {
        return;
    }
}

void sle_sample_seek_disable_cbk(errcode_t status)
{
    if (status == 0) {
        sle_connect_remote_device(&g_remote_addr);
    }
}


// 只打印扫描到的设备mac和rssi
void sle_sample_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data != NULL) {
        osal_printk("[sle scan] mac: %02x:%02x:%02x:%02x:%02x:%02x, rssi: %d\n",
            seek_result_data->addr.addr[0], seek_result_data->addr.addr[1], seek_result_data->addr.addr[2],
            seek_result_data->addr.addr[3], seek_result_data->addr.addr[4], seek_result_data->addr.addr[5],
            seek_result_data->rssi);
             // 新增：上报到云端
        char msg[256];
        char time_str[32];
        time_t now = time(NULL);
        struct tm *tm_now = gmtime(&now);
        strftime(time_str, sizeof(time_str), "%Y%m%dT%H%M%SZ", tm_now);

        char mac_str[32];
        snprintf(mac_str, sizeof(mac_str), "%02X:%02X:%02X:%02X:%02X:%02X",
            seek_result_data->addr.addr[0], seek_result_data->addr.addr[1], seek_result_data->addr.addr[2],
            seek_result_data->addr.addr[3], seek_result_data->addr.addr[4], seek_result_data->addr.addr[5]);

        snprintf(msg, sizeof(msg),
            "{"
                "\"services\": [{"
                    "\"serviceId\": \"RSSI\","
                    "\"properties\": {"
                        "\"时间\": \"%s\","
                        "\"rssi\": %d,"
                        "\"MAC地址\": \"%s\""
                    "}"
                "}]"
            "}", time_str, seek_result_data->rssi, mac_str);

        publish(client, "$oc/devices/683be53632771f177b3d9e9c_test_4/sys/properties/report", msg);
    }
}

// 持续扫描，不再定时停止
void sle_start_scan()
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

void sle_sample_seek_cbk_register(void)
{
    g_seek_cbk.sle_enable_cb = NULL;
    g_seek_cbk.seek_enable_cb = NULL;
    g_seek_cbk.seek_disable_cb = NULL;
    g_seek_cbk.seek_result_cb = sle_sample_seek_result_info_cbk;
}

void sle_client_init()
{
     mqtt_init(); // 新增：初始化MQTT连接
    sle_sample_seek_cbk_register();
    sle_announce_seek_register_callbacks(&g_seek_cbk);
    enable_sle();
    // 启动扫描（不再使用定时器）
    sle_start_scan();
}

#define SLE_UUID_CLIENT_TASK_PRIO 26
#define SLE_UUID_CLIENT_STACK_SIZE 0x2000

static void sle_uuid_client_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle= osal_kthread_create((osal_kthread_handler)sle_client_init, 0, "sle_gatt_client",
        SLE_UUID_CLIENT_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UUID_CLIENT_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* Run the app entry. */
app_run(sle_uuid_client_entry);