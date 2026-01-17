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
#include "soc_osal.h"
#include "securec.h"
#include "product.h"
#include "bts_le_gap.h"
#include "uart.h"
#include "pinctrl.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_02_client_multi_conn.h"
#include "app_init.h"
#include <sle_errcode.h>
#include "hal_bsp_ssd1306/hal_bsp_ssd1306.h"
#include "gpio.h"

#define SLE_MTU_SIZE_DEFAULT 512
#define SLE_SEEK_INTERVAL_DEFAULT 100
#define SLE_SEEK_WINDOW_DEFAULT 100
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16


///////////////////////////////////////////////////////
#define DEBOUNCE_DELAY_MS 20

// 定义按钮引脚
//#define BUTTON_1_PIN S_MGPIO1
#define BUTTON_2_PIN S_MGPIO11

#ifndef PIN_MODE_INPUT
#define PIN_MODE_INPUT 0
#endif
///////////////////////////////////////////////////////////


#define SLE_SERVER_NAME "sle_test"

unsigned long g_msg_queue = 0;
unsigned int g_msg_rev_size = sizeof(msg_data_t);
/* 串口接收缓冲区大小 */
#define UART_RX_MAX 1024
uint8_t uart_rx_buffer[UART_RX_MAX];

int received_smoke = 0;
int received_temperature = 0;
int received_flame = 0;

static ssapc_find_service_result_t g_sle_find_service_result = {0};
static sle_announce_seek_callbacks_t g_sle_uart_seek_cbk = {0};
static sle_connection_callbacks_t g_sle_uart_connect_cbk = {0};
static ssapc_callbacks_t g_sle_uart_ssapc_cbk = {0};
static sle_addr_t g_sle_remote_addr = {0};
ssapc_write_param_t g_sle_send_param = {0};

// 连接的设备
#define SLE_CLIENT_MAX_CON 4
typedef struct server_conn {
    /* data */
    uint16_t g_sle_conn_id;
    uint8_t conn_stat;
    unsigned char device_type;
} device_info;
// 记录已连接的设备
device_info sle_conn_device[SLE_CLIENT_MAX_CON] = {0};

uint16_t g_sle_conn_num = 0;

// 新增互斥锁
osMutexId_t oled_mutex = NULL;

// 防止 I2C 重复初始化
static bool i2c_initialized = false;

// 初始化OLED
void oled_init_display(void)
{
    osMutexAttr_t attr = {0};
    attr.name = "oled_mutex";
    attr.attr_bits = osMutexRecursive; // 支持递归锁
    oled_mutex = osMutexNew(&attr);

    // 防止重复初始化
    if (i2c_initialized) {
        return;
    }

    if (!ssd1306_init()) {
        printf("OLED init failed!\r\n");
        return;
    }

    i2c_initialized = true;
    ssd1306_cls();
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_0, "BearPi OLED OK", TEXT_SIZE_16);

}

void oled_update_display(void)
{
    static int last_smoke = -1;
    static int last_temperature = -1;
    static int last_flame = -1;

    // 只有数据变化时才更新
    if (received_smoke == last_smoke && received_temperature == last_temperature && received_flame == last_flame) {
        return;
    }

    last_smoke = received_smoke;
    last_temperature = received_temperature;
    last_flame = received_flame;

    char buffer[32];

    // 加锁防止 I2C 冲突
    if (oled_mutex != NULL) {
        osStatus_t status = osMutexAcquire(oled_mutex, osWaitForever);
        if (status != osOK) {
            printf("Failed to acquire OLED mutex! Status: %d\r\n", status);
            return;
        }
    }

    // 清空三行
    //ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, "                ", TEXT_SIZE_16);
    //ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, "                ", TEXT_SIZE_16);
    //ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, "                ", TEXT_SIZE_16);

    ssd1306_cls();
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_0, "BearPi OLED OK", TEXT_SIZE_16);

    // 显示烟雾浓度
    snprintf(buffer, sizeof(buffer), "Smoke:%d  ", received_smoke);
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, buffer, TEXT_SIZE_16);

    // 显示火焰状态
    char flame_buffer[20]; // 用于存储火焰状态字符串
    if (received_flame == 1) {
        strncpy(flame_buffer, "Flame:Yes  ", sizeof(flame_buffer) - 1);
    } else {
        strncpy(flame_buffer, "Flame:No  ", sizeof(flame_buffer) - 1);
    }
    flame_buffer[sizeof(flame_buffer) - 1] = '\0'; // 确保字符串以 null 结尾

    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, flame_buffer, TEXT_SIZE_16);

    // 显示温度
    snprintf(buffer, sizeof(buffer), "Temp:%dC  ", received_temperature);
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, buffer, TEXT_SIZE_16);

    if (oled_mutex != NULL) {
        osMutexRelease(oled_mutex);
    }
}


