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

/*该程序的运行逻辑（顺序）：
1. 系统启动后，通过`app_run`宏调用`example_sle_led_client_entry`，创建任务线程。
2. 在任务线程中，先延时5秒，然后注册各种回调函数（扫描、连接、SSAP客户端）。
3. 使能SLE，使能成功后触发扫描（在`example_sle_enable_cbk`中）。
4. 扫描过程中，当发现预期地址的设备时，停止扫描并连接该设备。
5. 连接建立后，启动配对过程。
6. 配对成功后，交换MTU信息。
7. MTU交换成功后，查找服务结构。
8. 当收到通知数据（如"RLED_ON"）时，控制对应的LED灯亮或灭，并将数据写回服务器（回显）。
*/

#include "securec.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "../inc/SLE_LED_Client.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"

#include "debug_print.h"
#include "pinctrl.h"
#include "gpio.h"
#include "hal_gpio.h"

#include "adc.h"
#include "adc_porting.h"
#include "tcxo.h"

#include "i2c.h"
#include "osal_debug.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"

#define BSP_LED 7                  
#define BSP_LED1 13 
#define BSP_LED2 10 
#define BSP_LED3 9 
 
#define DELAY_5000MS                   5000
#define CYCLES                          10
#define ADC_TASK_PRIO                   23
#define ADC_TASK_STACK_SIZE             0x1000

#define SLE_MTU_SIZE_DEFAULT 300
#define SLE_SEEK_INTERVAL_DEFAULT 100
#define SLE_SEEK_WINDOW_DEFAULT 100
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16

static sle_announce_seek_callbacks_t g_seek_cbk = {0};
static sle_connection_callbacks_t g_connect_cbk = {0};
static ssapc_callbacks_t g_ssapc_cbk = {0};
static sle_addr_t g_remote_addr = {0};
#if 0
static uint16_t                      g_client_id = 0; /* 此处使用默认的client ID 0 */
#endif
static uint16_t g_conn_id = 0;
static ssapc_find_service_result_t g_find_service_result = {0};
static uint16_t destination = 1;
static uint16_t start = 1;

static void example_sle_start_scan(void);

static void gpio_init(void){
    uapi_pin_set_mode(7, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(7, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(10, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(10, GPIO_DIRECTION_OUTPUT);
}

static void gpio_forward(void){
    uapi_gpio_set_val(7, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(10, GPIO_LEVEL_HIGH);
}

static void gpio_stop(void){
    uapi_gpio_set_val(7, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(10, GPIO_LEVEL_LOW);
}

//处理接收到的数据，根据数据控制LED亮灭
static void example_led_notification_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data)
{
    if (data->data_len == strlen("A") ){
        if(data->data[0]=='A' && start == 1){
            osal_printk("ONE PASS \r\n");
            gpio_forward();
        }
        else if(data->data[0]=='B' && start == 2){
            osal_printk("TWO PASS \r\n");
            gpio_forward();
        }
        else if(data->data[0]=='C' && start == 3){
            osal_printk("THREE PASS \r\n");
            gpio_forward();
        }
        else if(data->data[0]=='D' && start == 4){
            osal_printk("FOUR PASS \r\n");
            gpio_forward();
        }
        else if(data->data[0]=='E' && start == 5){
            osal_printk("FIVE PASS \r\n");
            gpio_forward();
        }
        else{
            gpio_stop();
        }
    }
   
    (void)osal_msleep(50);
    ssapc_write_param_t param = {0};
    param.handle = g_find_service_result.start_hdl;
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.data_len = data->data_len;

    param.data = osal_vmalloc(param.data_len);
    if (param.data == NULL) {
        PRINT("[SLE Client] write req mem fail\r\n");
        return;
    }

    if (memcpy_s(param.data, param.data_len, data, data->data_len) != EOK) {
        PRINT("[SLE Client] write req memcpy fail\r\n");
        osal_vfree(param.data);
        return;
    }

    if (ssapc_write_req(client_id, conn_id, &param) != ERRCODE_SUCC) {
        PRINT("[SLE Client] write req fail\r\n");
        osal_vfree(param.data);
        return;
    }

    osal_vfree(param.data);
    return;
}


//sle使能后的回调函数。若使能成功，则开始扫描。
static void example_sle_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        example_sle_start_scan();
    }
}

//开始扫描后的回调函数，目前无用，即空函数
static void example_sle_seek_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        return;
    }
}

