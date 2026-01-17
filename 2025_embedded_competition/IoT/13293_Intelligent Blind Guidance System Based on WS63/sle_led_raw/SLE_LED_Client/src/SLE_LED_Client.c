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
#include "systick.h"
#include "i2c.h"
#include "osal_debug.h"
#include "hal_gpio.h"

#include "timer.h"
#include "tcxo.h"
#include "chip_core_irq.h"
#include "uart.h"  // 添加UART头文件
#include "../../../common/hcsr04.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "los_memory.h"
#include "los_task.h"
#include "../../../mqtt/wifi/wifi_connect.h"

#include "../../../mqtt/cjson/cjson_demo.h"

#include "../../../mqtt/mqtt_demo.h"

#define SLE_MTU_SIZE_DEFAULT 300
#define SLE_SEEK_INTERVAL_DEFAULT 100
#define SLE_SEEK_WINDOW_DEFAULT 100
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16
#define SLE_LED_CLI_TASK_PRIO 24
#define SLE_LED_CLI_STACK_SIZE 0x3000
#define BSP_LED 7

// UART配置
#define UART_BAUDRATE 38400
#define UART_DATA_BITS 3
#define UART_STOP_BITS 1
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 32

#define CONFIG_UART1_TXD_PIN 15
#define CONFIG_UART1_RXD_PIN 16
#define CONFIG_UART1_PIN_MODE 1
#define CONFIG_UART1_BUS_ID 1

#define CONFIG_UART2_TXD_PIN 8
#define CONFIG_UART2_RXD_PIN 7
#define CONFIG_UART2_PIN_MODE 2
#define CONFIG_UART2_BUS_ID 2


unsigned long g_msg_queue;
extern int led_enable;  //灯光控制

static uint8_t g_app_uart_1_rx_buff[UART_TRANSFER_SIZE] = { 0 };            // 接收缓冲区

static uint8_t g_app_uart_2_rx_buff[UART_TRANSFER_SIZE] = { 0 };            // 接收缓冲区
static uint8_t on[UART_TRANSFER_SIZE] = "on";            // 发送缓冲区
static uint8_t off[UART_TRANSFER_SIZE] = "off";            // 发送缓冲区

static uart_buffer_config_t g_app_uart_1_buffer_config = { .rx_buffer = g_app_uart_1_rx_buff,
                                                        .rx_buffer_size = UART_TRANSFER_SIZE };
static uart_buffer_config_t g_app_uart_2_buffer_config = { .rx_buffer = g_app_uart_2_rx_buff,
                                                        .rx_buffer_size = UART_TRANSFER_SIZE };

static sle_announce_seek_callbacks_t g_seek_cbk = { 0 };
static sle_connection_callbacks_t g_connect_cbk = { 0 };
static ssapc_callbacks_t g_ssapc_cbk = { 0 };
static sle_addr_t g_remote_addr = { 0 };

int motor_enable = 1;//一开始马达是震动的
float distance;
void* motor_task(const char* arg);
void motor_entry(void);

#if 0
static uint16_t                      g_client_id = 0; /* 此处使用默认的client ID 0 */
#endif
static uint16_t g_conn_id = 0;
static ssapc_find_service_result_t g_find_service_result = { 0 };

static void example_sle_start_scan(void);


static void example_led_notification_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t* data)
{
    if (data->data_len == strlen("HOU_OFF") && data->data[0] == 'H' && data->data[1] == 'O' && data->data[2] == 'U' &&
        data->data[3] == '_' && data->data[4] == 'O' && data->data[5] == 'F' && data->data[6] == 'F') {
        
        motor_enable = 0;

    }

    if (data->data_len == strlen("HOU_ON") && data->data[0] == 'H' && data->data[1] == 'O' && data->data[2] == 'U' &&
        data->data[3] == '_' && data->data[4] == 'O' && data->data[5] == 'N' ) {

            motor_enable = 1;
    }

    if (data->data_len == strlen("LED_ON") && data->data[0] == 'L' && data->data[1] == 'E' && data->data[2] == 'D' &&
        data->data[3] == '_' && data->data[4] == 'O' && data->data[5] == 'N') {
            led_enable=1;

    }

    if (data->data_len == strlen("LED_OFF") && data->data[0] == 'L' && data->data[1] == 'E' && data->data[2] == 'D' &&
        data->data[3] == '_' && data->data[4] == 'O' && data->data[5] == 'F' && data->data[6] == 'F') {
            led_enable=0;
    }


    if (data->data_len == strlen("QIAN_OFF") && data->data[0] == 'Q' && data->data[1] == 'I' && data->data[2] == 'A' &&
        data->data[3] == 'N' && data->data[4] == '_' && data->data[5] == 'O' && data->data[6] == 'F'&& data->data[7] == 'F') {

    }

    if (data->data_len == strlen("QIAN_ON") && data->data[0] == 'Q' && data->data[1] == 'I' && data->data[2] == 'A' &&
        data->data[3] == 'N' && data->data[4] == '_' && data->data[5] == 'O' && data->data[6] == 'N') {

    }

    ssapc_write_param_t param = { 0 };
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

static void example_sle_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        example_sle_start_scan();
    }
}

