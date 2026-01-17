/*
 * Copyright (c) 2024 HiSilicon Technologies CO., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "common_def.h"
#include "pinctrl.h"
#include "uart.h"
#include "soc_osal.h"
#include "app_init.h"
#include "securec.h"
#include "sle_errcode.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"
#include "sle_server_adv.h"
#include "sle_server.h"
#include "bsp_init.h"
#define OCTET_BIT_LEN 8
#define UUID_LEN_2 2
#define SEND_CAR_INFO "{TAMP_STATUE:%d,BEEP_STATUE:%d 111}\n"
#define SEND_CAR_INFO_1 "{%.1f,%.1f,%s,%d,%d,%d,%s,%s 11111111111111111}\n"
#define SEND_CAR_INFO_2 "{%s,%d,%d,%s,%d}\n"
#define MY_SEND_BUF "%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.1f,%.1f,%.1f,%.1f,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%.1f,%d,%d,%.1f,%d"

// #define MY_SEND_BUF "{isFanOpen:%s,isFanAirOpen:%s,beep_status:%s,lamp_state:%s,fan_level:%d,DoorAlertMode:%d,isPeopleAroundDoor:%s,
//                     isAlert:%s,isHumidifierOpen:%s,isDoorOpen:%s,isAirDamage:%s,isLamp_livingroomOn:%s,isLamp_bedroomOn:%s,
//                     isLamp_kitchenOn:%s,isLamp_toiletOn:%s,isCurtainOpen:%s,humidity:%.1f,temperature:%.1f,humidity2:%.1f,temperature2:%.1f,  
//                     is_Body:%s,isFire:%s,selectedMode:%d,AirQuality:%d,irData2irData:%d,irData2:%d,irData2:%d,
//                     alsData:%d,alsData2:%d,touch_key:%d,psData:%d,psData2:%d,temperatureThresholdMax:%d,ps_threshold_value:%d,
//                     als_threshold_value:%d,humidityThresholdMax:%.1f}\n"

#define TAMP_ON     1
#define TAMP_OFF    0
uint8_t flag=1;

unsigned long sle_g_msg_queue = 0;
unsigned int sle_g_msg_rev_size = sizeof(sle_msg_data_t);
/* 串口接收缓冲区大小 */
#define UART_RX_MAX 512
uint8_t g_uart_rx_buffer[UART_RX_MAX];
#define SLE_MTU_SIZE_DEFAULT 1024
#define DEFAULT_PAYLOAD_SIZE (SLE_MTU_SIZE_DEFAULT - 12) // 设置有效载荷，否则客户端接受会有问题
/* Service UUID */
#define SLE_UUID_SERVER_SERVICE 0xABCD
/* Property UUID */
#define SLE_UUID_SERVER_NTF_REPORT 0xBCDE
/* 广播ID */
#define SLE_ADV_HANDLE_DEFAULT 1
/* sle server app uuid for test */
static char g_sle_uuid_app_uuid[UUID_LEN_2] = {0x0, 0x0};
/* server notify property uuid for test */
static char g_sle_property_value[OCTET_BIT_LEN] = {0x0, 0x0, 0x0, 0x0, 0x0, 0x0};
/* sle connect acb handle */
static uint16_t g_sle_conn_hdl = 0;
/* sle server handle */
static uint8_t g_server_id = 0;
/* sle service handle */
static uint16_t g_service_handle = 0;
/* sle ntf property handle */
static uint16_t g_property_handle = 0;

#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16

static uint8_t g_sle_base[] = {0x73, 0x6C, 0x65, 0x5F, 0x74, 0x65, 0x73, 0x74};