static void *oled_task(void *arg)
{
    unused(arg);
    oled_init_display(); // 初始化OLED
    while (1) {
        oled_update_display(); // 刷新显示
        osal_msleep(1000);     // 每秒刷新一次
    }
    return NULL;
}

/* 开启扫描 */
void sle_start_scan(void)
{
    sle_seek_param_t param = {0};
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
/* 星闪协议栈使能回调 */
static void sle_client_sle_enable_cbk(errcode_t status)
{
    unused(status);
    printf("sle enable.\r\n");
    sle_start_scan();
}
/* 扫描使能回调函数 */
static void sle_client_seek_enable_cbk(errcode_t status)
{
    if (status != 0) {
        printf("[%s] status error\r\n", __FUNCTION__);
    }
}
/* 返回扫描结果回调 */
static void sle_client_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data != NULL) {
        if (g_sle_conn_num < SLE_CLIENT_MAX_CON) {
            if (strstr((const char *)seek_result_data->data, SLE_SERVER_NAME) != NULL) { // 名称对比成功
                printf("[seek_result_info_cbk] scan data : "); // 打印扫描到的设备名称 hex
                for (uint8_t i = 0; i < seek_result_data->data_length; i++) {
                    printf("0x%X ", seek_result_data->data[i]);
                }
                printf("\r\n");

                memcpy_s(&g_sle_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr,
                         sizeof(sle_addr_t)); // 扫描到目标设备，将目标设备的名字拷贝到g_sle_remote_addr
                sle_stop_seek();
            }
        }
    }
}
/* 扫描关闭回调函数 */
static void sle_client_seek_disable_cbk(errcode_t status)
{
    if (status != 0) {
        printf("[%s] status error = %x\r\n", __FUNCTION__, status);
    } else {
        // printf("[sle_client_seek_disable_cbk] : ");
        sle_connect_remote_device(&g_sle_remote_addr); // 发送连接请求
    }
}
/* 扫描注册初始化函数 */
static void sle_client_seek_cbk_register(void)
{
    g_sle_uart_seek_cbk.sle_enable_cb = sle_client_sle_enable_cbk;
    g_sle_uart_seek_cbk.seek_enable_cb = sle_client_seek_enable_cbk;
    g_sle_uart_seek_cbk.seek_result_cb = sle_client_seek_result_info_cbk;
    g_sle_uart_seek_cbk.seek_disable_cb = sle_client_seek_disable_cbk;
    sle_announce_seek_register_callbacks(&g_sle_uart_seek_cbk);
}
/* 连接状态改变回调 */
static void sle_client_connect_state_changed_cbk(uint16_t conn_id,
                                                 const sle_addr_t *addr,
                                                 sle_acb_state_t conn_state,
                                                 sle_pair_state_t pair_state,
                                                 sle_disc_reason_t disc_reason)
{
    unused(addr);
    unused(pair_state);
    printf("[connect_state_changed] disc_reason:0x%x\r\n", disc_reason);

    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        for (uint8_t i = 0; i < SLE_CLIENT_MAX_CON; i++) {
            if (sle_conn_device[i].conn_stat == 0) { // 判断设备列表离线标号
                sle_conn_device[i].g_sle_conn_id = conn_id;
                sle_conn_device[i].conn_stat = 1;
                sle_conn_device[i].device_type = addr->addr[5];

                ssap_exchange_info_t info = {0};
                info.mtu_size = SLE_MTU_SIZE_DEFAULT;
                info.version = 1;
                ssapc_exchange_info_req(0, sle_conn_device[i].g_sle_conn_id, &info);
                g_sle_conn_num++;
                break;
            }
        }
        if (g_sle_conn_num < SLE_CLIENT_MAX_CON) {
            sle_start_scan();
            printf("sle_start_scan\n ");
        } else {
            sle_stop_seek();
            printf("device full\n ");
        }

    } else if (conn_state == SLE_ACB_STATE_NONE) {
        printf(" SLE_ACB_STATE_NONE\r\n");
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        for (uint8_t j = 0; j < SLE_CLIENT_MAX_CON; j++) {
            if (sle_conn_device[j].device_type == addr->addr[5] && sle_conn_device[j].conn_stat == 1) {
                sle_conn_device[j].conn_stat = 0;
                sle_conn_device[j].device_type = 0;
                g_sle_conn_num--;

                sle_start_scan();
                break;
            }
        }

    } else {
        printf(" status error\r\n");
    }
    // sle_start_seek();
}
/* 配对完成回调 */
void sle_client_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    unused(status);
    printf("[%s] conn_id:%d, state:%d,addr:%02x***%02x%02x\n", __FUNCTION__, conn_id, status, addr->addr[0],
           addr->addr[4], addr->addr[5]); /* 0 14 15: addr */
    if (status == 0) {
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        ssapc_exchange_info_req(0, sle_conn_device[g_sle_conn_num].g_sle_conn_id, &info);
    }
}
/* 连接注册初始化函数 */
static void sle_client_connect_cbk_register(void)
{
    g_sle_uart_connect_cbk.connect_state_changed_cb = sle_client_connect_state_changed_cbk;
    g_sle_uart_connect_cbk.pair_complete_cb = sle_client_pair_complete_cbk;
    sle_connection_register_callbacks(&g_sle_uart_connect_cbk);
}
/* 更新mtu回调 */
static void sle_client_exchange_info_cbk(uint8_t client_id,
                                         uint16_t conn_id,
                                         ssap_exchange_info_t *param,
                                         errcode_t status)
{
    printf("[%s] pair complete client id:%d status:%d\r\n", __FUNCTION__, client_id, status);
    printf("[%s] mtu size: %d, version: %d.\r\n", __FUNCTION__, param->mtu_size, param->version);
    ssapc_find_structure_param_t find_param = {0};
    find_param.type = SSAP_FIND_TYPE_PROPERTY;
    find_param.start_hdl = 1;
    find_param.end_hdl = 0xFFFF;
    ssapc_find_structure(0, conn_id, &find_param);
}
/* 发现服务回调 */
static void sle_client_find_structure_cbk(uint8_t client_id,
                                          uint16_t conn_id,
                                          ssapc_find_service_result_t *service,
                                          errcode_t status)
{
    printf("[%s] client: %d conn_id:%d status: %d \r\n", __FUNCTION__, client_id, conn_id, status);
    printf("[%s] find structure start_hdl:[0x%02x], end_hdl:[0x%02x], uuid len:%d\r\n", __FUNCTION__,
           service->start_hdl, service->end_hdl, service->uuid.len);
    g_sle_find_service_result.start_hdl = service->start_hdl;
    g_sle_find_service_result.end_hdl = service->end_hdl;
    memcpy_s(&g_sle_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
}
/* 发现特征回调 */
static void sle_client_find_property_cbk(uint8_t client_id,
                                         uint16_t conn_id,
                                         ssapc_find_property_result_t *property,
                                         errcode_t status)
{
    printf(
        "[%s] client id: %d, conn id: %d, operate ind: %d, "
        "descriptors count: %d status:%d property->handle %d\r\n",
        __FUNCTION__, client_id, conn_id, property->operate_indication, property->descriptors_count, status,
        property->handle);
    g_sle_send_param.handle = property->handle;
    g_sle_send_param.type = SSAP_PROPERTY_TYPE_VALUE;
}
/* 发现特征完成回调 */
static void sle_client_find_structure_cmp_cbk(uint8_t client_id,
                                              uint16_t conn_id,
                                              ssapc_find_structure_result_t *structure_result,
                                              errcode_t status)
{
    unused(conn_id);
    printf("[%s] client id:%d status:%d type:%d uuid len:%d \r\n", __FUNCTION__, client_id, status,
           structure_result->type, structure_result->uuid.len);
}
/* 收到写响应回调 */
static void sle_client_write_cfm_cbk(uint8_t client_id,
                                     uint16_t conn_id,
                                     ssapc_write_result_t *write_result,
                                     errcode_t status)
{
    printf("[%s] conn_id:%d client id:%d status:%d handle:%02x type:%02x\r\n", __FUNCTION__, conn_id, client_id, status,
           write_result->handle, write_result->type);
}




/* 收到通知回调 */
void sle_notification_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status)
{
    unused(status);
    printf("[%s] server_id:%x, conn_id:%x, handle:%x\r\n", __FUNCTION__, client_id, conn_id, data->handle);
    if ((data->data_len > 0) && data->data) {
        // 以十六进制格式打印接收到的数据
        printf("recv len:%d data (hex): ", data->data_len);
        for (uint16_t i = 0; i < data->data_len; i++) {
            printf("%02x ", data->data[i]);
        }
        printf("\r\n");

        char data_u[UART_RX_MAX];
        if (data->data_len < UART_RX_MAX) {
            memcpy(data_u, data->data, data->data_len);
            data_u[data->data_len] = '\0'; // 确保字符串以空字符结尾

            // 跳过前两个字符 + 空格，读取 "275,30,0" 部分
            if (sscanf(data_u + 3, "%d,%d,%d", &received_smoke, &received_temperature, &received_flame) == 3) {
                printf("Parsed: Smoke=%d, Temp=%d, Flame=%d\n", received_smoke, received_temperature, received_flame);
            } else {
                printf("Failed to parse data: %s\n", data_u + 3);
            }
        }

        ssapc_write_param_t send_param = {0};
        send_param.handle = g_sle_send_param.handle;
        send_param.type = SSAP_PROPERTY_TYPE_VALUE;
        send_param.data_len = data->data_len;
        send_param.data = data->data;

        // 发送数据给另一个服务端
        ssapc_write_cmd(0, 0, &send_param);
        printf("Data sent to another server (conn_id: %x)\n", 0);

    }
}