static void example_sle_seek_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        return;
    }
}

static void example_sle_seek_disable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        sle_connect_remote_device(&g_remote_addr);
    }
}

static uint8_t g_sle_expected_addr[SLE_ADDR_LEN] = { 0x04, 0x01, 0x06, 0x08, 0x06, 0x03 };

static void example_sle_seek_result_info_cbk(sle_seek_result_info_t* seek_result_data)
{
    if (seek_result_data == NULL) {
        PRINT("[SLE Client] seek result seek_result_data is NULL\r\n");
        return;
    }

    if (memcmp((void*)seek_result_data->addr.addr, (void*)g_sle_expected_addr, SLE_ADDR_LEN) == 0) {
        PRINT("[SLE Client] seek result find expected addr:%02x***%02x%02x\r\n", seek_result_data->addr.addr[0],
            seek_result_data->addr.addr[4], seek_result_data->addr.addr[5]);
        (void)memcpy_s(&g_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
        sle_stop_seek();
    }
}

static void example_sle_seek_cbk_register(void)
{
    g_seek_cbk.sle_enable_cb = example_sle_enable_cbk;
    g_seek_cbk.seek_enable_cb = example_sle_seek_enable_cbk;
    g_seek_cbk.seek_disable_cb = example_sle_seek_disable_cbk;
    g_seek_cbk.seek_result_cb = example_sle_seek_result_info_cbk;
}

static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
    const sle_addr_t* addr,
    sle_acb_state_t conn_state,
    sle_pair_state_t pair_state,
    sle_disc_reason_t disc_reason)
{
    PRINT("[SLE Client] conn state changed conn_id:0x%x, addr:%02x***%02x%02x\r\n", conn_id, addr->addr[0],
        addr->addr[4], addr->addr[5]);
    PRINT("[SLE Client] conn state changed disc_reason:0x%x\r\n", disc_reason);
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        if (pair_state == SLE_PAIR_NONE) {
            sle_pair_remote_device(&g_remote_addr);
        }
        g_conn_id = conn_id;
    }
}

static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t* addr, errcode_t status)
{
    PRINT("[SLE Client] pair complete conn_id:0x%x, status:0x%x, addr:%02x***%02x%02x\r\n", conn_id, status,
        addr->addr[0], addr->addr[4], addr->addr[5]);
    if (status == ERRCODE_SUCC) {
        ssap_exchange_info_t info = { 0 };
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        ssapc_exchange_info_req(1, conn_id, &info);
    }
}

static void example_sle_connect_cbk_register(void)
{
    g_connect_cbk.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    g_connect_cbk.pair_complete_cb = example_sle_pair_complete_cbk;
}

static void example_sle_exchange_info_cbk(uint8_t client_id,
    uint16_t conn_id,
    ssap_exchange_info_t* param,
    errcode_t status)
{
    PRINT("[SLE Client] pair complete client id:0x%x, status:0x%x\r\n", client_id, status);
    PRINT("[SLE Client] exchange mtu, mtu size:0x%x, version:0x%x.\r\n", param->mtu_size, param->version);
    if (status == ERRCODE_SUCC) {
        ssapc_find_structure_param_t find_param = { 0 };
        find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;
        find_param.start_hdl = 1;
        find_param.end_hdl = 0xFFFF;
        ssapc_find_structure(0, conn_id, &find_param);
    }
}