void client_command_solve(ssaps_req_write_cb_t *write_cb_para);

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
    encode2byte_little(&out->uuid[14], u2); /* 14: index */
}
static void sle_uuid_print(sle_uuid_t *uuid)
{
    printf("[%s] ", __FUNCTION__);
    if (uuid == NULL) {
        printf("uuid is null\r\n");
        return;
    }
    if (uuid->len == UUID_16BIT_LEN) {
        printf("uuid: %02x %02x.\n", uuid->uuid[14], uuid->uuid[15]); /* 14 15: 下标 */
    } else if (uuid->len == UUID_128BIT_LEN) {
        for (size_t i = 0; i < UUID_128BIT_LEN; i++) {
            /* code */
            printf("0x%02x ", uuid->uuid[i]);
        }
    }
}

static void ssaps_mtu_changed_cbk(uint8_t server_id, uint16_t conn_id, ssap_exchange_info_t *mtu_size, errcode_t status)
{
    printf("[%s] server_id:%d, conn_id:%d, mtu_size:%d, status:%d\r\n", __FUNCTION__, server_id, conn_id,
           mtu_size->mtu_size, status);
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
    printf("[%s] server_id:%x, service_handle:%x, property_handle:%x,status:%x\r\n", __FUNCTION__, server_id,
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
    unused(status);
    printf("[%s] server_id:%x, conn_id:%x, handle:%x\r\n", __FUNCTION__, server_id, conn_id, write_cb_para->handle);
    if ((write_cb_para->length > 0) && write_cb_para->value) {
        printf("recv len:%d data: ", write_cb_para->length);
        for (uint16_t i = 0; i < write_cb_para->length; i++) {
            printf("%c", write_cb_para->value[i]);
        }
        printf("\r\n");
    }
    client_command_solve(write_cb_para);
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
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}

static errcode_t sle_uuid_server_service_add(void)
{
    errcode_t ret;
    sle_uuid_t service_uuid = {0};
    sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, 1, &g_service_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        return ERRCODE_SLE_FAIL;
    }
    return ERRCODE_SLE_SUCCESS;
}

static errcode_t sle_uuid_server_property_add(void)
{
    errcode_t ret;
    ssaps_property_info_t property = {0};
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};

    property.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    property.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_NOTIFY;
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &property.uuid);
    property.value = (uint8_t *)osal_vmalloc(sizeof(g_sle_property_value));
    if (property.value == NULL) {
        printf("[%s] property mem fail.\r\n", __FUNCTION__);
        return ERRCODE_SLE_FAIL;
    }
    if (memcpy_s(property.value, sizeof(g_sle_property_value), g_sle_property_value, sizeof(g_sle_property_value)) !=
        EOK) {
        printf("[%s] property mem cpy fail.\r\n", __FUNCTION__);
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        osal_vfree(property.value);
        return ERRCODE_SLE_FAIL;
    }
    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_USER_DESCRIPTION;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.value = ntf_value;
    descriptor.value_len = sizeof(ntf_value);

    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        osal_vfree(property.value);
        osal_vfree(descriptor.value);
        return ERRCODE_SLE_FAIL;
    }
    osal_vfree(property.value);
    return ERRCODE_SLE_SUCCESS;
}

static errcode_t sle_server_add(void)
{
    errcode_t ret;
    sle_uuid_t app_uuid = {0};

    printf("[%s] in\r\n", __FUNCTION__);
    app_uuid.len = sizeof(g_sle_uuid_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.len, g_sle_uuid_app_uuid, sizeof(g_sle_uuid_app_uuid)) != EOK) {
        return ERRCODE_SLE_FAIL;
    }
    ssaps_register_server(&app_uuid, &g_server_id);

    if (sle_uuid_server_service_add() != ERRCODE_SLE_SUCCESS) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_SLE_FAIL;
    }
    if (sle_uuid_server_property_add() != ERRCODE_SLE_SUCCESS) {
        ssaps_unregister_server(g_server_id);
        return ERRCODE_SLE_FAIL;
    }
    printf("[%s] server_id:%x, service_handle:%x, property_handle:%x\r\n", __FUNCTION__, g_server_id, g_service_handle,
           g_property_handle);
    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail, ret:%x\r\n", __FUNCTION__, ret);
        return ERRCODE_SLE_FAIL;
    }
    printf("[%s] out\r\n", __FUNCTION__);
    return ERRCODE_SLE_SUCCESS;
}