/*
func:停止扫描后的回调函数。若停止扫描成功，则连接远程设备。
参数：status，用于表示扫描成功后的结果状态
*/
static void example_sle_seek_disable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        sle_connect_remote_device(&g_remote_addr);
    }
}

/*
作用：处理扫描结果。当扫描到预期地址（`g_sle_expected_addr`）的设备时，保存该设备地址并停止扫描。
参数：`seek_result_data` 指向扫描结果数据
*/
static uint8_t g_sle_expected_addr[SLE_ADDR_LEN] = {0x04, 0x01, 0x06, 0x08, 0x06, 0x03};

static void example_sle_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data == NULL) {
        PRINT("[SLE Client] seek result seek_result_data is NULL\r\n");
        return;
    }

    if (memcmp((void *)seek_result_data->addr.addr, (void *)g_sle_expected_addr, SLE_ADDR_LEN) == 0) {
        PRINT("[SLE Client] seek result find expected addr:%02x***%02x%02x\r\n", seek_result_data->addr.addr[0],
              seek_result_data->addr.addr[4], seek_result_data->addr.addr[5]);
        (void)memcpy_s(&g_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
        sle_stop_seek();
    }
}

/*
作用：注册扫描相关的回调函数（包括使能、开始扫描、停止扫描、扫描结果）。
*/
static void example_sle_seek_cbk_register(void)
{
    g_seek_cbk.sle_enable_cb = example_sle_enable_cbk;
    g_seek_cbk.seek_enable_cb = example_sle_seek_enable_cbk;
    g_seek_cbk.seek_disable_cb = example_sle_seek_disable_cbk;
    g_seek_cbk.seek_result_cb = example_sle_seek_result_info_cbk;
}


/*
作用：连接状态改变的回调函数。当连接建立后，如果未配对，则启动配对过程，并保存连接ID。
参数：`conn_id` 是连接ID，`addr` 是设备地址，`conn_state` 是连接状态，`pair_state` 是配对状态，`disc_reason` 是断开原因。
*/
static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
                                                  const sle_addr_t *addr,
                                                  sle_acb_state_t conn_state,
                                                  sle_pair_state_t pair_state,
                                                  sle_disc_reason_t disc_reason)
{
    PRINT("[SLE Client] conn state changed conn_id:0x%x, addr:%02x***%02x%02x\r\n", conn_id, addr->addr[0],
          addr->addr[4], addr->addr[5]); /* 0 4 5: addr index */
    PRINT("[SLE Client] conn state changed disc_reason:0x%x\r\n", disc_reason);
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        if (pair_state == SLE_PAIR_NONE) {
            sle_pair_remote_device(&g_remote_addr);
        }
        g_conn_id = conn_id;
    }
}


/*
作用：配对完成的回调函数。如果配对成功，则交换MTU信息。
参数：`conn_id` 是连接ID，`addr` 是设备地址，`status` 是配对操作的状态。
*/
static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    PRINT("[SLE Client] pair complete conn_id:0x%x, status:0x%x, addr:%02x***%02x%02x\r\n", conn_id, status,
          addr->addr[0], addr->addr[4], addr->addr[5]); /* 0 4 5: addr index */
    if (status == ERRCODE_SUCC) {
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        ssapc_exchange_info_req(1, conn_id, &info); /* 此处没有使用默认的client ID 0 */
    }
}

/*
作用：注册连接相关的回调函数（连接状态改变、配对完成）。
*/
static void example_sle_connect_cbk_register(void)
{
    g_connect_cbk.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    g_connect_cbk.pair_complete_cb = example_sle_pair_complete_cbk;
}