static void example_sle_find_structure_cbk(uint8_t client_id,
    uint16_t conn_id,
    ssapc_find_service_result_t* service,
    errcode_t status)
{
    PRINT("[SLE Client] find structure cbk client:0x%x conn_id:0x%x status:0x%x \r\n", client_id, conn_id, status);
    PRINT("[SLE Client] find structure start_hdl:[0x%04x], end_hdl:[0x%04x], uuid len:0x%x\r\n", service->start_hdl,
        service->end_hdl, service->uuid.len);
    if (service->uuid.len == UUID_16BIT_LEN) {
        PRINT("[SLE Client] structure uuid:[0x%02x][0x%02x]\r\n", service->uuid.uuid[14],
            service->uuid.uuid[15]);
    }
    else {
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

static void example_sle_find_structure_cmp_cbk(uint8_t client_id,
    uint16_t conn_id,
    ssapc_find_structure_result_t* structure_result,
    errcode_t status)
{
    PRINT("[SLE Client] find structure cmp cbk client id:0x%x conn_id:0x%x status:0x%x type:%d uuid len:0x%x \r\n",
        client_id, conn_id, status, structure_result->type, structure_result->uuid.len);
    if (structure_result->uuid.len == UUID_16BIT_LEN) {
        PRINT("[SLE Client] find structure cmp cbk structure uuid:[0x%02x][0x%02x]\r\n",
            structure_result->uuid.uuid[14], structure_result->uuid.uuid[15]);
    }
    else {
        for (uint8_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            PRINT("[SLE Client] find structure cmp cbk structure uuid[0x%x]:[0x%02x]\r\n", idx,
                structure_result->uuid.uuid[idx]);
        }
    }
}

static void example_sle_find_property_cbk(uint8_t client_id,
    uint16_t conn_id,
    ssapc_find_property_result_t* property,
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
            property->uuid.uuid[15]);
    }
    else if (property->uuid.len == UUID_128BIT_LEN) {
        for (uint16_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            PRINT("[SLE Client] find property cbk, uuid [0x%x]: 0x%02x.\r\n", idx, property->uuid.uuid[idx]);
        }
    }
}

static void example_sle_write_cfm_cbk(uint8_t client_id,
    uint16_t conn_id,
    ssapc_write_result_t* write_result,
    errcode_t status)
{
    PRINT("[SLE Client] write cfm cbk client id:0x%x conn_id:0x%x status:0x%x.\r\n", client_id, conn_id, status);
    PRINT("[SLE Client] write cfm cbk handle:0x%x, type:0x%x\r\n", write_result->handle, write_result->type);
}