/* device通过uuid向host发送数据：report */
errcode_t sle_server_send_report_by_uuid(sle_msg_data_t msg_data)
{
    ssaps_ntf_ind_by_uuid_t param = {0};
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.start_handle = g_service_handle;
    param.end_handle = g_property_handle;
    param.value_len = msg_data.value_len;
    param.value = msg_data.value;
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &param.uuid);
    ssaps_notify_indicate_by_uuid(g_server_id, g_sle_conn_hdl, &param);
    return ERRCODE_SLE_SUCCESS;
}

/* device通过handle向host发送数据：report */
errcode_t sle_server_send_report_by_handle(sle_msg_data_t msg_data)
{
    ssaps_ntf_ind_t param = {0};
    param.handle = g_property_handle;
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.value = msg_data.value;
    param.value_len = msg_data.value_len;
    return ssaps_notify_indicate(g_server_id, g_sle_conn_hdl, &param);
}

static void sle_connect_state_changed_cbk(uint16_t conn_id,
                                          const sle_addr_t *addr,
                                          sle_acb_state_t conn_state,
                                          sle_pair_state_t pair_state,
                                          sle_disc_reason_t disc_reason)
{
    printf("[%s] conn_id:0x%02x, conn_state:0x%x, pair_state:0x%x, disc_reason:0x%x\r\n", __FUNCTION__, conn_id,
           conn_state, pair_state, disc_reason);
    printf("[%s] addr:%02x:**:**:**:%02x:%02x\r\n", __FUNCTION__, addr->addr[0], addr->addr[4]); /* 0 4: index */
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        g_sle_conn_hdl = conn_id;
        sle_set_data_len(conn_id, DEFAULT_PAYLOAD_SIZE); // 设置有效载荷
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        g_sle_conn_hdl = 0;
        sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
    }
}

static void sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    printf("[%s] conn_id:%02x, status:%x\r\n", __FUNCTION__, conn_id, status);
    printf("[%s] addr:%02x:**:**:**:%02x:%02x\r\n", __FUNCTION__, addr->addr[0], addr->addr[4]); /* 0 4: index */
}

static errcode_t sle_conn_register_cbks(void)
{
    errcode_t ret;
    sle_connection_callbacks_t conn_cbks = {0};
    conn_cbks.connect_state_changed_cb = sle_connect_state_changed_cbk;
    conn_cbks.pair_complete_cb = sle_pair_complete_cbk;
    ret = sle_connection_register_callbacks(&conn_cbks);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    return ERRCODE_SLE_SUCCESS;
}

/* 初始化uuid server */
errcode_t sle_server_init(void)
{
    errcode_t ret;

    /* 使能SLE */
    if (enable_sle() != ERRCODE_SUCC) {
        printf("sle enbale fail !\r\n");
        return ERRCODE_FAIL;
    }

    ret = sle_announce_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_announce_register_cbks fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ret = sle_conn_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_conn_register_cbks fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ret = sle_ssaps_register_cbks();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_ssaps_register_cbks fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ret = sle_server_add();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_server_add fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    ssap_exchange_info_t parameter = {0};
    parameter.mtu_size = SLE_MTU_SIZE_DEFAULT;
    parameter.version = 1;
    ssaps_set_info(g_server_id, &parameter);
    ret = sle_server_adv_init();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[%s] sle_server_adv_init fail :%x\r\n", __FUNCTION__, ret);
        return ret;
    }
    printf("[%s] init ok\r\n", __FUNCTION__);
    return ERRCODE_SLE_SUCCESS;
}