/*
作用：交换信息（MTU）完成的回调函数。如果成功，则开始查找服务。
参数：`client_id` 是客户端ID，`conn_id` 是连接ID，`param` 是交换的信息（包含MTU大小和版本），`status` 是操作状态。
*/
static void example_sle_exchange_info_cbk(uint8_t client_id,
                                          uint16_t conn_id,
                                          ssap_exchange_info_t *param,
                                          errcode_t status)
{
    PRINT("[SLE Client] pair complete client id:0x%x, status:0x%x\r\n", client_id, status);
    PRINT("[SLE Client] exchange mtu, mtu size:0x%x, version:0x%x.\r\n", param->mtu_size, param->version);
    if (status == ERRCODE_SUCC) {
        ssapc_find_structure_param_t find_param = {0};
        find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;
        find_param.start_hdl = 1;
        find_param.end_hdl = 0xFFFF;
        ssapc_find_structure(0, conn_id, &find_param); /* 此处使用默认的client ID 0 */
    }
}

/*
作用：查找服务结构的回调函数。保存找到的服务信息（起始句柄、结束句柄和UUID）。
参数：`client_id` 是客户端ID，`conn_id` 是连接ID，`service` 是找到的服务信息，`status` 是操作状态。
*/
static void example_sle_find_structure_cbk(uint8_t client_id,
                                           uint16_t conn_id,
                                           ssapc_find_service_result_t *service,
                                           errcode_t status)
{
    PRINT("[SLE Client] find structure cbk client:0x%x conn_id:0x%x status:0x%x \r\n", client_id, conn_id, status);
    PRINT("[SLE Client] find structure start_hdl:[0x%04x], end_hdl:[0x%04x], uuid len:0x%x\r\n", service->start_hdl,
          service->end_hdl, service->uuid.len);
    if (service->uuid.len == UUID_16BIT_LEN) {
        PRINT("[SLE Client] structure uuid:[0x%02x][0x%02x]\r\n", service->uuid.uuid[14],
              service->uuid.uuid[15]); /* 14 15: uuid index */
    } else {
        for (uint8_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            PRINT("[SLE Client] structure uuid[0x%x]:[0x%02x]\r\n", idx, service->uuid.uuid[idx]);
        }
    }

    if (status == ERRCODE_SUCC) {
        g_find_service_result.start_hdl = service->start_hdl;
        g_find_service_result.end_hdl = service->end_hdl;
        memcpy_s(&g_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
    }
}

/*
作用：查找服务结构完成的回调函数。打印找到的结构信息（UUID等）。
参数：`client_id` 是客户端ID，`conn_id` 是连接ID，`structure_result` 是找到的结构信息，`status` 是操作状态。
*/
static void example_sle_find_structure_cmp_cbk(uint8_t client_id,
                                               uint16_t conn_id,
                                               ssapc_find_structure_result_t *structure_result,
                                               errcode_t status)
{
    PRINT("[SLE Client] find structure cmp cbk client id:0x%x conn_id:0x%x status:0x%x type:%d uuid len:0x%x \r\n",
          client_id, conn_id, status, structure_result->type, structure_result->uuid.len);
    if (structure_result->uuid.len == UUID_16BIT_LEN) {
        PRINT("[SLE Client] find structure cmp cbk structure uuid:[0x%02x][0x%02x]\r\n",
              structure_result->uuid.uuid[14], structure_result->uuid.uuid[15]); /* 14 15: uuid index */
    } else {
        for (uint8_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            PRINT("[SLE Client] find structure cmp cbk structure uuid[0x%x]:[0x%02x]\r\n", idx,
                  structure_result->uuid.uuid[idx]);
        }
    }
}

/*
作用：查找属性的回调函数。打印属性信息（操作指示、句柄、描述符数量、UUID等）。
参数：`client_id` 是客户端ID，`conn_id` 是连接ID，`property` 是找到的属性信息，`status` 是操作状态。
*/
static void example_sle_find_property_cbk(uint8_t client_id,
                                          uint16_t conn_id,
                                          ssapc_find_property_result_t *property,
                                          errcode_t status)
{
    PRINT(
        "[SLE Client] find property cbk, client id:0x%x, conn id:0x%x, operate ind:0x%x, handle:0x%x"
        "descriptors count:0x%x status:0x%x.\r\n",
        client_id, conn_id, property->operate_indication, property->handle, property->descriptors_count, status);
    for (uint16_t idx = 0; idx < property->descriptors_count; idx++) {
        PRINT("[SLE Client] find property cbk, descriptors type [0x%x]: 0x%02x.\r\n", idx,
              property->descriptors_type[idx]);
    }
    if (property->uuid.len == UUID_16BIT_LEN) {
        PRINT("[SLE Client] find property cbk, uuid: 0x%02x 0x%02x.\r\n", property->uuid.uuid[14],
              property->uuid.uuid[15]); /* 14 15: uuid index */
    } else if (property->uuid.len == UUID_128BIT_LEN) {
        for (uint16_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            PRINT("[SLE Client] find property cbk, uuid [0x%x]: 0x%02x.\r\n", idx, property->uuid.uuid[idx]);
        }
    }
}

/*
作用：写操作确认的回调函数。打印写操作的结果（状态、句柄和类型）。
参数：`client_id` 是客户端ID，`conn_id` 是连接ID，`write_result` 是写操作结果，`status` 是操作状态。
*/
static void example_sle_write_cfm_cbk(uint8_t client_id,
                                      uint16_t conn_id,
                                      ssapc_write_result_t *write_result,
                                      errcode_t status)
{
    PRINT("[SLE Client] write cfm cbk client id:0x%x conn_id:0x%x status:0x%x.\r\n", client_id, conn_id, status);
    PRINT("[SLE Client] write cfm cbk handle:0x%x, type:0x%x\r\n", write_result->handle, write_result->type);
}

/*
作用：读操作确认的回调函数。打印读到的数据（句柄、类型、数据长度和数据内容）。
参数：`client_id` 是客户端ID，`conn_id` 是连接ID，`read_data` 是读取的数据，`status` 是操作状态。
*/
static void example_sle_read_cfm_cbk(uint8_t client_id,
                                     uint16_t conn_id,
                                     ssapc_handle_value_t *read_data,
                                     errcode_t status)
{
    PRINT("[SLE Client] read cfm cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);
    PRINT("[SLE Client] read cfm cbk handle:0x%x, type:0x%x, len:0x%x\r\n", read_data->handle, read_data->type,
          read_data->data_len);
    for (uint16_t idx = 0; idx < read_data->data_len; idx++) {
        PRINT("[SLE Client] read cfm cbk[0x%x] 0x%02x\r\n", idx, read_data->data[idx]);
    }
}

/*
作用：处理通知数据的回调函数。打印通知数据，并调用`example_led_notification_cbk`函数来控制LED。
参数：`client_id` 是客户端ID，`conn_id` 是连接ID，`data` 是通知数据，`status` 是操作状态。
*/
static void example_sle_notification_cbk(uint8_t client_id,
                                         uint16_t conn_id,
                                         ssapc_handle_value_t *data,
                                         errcode_t status)
{
    PRINT("[SLE Client] notification cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);

    PRINT("[SLE Client] notification cbk handle:0x%x, type:0x%x data len:0x%x \r\n", data->handle, data->type,
          data->data_len);

    for (uint16_t idx = 0; idx < data->data_len; idx++) {
        PRINT("[SLE Client] notification cbk[0x%x] 0x%02x\r\n", idx, data->data[idx]);
    }

    if (status == ERRCODE_SUCC) {
        example_led_notification_cbk(client_id, conn_id, data);
    }
}

/*
作用：处理指示数据的回调函数。打印指示数据（指示需要确认）。
参数：`client_id` 是客户端ID，`conn_id` 是连接ID，`data` 是指示数据，`status` 是操作状态。
*/
static void example_sle_indication_cbk(uint8_t client_id,
                                       uint16_t conn_id,
                                       ssapc_handle_value_t *data,
                                       errcode_t status)
{
    PRINT("[SLE Client] indication cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);

    PRINT("[SLE Client] indication cbk handle:0x%x, type:0x%x data len:0x%x \r\n", data->handle, data->type,
          data->data_len);

    for (uint16_t idx = 0; idx < data->data_len; idx++) {
        PRINT("[SLE Client] indication cbk[0x%x] 0x%02x\r\n", idx, data->data[idx]);
    }
}

/*
作用：注册SSAP客户端相关的回调函数（交换信息、查找服务、查找属性、写确认、读确认、通知、指示等）。
*/
static void example_sle_ssapc_cbk_register(void)
{
    g_ssapc_cbk.exchange_info_cb = example_sle_exchange_info_cbk;
    g_ssapc_cbk.find_structure_cb = example_sle_find_structure_cbk;
    g_ssapc_cbk.find_structure_cmp_cb = example_sle_find_structure_cmp_cbk;
    g_ssapc_cbk.ssapc_find_property_cbk = example_sle_find_property_cbk;
    g_ssapc_cbk.write_cfm_cb = example_sle_write_cfm_cbk;
    g_ssapc_cbk.read_cfm_cb = example_sle_read_cfm_cbk;

    g_ssapc_cbk.notification_cb = example_sle_notification_cbk;
    g_ssapc_cbk.indication_cb = example_sle_indication_cbk;
}


/*
作用：配置扫描参数并启动扫描。
*/
static void example_sle_start_scan(void)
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

/*
作用：SLE LED客户端任务主函数。初始化SLE客户端，注册回调函数，并使能SLE。
流程：延时5秒等待SLE初始化，然后注册回调，使能SLE（使能成功后会在回调中触发扫描）
*/
static int example_sle_led_client_task(const char *arg)
{
    unused(arg);

    (void)osal_msleep(5000); /* 延时5s，等待SLE初始化完毕 */
    gpio_init();

    PRINT("[SLE Client] try enable.\r\n");
    
    example_sle_seek_cbk_register();
    example_sle_connect_cbk_register();
    example_sle_ssapc_cbk_register();
    if (sle_announce_seek_register_callbacks(&g_seek_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle announce seek register callbacks fail !\r\n");
        return -1;
    }

    if (sle_connection_register_callbacks(&g_connect_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle connection register callbacks fail !\r\n");
        return -1;
    }

    if (ssapc_register_callbacks(&g_ssapc_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle ssapc register callbacks !\r\n");
        return -1;
    }

    if (enable_sle() != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle enbale fail !\r\n");
        return -1;
    }
   
    return 0;
}

#define SLE_LED_CLI_TASK_PRIO 24
#define SLE_LED_CLI_STACK_SIZE 0x2000

static void *adc_task(const char *arg)
{
    unused(arg);
    osal_printk("start adc sample\r\n");
    uapi_adc_init(ADC_CLOCK_NONE);
    uint8_t adc_channel = 1;
    uint16_t voltage = 0;
    uint16_t is_ok_d = 0;
    uint16_t is_ok_s = 0;
    while (1) {
        adc_port_read(adc_channel, &voltage);
        osal_printk("voltage: %d mv\r\n", voltage);
        if (voltage>500 && voltage<600)
        {
            destination++;
            if (is_ok_d == 1)
            {
                /* code */
                destination = 1;
                is_ok_d = 0;
            }
            
            if (destination == 5)
            {
                is_ok_d = 1;
            }
            osal_printk("destination:%d \r\n",destination);
            
            
        }
        if (voltage>900 && voltage<1000)
        {
            start++;
            if (is_ok_s == 1)
            {
                /* code */
                start = 1;
                is_ok_s = 0;
            }
            
            if (start == 5)
            {
                is_ok_s = 1;
            }
            osal_printk("start:%d \r\n",start);
            
        }
        
        osal_msleep(DELAY_5000MS);
    }
    /* 当前测量的电压值和实际值可能有较大差别，请确认是否有分压电阻，如果有分压电阻，则差别符合预期 */
    uapi_adc_deinit();

    return NULL;
}

/*
作用：创建SLE LED客户端任务线程。
*/
static void example_sle_led_client_entry(void)
{
    osal_task *sle_task_handle = NULL;
    osal_task *adc_task_handle = NULL;

    osal_kthread_lock();
    sle_task_handle = osal_kthread_create((osal_kthread_handler)example_sle_led_client_task, 0, "SLELedClientTask",
                                      SLE_LED_CLI_STACK_SIZE);
    if (sle_task_handle != NULL) {
        osal_kthread_set_priority(sle_task_handle, SLE_LED_CLI_TASK_PRIO);
        osal_kfree(sle_task_handle);
    }

    adc_task_handle = osal_kthread_create((osal_kthread_handler)adc_task, 0, "AdcTask", ADC_TASK_STACK_SIZE);
    if (adc_task_handle != NULL) {
        osal_kthread_set_priority(adc_task_handle, ADC_TASK_PRIO);
    }
    osal_kthread_unlock();
}


/* Run the example_sle_led_client_entry. */
app_run(example_sle_led_client_entry);