// 创建OLED任务入口
static void create_oled_task(void)
{
    osThreadAttr_t attr;
    attr.name = "OLEDTask";
    attr.stack_size = 0x2000;
    attr.priority = osPriorityNormal;
    if (osThreadNew((osThreadFunc_t)oled_task, NULL, &attr) == NULL) {
        printf("Create OLED task failed.\r\n");
    }
}

/* 收到指示回调 */
void sle_indication_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status)
{
    unused(client_id);
    unused(conn_id);
    unused(status);
    printf("recv len:%d data: ", data->data_len);
    for (uint16_t i = 0; i < data->data_len; i++) {
        printf("%c", data->data[i]);
    }
    printf("\r\n");
}

static void sle_client_ssapc_cbk_register(void)
{
    g_sle_uart_ssapc_cbk.exchange_info_cb = sle_client_exchange_info_cbk;
    g_sle_uart_ssapc_cbk.find_structure_cb = sle_client_find_structure_cbk;
    g_sle_uart_ssapc_cbk.ssapc_find_property_cbk = sle_client_find_property_cbk;
    g_sle_uart_ssapc_cbk.find_structure_cmp_cb = sle_client_find_structure_cmp_cbk;
    g_sle_uart_ssapc_cbk.write_cfm_cb = sle_client_write_cfm_cbk;
    g_sle_uart_ssapc_cbk.notification_cb = sle_notification_cbk;
    g_sle_uart_ssapc_cbk.indication_cb = sle_indication_cbk;
    ssapc_register_callbacks(&g_sle_uart_ssapc_cbk);
}