void senor_state_report(uint8_t sle_flag)
{

    uint8_t send_buf[512] = {0};
    sle_msg_data_t msg_data = {0};
    memset(send_buf, 0, sizeof(send_buf));

    if(sle_flag==1)
    {
        sprintf((char *)send_buf, MY_SEND_BUF,my_peripheral_statues.isFanOpen?true:false,my_peripheral_statues.isFanAirOpen?true:false,
        my_peripheral_statues.beep_status?true:false,my_peripheral_statues.lamp_state?true:false,my_peripheral_statues.fan_level,
        my_peripheral_statues.DoorAlertMode,my_peripheral_statues.isPeopleAroundDoor?true:false,my_peripheral_statues.isAlert?true:false,
        my_peripheral_statues.isHumidifierOpen?true:false,my_peripheral_statues.isDoorOpen?true:false,my_peripheral_statues.isAirDamage?true:false,
        my_peripheral_statues.isLamp_livingroomOn?true:false,my_peripheral_statues.isLamp_bedroomOn?true:false,my_peripheral_statues.isLamp_kitchenOn?true:false,
        my_peripheral_statues.isLamp_toiletOn?true:false,my_peripheral_statues.isCurtainOpen?true:false,
        sys_msg_data.humidity,sys_msg_data.temperature,sys_msg_data.humidity2,sys_msg_data.temperature2,
        sys_msg_data.is_Body?true:false,sys_msg_data.isFire?true:false,sys_msg_data.selectedMode,sys_msg_data.AirQuality,
        sys_msg_data.AirQuality2,sys_msg_data.irData,sys_msg_data.irData2,sys_msg_data.alsData,sys_msg_data.alsData2,
        sys_msg_data.touch_key,sys_msg_data.psData,sys_msg_data.psData2,sys_msg_data.threshold_value.temperatureThresholdMax,
        sys_msg_data.threshold_value.ps_threshold_value,sys_msg_data.threshold_value.als_threshold_value,
        sys_msg_data.threshold_value.humidityThresholdMax,come_home);

        msg_data.value = (uint8_t *)send_buf;
        msg_data.value_len = strlen((char *)send_buf);
        sle_server_send_report_by_handle(msg_data);
    }
    // else if(sle_flag==2)
    // {
    //     sprintf((char *)send_buf, SEND_CAR_INFO_2, my_peripheral_statues.lamp_state ? true : false,
    //         sys_msg_data.threshold_value.temperatureThresholdMax, sys_msg_data.threshold_value.ps_threshold_value,
    //         my_peripheral_statues.beep_status ? true : false,sys_msg_data.isFire? true : false);
    //     msg_data.value = (uint8_t *)send_buf;
    //     msg_data.value_len = strlen((char *)send_buf);
    //     sle_server_send_report_by_handle(msg_data);
    // }
    

}

void senor_state_report2(uint8_t sle_flag)
{
    uint8_t send_buf[512] = {0};
    sle_msg_data_t msg_data = {0};
    memset(send_buf, 0, sizeof(send_buf));
    if(sle_flag==2)
    {
        sprintf((char *)send_buf, SEND_CAR_INFO_2, my_peripheral_statues.lamp_state ? true : false,
            sys_msg_data.threshold_value.temperatureThresholdMax, sys_msg_data.threshold_value.ps_threshold_value,
            my_peripheral_statues.beep_status ? true : false,sys_msg_data.isFire? true : false);
        msg_data.value = (uint8_t *)send_buf;
        msg_data.value_len = strlen((char *)send_buf);
        sle_server_send_report_by_handle(msg_data);
    }
}



// /* 串口接收回调 */
// void sle_server_read_handler(const void *buffer, uint16_t length, bool error)
// {
//     unused(error);