static void example_sle_read_cfm_cbk(uint8_t client_id,
    uint16_t conn_id,
    ssapc_handle_value_t* read_data,
    errcode_t status)
{
    PRINT("[SLE Client] read cfm cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);
    PRINT("[SLE Client] read cfm cbk handle:0x%x, type:0x%x, len:0x%x\r\n", read_data->handle, read_data->type,
        read_data->data_len);
    for (uint16_t idx = 0; idx < read_data->data_len; idx++) {
        PRINT("[SLE Client] read cfm cbk[0x%x] 0x%02x\r\n", idx, read_data->data[idx]);
    }
}

static void example_sle_notification_cbk(uint8_t client_id,
    uint16_t conn_id,
    ssapc_handle_value_t* data,
    errcode_t status)
{
    PRINT("[SLE Client] notification cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);
    PRINT("[SLE Client] notification cbk handle:0x%x, type:0x%x data len:0x%x \r\n", data->handle, data->type, data->data_len);

    for (uint16_t idx = 0; idx < data->data_len; idx++) {
        PRINT("[SLE Client] notification cbk[0x%x] 0x%02x\r\n", idx, data->data[idx]);
    }

    if (status == ERRCODE_SUCC) {
        example_led_notification_cbk(client_id, conn_id, data);
    }
}

static void example_sle_indication_cbk(uint8_t client_id,
    uint16_t conn_id,
    ssapc_handle_value_t* data,
    errcode_t status)
{
    PRINT("[SLE Client] indication cbk client id:0x%x conn id:0x%x status:0x%x\r\n", client_id, conn_id, status);
    PRINT("[SLE Client] indication cbk handle:0x%x, type:0x%x data len:0x%x \r\n", data->handle, data->type,
        data->data_len);

    for (uint16_t idx = 0; idx < data->data_len; idx++) {
        PRINT("[SLE Client] indication cbk[0x%x] 0x%02x\r\n", idx, data->data[idx]);
    }
}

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

static void example_sle_start_scan(void)
{
    sle_seek_param_t param = { 0 };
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

int first_flag_sle_led_task = 1;

int delay_time;
/* 震动马达引脚定义 */
#define MOTOR_LEFT  6  // 左侧震动马达控制
#define MOTOR_MID   10  // 中间震动马达控制
#define MOTOR_RIGHT 12  // 右侧震动马达控制

void motor_Init(void)
{
    uapi_pin_set_mode(MOTOR_LEFT, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(MOTOR_LEFT, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(MOTOR_LEFT, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(MOTOR_MID, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(MOTOR_MID, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(MOTOR_MID, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(MOTOR_RIGHT, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(MOTOR_RIGHT, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(MOTOR_RIGHT, GPIO_LEVEL_LOW);
}

// UART初始化函数
static void app_uart_1_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART1_TXD_PIN, CONFIG_UART1_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART1_RXD_PIN, CONFIG_UART1_PIN_MODE);
}
static void app_uart_2_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART2_TXD_PIN, CONFIG_UART2_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART2_RXD_PIN, CONFIG_UART2_PIN_MODE);
}


static void app_uart_1_init_config(void)
{
    uart_attr_t attr = { .baud_rate = UART_BAUDRATE,
                        .data_bits = UART_DATA_BITS,
                        .stop_bits = UART_STOP_BITS,
                        .parity = UART_PARITY_BIT };

    uart_pin_config_t pin_config = { .tx_pin = S_MGPIO0, .rx_pin = S_MGPIO1, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE };
    uapi_uart_deinit(CONFIG_UART1_BUS_ID); // 重点：UART初始化前需反初始化
    int res = uapi_uart_init(CONFIG_UART1_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_1_buffer_config);
    if (res != 0) {
        printf("UART1 初始化失败,错误码 = %02x\r\n", res); // 
    }
}

static void app_uart_2_init_config(void)
{
    uart_attr_t attr = { .baud_rate = UART_BAUDRATE,
                        .data_bits = UART_DATA_BITS,
                        .stop_bits = UART_STOP_BITS,
                        .parity = UART_PARITY_BIT };

    uart_pin_config_t pin_config = { .tx_pin = S_MGPIO0, .rx_pin = S_MGPIO1, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE };
    uapi_uart_deinit(CONFIG_UART2_BUS_ID); // 重点：UART初始化前需反初始化
    int res = uapi_uart_init(CONFIG_UART2_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_2_buffer_config);
    if (res != 0) {
        printf("UART2 初始化失败,错误码 = %02x\r\n", res); // 
    }
}



// static char line1[32] = { 0 };
// static char line2[32] = { 0 };
static char line3[32] = { 0 };

float longitude, latitude;
int just_once = 1;
static int sle_led_task(const char* arg)
{
    unused(arg);
    if (first_flag_sle_led_task == 1)
    {
        osal_msleep(5000);
        // OLED_init();
        Hcsr04Init();
        motor_Init();

        // 初始化UART
        app_uart_1_init_pin();
        app_uart_1_init_config();
        app_uart_2_init_pin();
        app_uart_2_init_config();
        
        osal_printk("################## Init successed! ##################\r\n");

        first_flag_sle_led_task = 0;
    }


    example_sle_seek_cbk_register();
    example_sle_connect_cbk_register();
    example_sle_ssapc_cbk_register();


     if (sle_announce_seek_register_callbacks(&g_seek_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle announce seek register callbacks fail !\r\n");
        
    }

    if (sle_connection_register_callbacks(&g_connect_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle connection register callbacks fail !\r\n");
        
    }

    if (ssapc_register_callbacks(&g_ssapc_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle ssapc register callbacks !\r\n");
        
    }

    if (enable_sle() != ERRCODE_SUCC) {
        PRINT("[SLE Client] sle enbale fail !\r\n");
        return -1;
    }

    while (1)
    {
        osal_msleep(20);

        // 检查串口接收

        //GPS模块串口UART1
        if (uapi_uart_read(CONFIG_UART1_BUS_ID, g_app_uart_1_rx_buff, 20, 0) > 0) 
        {
            osal_printk("####################[%s]####################\r\n", g_app_uart_1_rx_buff);
            
            
            if (sscanf((const char *)g_app_uart_1_rx_buff, "%f %f", &longitude, &latitude) == 2) {
                sprintf(line3, "经度:%.5f 纬度%.5f", longitude, latitude);
                osal_printk("####################%s####################\r\n", line3);
            } else {
                osal_printk("Error: Failed to parse GPS data\n");
            }

                // 新增：清空接收缓冲区
            // memset(g_app_uart_rx_buff, 0, UART_TRANSFER_SIZE);  // 关键添加
        }

        //语音模块串口UART2
        if (led_enable==1) 
        {
            uapi_uart_write(CONFIG_UART2_BUS_ID, on, UART_TRANSFER_SIZE, 0);
            osal_printk("#################### send finish! ####################\r\n");
            // led_enable=0;
            just_once=1;
        }
        if(led_enable==0 && just_once==1)
        {
            uapi_uart_write(CONFIG_UART2_BUS_ID, off, UART_TRANSFER_SIZE, 0);
            osal_printk("#################### send finish! ####################\r\n");
            just_once=0;

        }

        if (uapi_uart_read(CONFIG_UART2_BUS_ID, g_app_uart_2_rx_buff, 20, 0) > 0) {
            osal_printk("################## UART%d received = %s ##################\r\n", CONFIG_UART2_BUS_ID, g_app_uart_2_rx_buff); 
            osal_printk("\r\n"); 
            int temp = g_app_uart_2_rx_buff[0];

            if (temp == 49) {
                motor_enable = 0;  // 关闭马达
            }
        }

        DistanceData_t distance;
        int delay_time_left, delay_time_mid, delay_time_right;

        distance = GetDistances();

        // 计算各方向延迟时间
        delay_time_left  = (int)distance.left * 80;
        delay_time_mid   = (int)distance.middle * 80;
        delay_time_right = (int)distance.right * 80;


        if (motor_enable==1 ) {

            // 控制左侧马达
            uapi_gpio_set_val(MOTOR_LEFT, GPIO_LEVEL_HIGH);
            osal_msleep(500);
            uapi_gpio_set_val(MOTOR_LEFT, GPIO_LEVEL_LOW);
            osal_msleep(delay_time_left > 1100 ? 1100 : delay_time_left);

            // 控制中间马达
            uapi_gpio_set_val(MOTOR_MID, GPIO_LEVEL_HIGH);
            osal_msleep(500);
            uapi_gpio_set_val(MOTOR_MID, GPIO_LEVEL_LOW);
            osal_msleep(delay_time_mid > 1100 ? 1100 : delay_time_mid);

            // 控制右侧马达
            uapi_gpio_set_val(MOTOR_RIGHT, GPIO_LEVEL_HIGH);
            osal_msleep(500);
            uapi_gpio_set_val(MOTOR_RIGHT, GPIO_LEVEL_LOW);
            osal_msleep(delay_time_right > 1100 ? 1100 : delay_time_right);

        } 
        else {
            // 禁用所有马达
            uapi_gpio_set_val(MOTOR_LEFT, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(MOTOR_MID, GPIO_LEVEL_LOW);
            uapi_gpio_set_val(MOTOR_RIGHT, GPIO_LEVEL_LOW);
        }

        }
        return 0;
    }  

    static void sle_client_entry(void)
    {
        osal_task* task_sle_client;
        uint32_t ret;
        osal_kthread_lock();
        task_sle_client = osal_kthread_create((osal_kthread_handler)sle_led_task, 0, "SLELedClientTask", SLE_LED_CLI_STACK_SIZE);
        ret = osal_kthread_set_priority(task_sle_client, 5);
        if (ret != OSAL_SUCCESS) {
            printf("create SLELedClientTask failed .\n");
        }


        ret = osal_msg_queue_create("name", MSG_QUEUE_SIZE, &g_msg_queue, 0, MSG_MAX_LEN);
        if (ret != OSAL_SUCCESS) {
            printf("create queue failure!,error:%x\n", ret);
        }
        printf("create the queue success! queue_id = %d\n", g_msg_queue);
        osal_task *task_handle = NULL;
        osal_task *env_task_handle = NULL;
        osal_kthread_lock();
        task_handle = osal_kthread_create((osal_kthread_handler)mqtt_task, 0, "MqttDemoTask", 0x4000);
        if (task_handle != NULL) {
            osal_kthread_set_priority(task_handle, 24);
            osal_kfree(task_handle);
        }
        env_task_handle =
            osal_kthread_create((osal_kthread_handler)environment_task, 0, "EnvDemoTask", 0x4000);
        if (env_task_handle != NULL) {
            osal_kthread_set_priority(env_task_handle, 24);
            osal_kfree(env_task_handle);
        }



        osal_kthread_unlock();
    }

    app_run(sle_client_entry);