void sle_client_init(void)
{
    osal_msleep(500); /* 500: 延时 */
    printf("sle enable.\r\n");
    sle_client_seek_cbk_register();
    sle_client_connect_cbk_register();
    sle_client_ssapc_cbk_register();
    if (enable_sle() != ERRCODE_SUCC) {
        printf("sle enbale fail !\r\n");
    }
}

static void *sle_client_task(char *arg)
{
    unused(arg);
    app_uart_init_config();
    sle_client_init();
    uint8_t send_id = 0;
    while (1) {
        msg_data_t msg_data = {0};
        int msg_ret = osal_msg_queue_read_copy(g_msg_queue, &msg_data, &g_msg_rev_size, OSAL_WAIT_FOREVER);
        if (msg_ret != OSAL_SUCCESS) {
            printf("msg queue read copy fail.");
            if (msg_data.value != NULL) {
                osal_vfree(msg_data.value);
            }
        }
        if (msg_data.value != NULL) {
            ssapc_write_param_t *sle_uart_send_param = &g_sle_send_param;
            sle_uart_send_param->data_len = msg_data.value_len - 3;
            sle_uart_send_param->data = msg_data.value + 3;
            send_id = atoi((const char *)msg_data.value);
            printf("send_id: %d\n", send_id);
            ssapc_write_cmd(0, sle_conn_device[send_id].g_sle_conn_id, sle_uart_send_param);
        }
    }
    return NULL;
}
static void sle_client_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    int ret = osal_msg_queue_create("sle_msg", g_msg_rev_size, &g_msg_queue, 0, g_msg_rev_size);
    if (ret != OSAL_SUCCESS) {
        printf("create queue failure!,error:%x\n", ret);
    }

    task_handle =
        osal_kthread_create((osal_kthread_handler)sle_client_task, 0, "sle_client_task", SLE_SERVER_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_SERVER_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();

    create_oled_task(); // 启动OLED任务
}