//     sle_msg_data_t msg_data = {0};
//     void *buffer_cpy = osal_vmalloc(length);
//     if (memcpy_s(buffer_cpy, length, buffer, length) != EOK) {
//         osal_vfree(buffer_cpy);
//         return;
//     }
//     msg_data.value = (uint8_t *)buffer_cpy;
//     msg_data.value_len = length;
//     osal_msg_queue_write_copy(sle_g_msg_queue, (void *)&msg_data, sle_g_msg_rev_size, 0);
// }
// /* 串口初始化配置 */
// void app_uart_init_config(void)
// {
//     uart_buffer_config_t uart_buffer_config;
//     // uapi_pin_set_mode(CONFIG_UART_TXD_PIN, CONFIG_UART_PIN_MODE);
//     // uapi_pin_set_mode(CONFIG_UART_RXD_PIN, CONFIG_UART_PIN_MODE);
//     uapi_pin_set_mode(CONFIG_UART_TXD_PIN, 2);
//     uapi_pin_set_mode(CONFIG_UART_RXD_PIN, 2);
//     uart_attr_t attr = {
//         .baud_rate = 115200, .data_bits = UART_DATA_BIT_8, .stop_bits = UART_STOP_BIT_1, .parity = UART_PARITY_NONE};
//     uart_buffer_config.rx_buffer_size = UART_RX_MAX;
//     uart_buffer_config.rx_buffer = g_uart_rx_buffer;
//     uart_pin_config_t pin_config = {.tx_pin = S_MGPIO0, .rx_pin = S_MGPIO1, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
//     uapi_uart_deinit(CONFIG_UART_ID);
//     int res = uapi_uart_init(CONFIG_UART_ID, &pin_config, &attr, NULL, &uart_buffer_config);
//     if (res != 0) {
//         printf("uart init failed res = %02x\r\n", res);
//     }
//     if (uapi_uart_register_rx_callback(CONFIG_UART_ID, UART_RX_CONDITION_MASK_IDLE, 1, sle_server_read_handler) ==
//         ERRCODE_SUCC) {
//         printf("uart%d int mode register receive callback succ!\r\n", CONFIG_UART_ID);
//     }
// }

void client_command_solve(ssaps_req_write_cb_t *write_cb_para)
{
    if (strstr((char *)write_cb_para->value, "level1") != NULL) 
    {
        my_peripheral_statues.fan_level=1;
        uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level1);  // 打开 PWM0 通道并设置为低电平
        uapi_pwm_start(PWM2_CHANNEL);           // 启动 PWM1 通道
    }
    else if(strstr((char *)write_cb_para->value, "level2") != NULL)
    {
        my_peripheral_statues.fan_level=2;
        uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level2);  // 打开 PWM0 通道并设置为低电平
        uapi_pwm_start(PWM2_CHANNEL);           // 启动 PWM1 通道
    }
    else if(strstr((char *)write_cb_para->value, "level3") != NULL)
    {
        my_peripheral_statues.fan_level=3;
        uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level3);  // 打开 PWM0 通道并设置为低电平
        uapi_pwm_start(PWM2_CHANNEL);           // 启动 PWM1 通道
    }
    else if(strstr((char *)write_cb_para->value, "level0") != NULL)
    {
        my_peripheral_statues.fan_level=0;
        uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level0);  // 打开 PWM0 通道并设置为低电平
        uapi_pwm_start(PWM2_CHANNEL);           // 启动 PWM1 通道
    }
    else if(strstr((char *)write_cb_para->value, "DoorAlertMode_1") != NULL)
    {
        my_peripheral_statues.DoorAlertMode=1;
    }
    else if(strstr((char *)write_cb_para->value, "DoorAlertMode_0") != NULL)
    {
        my_peripheral_statues.DoorAlertMode=0;
    }
    else if(strstr((char *)write_cb_para->value, "isLamp_bedroomOn_ON") != NULL)
    {
        my_peripheral_statues.isLamp_bedroomOn=1;
        uapi_gpio_set_val(Lamp_bedroom, GPIO_LEVEL_HIGH);
    }
    else if(strstr((char *)write_cb_para->value, "isLamp_bedroomOn_OFF") != NULL)
    {
        my_peripheral_statues.isLamp_bedroomOn=0;
        uapi_gpio_set_val(Lamp_bedroom, GPIO_LEVEL_LOW);
    }
    else if(strstr((char *)write_cb_para->value, "isLamp_kitchenOn_ON") != NULL)
    {
        my_peripheral_statues.isLamp_kitchenOn=1;
        uapi_gpio_set_val(Lamp_kitchen, GPIO_LEVEL_HIGH);
    }
    else if(strstr((char *)write_cb_para->value, "isLamp_kitchenOn_OFF") != NULL)
    {
        my_peripheral_statues.isLamp_kitchenOn=0;
        uapi_gpio_set_val(Lamp_kitchen, GPIO_LEVEL_LOW);
    }
    else if(strstr((char *)write_cb_para->value, "isLamp_toiletOn_ON") != NULL)
    {
        my_peripheral_statues.isLamp_toiletOn=1;
        uapi_gpio_set_val(Lamp_toilet, GPIO_LEVEL_HIGH);
    }
    else if(strstr((char *)write_cb_para->value, "isLamp_toiletOn_OFF") != NULL)
    {
        my_peripheral_statues.isLamp_toiletOn=0;
        uapi_gpio_set_val(Lamp_toilet, GPIO_LEVEL_LOW);
    }
    else if(strstr((char *)write_cb_para->value, "isLamp_livingroomOn_ON") != NULL)
    {
        my_peripheral_statues.isLamp_livingroomOn=1;
        uapi_gpio_set_val(Lamp_livingroom, GPIO_LEVEL_HIGH);
    }
    else if(strstr((char *)write_cb_para->value, "isLamp_livingroomOn_OFF") != NULL)
    {
        my_peripheral_statues.isLamp_livingroomOn=0;
        uapi_gpio_set_val(Lamp_livingroom, GPIO_LEVEL_LOW);
    }
    else if(strstr((char *)write_cb_para->value, "OPEN_ALL_THE_LAMP") != NULL)
    {
        my_peripheral_statues.isLamp_livingroomOn=my_peripheral_statues.isLamp_bedroomOn=my_peripheral_statues.isLamp_toiletOn=my_peripheral_statues.isLamp_kitchenOn=1;
        uapi_gpio_set_val(Lamp_livingroom, GPIO_LEVEL_HIGH);
        uapi_gpio_set_val(Lamp_toilet, GPIO_LEVEL_HIGH);
        uapi_gpio_set_val(Lamp_kitchen, GPIO_LEVEL_HIGH);
        uapi_gpio_set_val(Lamp_bedroom, GPIO_LEVEL_HIGH);

    }
    else if(strstr((char *)write_cb_para->value, "CLOSE_ALL_THE_LAMP") != NULL)
    {
        my_peripheral_statues.isLamp_livingroomOn=my_peripheral_statues.isLamp_bedroomOn=my_peripheral_statues.isLamp_toiletOn=my_peripheral_statues.isLamp_kitchenOn=0;
        uapi_gpio_set_val(Lamp_livingroom, GPIO_LEVEL_LOW);
        uapi_gpio_set_val(Lamp_toilet, GPIO_LEVEL_LOW);
        uapi_gpio_set_val(Lamp_kitchen, GPIO_LEVEL_LOW);
        uapi_gpio_set_val(Lamp_bedroom, GPIO_LEVEL_LOW);
    }
    else if(strstr((char *)write_cb_para->value, "isDoorOpen_ON") != NULL)
    {
        my_peripheral_statues.isDoorOpen=1;
        open_the_door();
    }
    else if(strstr((char *)write_cb_para->value, "isDoorOpen_OFF") != NULL)
    {
        my_peripheral_statues.isDoorOpen=0;
        close_the_door();
    }
    else if(strstr((char *)write_cb_para->value, "isFanAirOpen_ON") != NULL)
    {
        my_peripheral_statues.isFanAirOpen=1;
        my_peripheral_statues.fan_level=1;
        uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level1);  // 打开 PWM0 通道并设置为低电平
        uapi_pwm_start(PWM2_CHANNEL);           // 启动 PWM1 通道

    }
    else if(strstr((char *)write_cb_para->value, "isFanAirOpen_OFF") != NULL)
    {
        my_peripheral_statues.isFanAirOpen=0;
        my_peripheral_statues.fan_level=0;
        uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level0);  // 打开 PWM0 通道并设置为低电平
        uapi_pwm_start(PWM2_CHANNEL);           // 启动 PWM1 通道
    }
    else if(strstr((char *)write_cb_para->value, "isCurtainOpen_ON") != NULL)
    {
        my_peripheral_statues.isCurtainOpen=1;
        open_the_curtain();
    }
    else if(strstr((char *)write_cb_para->value, "isCurtainOpen_OFF") != NULL)
    {
        my_peripheral_statues.isCurtainOpen=0;
        close_the_curtain();
    }
    else if(strstr((char *)write_cb_para->value, "isHumidifierOpen_ON") != NULL)
    {
        my_peripheral_statues.isHumidifierOpen=1;
        open_the_Humidifier();
    }
    else if(strstr((char *)write_cb_para->value, "isHumidifierOpen_OFF") != NULL)
    {
        my_peripheral_statues.isHumidifierOpen=0;
        close_the_Humidifier();
    }
    else if(strstr((char *)write_cb_para->value, "beep_status_ON") != NULL)
    {
        my_peripheral_statues.beep_status=1;
        uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_LOW);
    }
    else if(strstr((char *)write_cb_para->value, "beep_status_OFF") != NULL)
    {
        my_peripheral_statues.beep_status=0;
        uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_HIGH);
    }
    else if(strstr((char *)write_cb_para->value, "isFanOpen_ON") != NULL)
    {
        my_peripheral_statues.isFanOpen=1;
        open_the_air();
    }
    else if(strstr((char *)write_cb_para->value, "isFanOpen_OFF") != NULL)
    {
        my_peripheral_statues.isFanOpen=0;
        close_the_air();
    }
    else if(strstr((char *)write_cb_para->value, "selectedMode_0") != NULL)
    {
        sys_msg_data.selectedMode=0;
        my_peripheral_statues.fan_level=0;
        uapi_pwm_open(PWM2_CHANNEL, &PWM1_Level0);  // 打开 PWM0 通道并设置为低电平
        uapi_pwm_start(PWM2_CHANNEL);           // 启动 PWM1 通道
    }
    else if(strstr((char *)write_cb_para->value, "selectedMode_1") != NULL)
    {
        sys_msg_data.selectedMode=1;
    }
    else if(strstr((char *)write_cb_para->value, "selectedMode_2") != NULL)
    {
        sys_msg_data.selectedMode=2;
    }
    else if(strstr((char *)write_cb_para->value, "selectedMode_3") != NULL)
    {
        sys_msg_data.selectedMode=3;
    }
    else if (strstr((char *)write_cb_para->value, "threshold_value_ps:") != NULL) {
        char *token = (char *)write_cb_para->value; 
        token = strchr(token, ':') + 1;
        sys_msg_data.threshold_value.ps_threshold_value = (uint16_t)atof(token);
    }
    else if (strstr((char *)write_cb_para->value, "threshold_value_temp:") != NULL) {
        sys_msg_data.threshold_value.temperatureThresholdMax=32;
        // char *token = (char *)write_cb_para->value; 
        // token = strchr(token, ':') + 1;
        // sys_msg_data.threshold_value.temperatureThresholdMax = atof(token);
    }
    else if (strstr((char *)write_cb_para->value, "threshold_value_als:") != NULL) {
        char *token = (char *)write_cb_para->value; 
        token = strchr(token, ':') + 1;
        sys_msg_data.threshold_value.als_threshold_value = (uint16_t)atof(token);
    }
    else if (strstr((char *)write_cb_para->value, "threshold_value_hum:") != NULL) {
        char *token = (char *)write_cb_para->value; 
        token = strchr(token, ':') + 1;
        sys_msg_data.threshold_value.humidityThresholdMax = (float)atof(token);
    }
    else if(strstr((char *)write_cb_para->value, "emergency_ventilation") != NULL)
    {
        emergency_ventilation=1;
    }
    else if(strstr((char *)write_cb_para->value, "stop_emergency_ventilation") != NULL)
    {
        emergency_ventilation=0;
    }

    
}