/* Run the sle_uart_entry. */
app_run(sle_client_entry);

/* 串口接收回调 */
void sle_uart_client_read_handler(const void *buffer, uint16_t length, bool error)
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

/////////////////////////////////修改/////////////////////////////
// 按钮中断处理函数
// static void button_1_isr(void)
// {
//     osal_msleep(DEBOUNCE_DELAY_MS); // 消抖延时
//     if (uapi_gpio_get_val(BUTTON_1_PIN) == 0) { // 确认是按下状态
//         msg_data_t msg_data = {0};
//         const char *button1_msg = "1:Button1Pressed";
//         uint16_t msg_len = strlen(button1_msg);
//         void *buffer_cpy = osal_vmalloc(msg_len);
//         if (buffer_cpy == NULL) {
//             return;
//         }
//         if (memcpy_s(buffer_cpy, msg_len, button1_msg, msg_len) != EOK) {
//             osal_vfree(buffer_cpy);
//             return;
//         }
//         msg_data.value = (uint8_t *)buffer_cpy;
//         msg_data.value_len = msg_len;
//         osal_msg_queue_write_copy(g_msg_queue, (void *)&msg_data, g_msg_rev_size, 0);
//     }
// }

static void button_2_isr(void)
{
    osal_msleep(DEBOUNCE_DELAY_MS); // 消抖延时
    if (uapi_gpio_get_val(BUTTON_2_PIN) == 0) { // 确认是按下状态
        msg_data_t msg_data = {0};
        const char *button2_msg = "00 b2";
        uint16_t msg_len = strlen(button2_msg);
        void *buffer_cpy = osal_vmalloc(msg_len);
        if (buffer_cpy == NULL) {
            return;
        }
        if (memcpy_s(buffer_cpy, msg_len, button2_msg, msg_len) != EOK) {
            osal_vfree(buffer_cpy);
            return;
        }
        msg_data.value = (uint8_t *)buffer_cpy;
        msg_data.value_len = msg_len;
        osal_msg_queue_write_copy(g_msg_queue, (void *)&msg_data, g_msg_rev_size, 0);
    }
}
//////////////////////////////////////////////////////////

/* 串口初始化配置 */
void app_uart_init_config(void)
{
    uart_buffer_config_t uart_buffer_config;
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, CONFIG_UART_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, CONFIG_UART_PIN_MODE);

    // 初始化按钮引脚
    //uapi_pin_set_mode(BUTTON_1_PIN, PIN_MODE_INPUT);
    uapi_pin_set_mode(BUTTON_2_PIN, PIN_MODE_INPUT);

    uart_attr_t attr = {
        .baud_rate = 115200, .data_bits = UART_DATA_BIT_8, .stop_bits = UART_STOP_BIT_1, .parity = UART_PARITY_NONE};
    uart_buffer_config.rx_buffer_size = SLE_MTU_SIZE_DEFAULT;
    uart_buffer_config.rx_buffer = uart_rx_buffer;
    uart_pin_config_t pin_config = {.tx_pin = S_MGPIO0, .rx_pin = S_MGPIO1, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
    uapi_uart_deinit(CONFIG_UART_ID);
    int res = uapi_uart_init(CONFIG_UART_ID, &pin_config, &attr, NULL, &uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }
    if (uapi_uart_register_rx_callback(CONFIG_UART_ID, UART_RX_CONDITION_MASK_IDLE, 1, sle_uart_client_read_handler) ==
        ERRCODE_SUCC) {
        printf("uart%d int mode register receive callback succ!\r\n", CONFIG_UART_ID);
    }

    // int ret = uapi_gpio_register_isr_func(BUTTON_1_PIN, 2, (gpio_callback_t)button_1_isr);
    // if (ret != ERRCODE_SUCC) {
    //     printf("Button 1 interrupt registration failed! Error code: %d\r\n", ret);
    // }
    int ret = uapi_gpio_register_isr_func(BUTTON_2_PIN, 2, (gpio_callback_t)button_2_isr);
    if (ret != ERRCODE_SUCC) {
        printf("Button 2 interrupt registration failed! Error code: %d\r\n", ret);
    }
}