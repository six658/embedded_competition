/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: BLE UART Server Source. \n
 *
 * History: \n
 * 2023-07-26, Create file. \n
 */
#include "osal_addr.h"
#include "osal_debug.h"
#include "soc_osal.h"
#include "product.h"
#include "securec.h"
#include "errcode.h"
#include "uart.h"
#include "bts_def.h"
// #include "bts_device_manager.h"
#include "bts_gatt_stru.h"
#include "bts_gatt_server.h"
#include "bts_le_gap.h"
#include "ble_uart_server_adv.h"
#include "ble_uart_server.h"
#include "pinctrl.h"
#include "gpio.h"
#include "pwm.h"
#include "cmsis_os2.h"
#include <string.h>
#include "i2c.h"

/* uart gatt server id */
#define BLE_UART_SERVER_ID 			1
/* uart ble connect id */
#define BLE_SINGLE_LINK_CONNECT_ID 	1
/* octets of 16 bits uart */
#define UART16_LEN 					2
/* invalid attribute handle */
#define INVALID_ATT_HDL 			0
/* invalid server ID */
#define INVALID_SERVER_ID 			0

#define BLE_UART_SERVER_LOG "[ble uart server]"
#define BLE_UART_SERVER_ERROR "[ble uart server error]"
#define BLE_UART_SERVICE_NUM 3

static uint16_t g_ble_uart_conn_id;
static uint8_t g_ble_uart_name_value[] = { 'b', 'l', 'e', '_', 'u', 'a', 'r', 't', '\0' };
static uint8_t g_uart_server_app_uuid[] = { 0x00, 0x00 };
static uint8_t g_ble_uart_server_addr[] = { 0x11, 0x22, 0x33, 0x44, 0x55, 0x66 };
static uint8_t g_server_id = INVALID_SERVER_ID;
static uint8_t g_connection_state = 0;
static uint16_t g_notify_indicate_handle = 0;
static uint8_t g_service_num = 0;

#define GAS_SENSOR_PIN      0   // 气体传感器输入
#define PWM_FAN_PIN         2   // 风扇PWM控制引脚
#define PWM_FAN_CHANNEL     2   // PWM通道2
#define GPIO3_PIN           3
#define GPIO6_PIN           6
#define GPIO10_PIN          10
#define DETECTION_PERIOD_MS 100
#define PWM_GPIO5_PIN      5    // GPIO5
#define PWM_GPIO5_CHANNEL  5    // PWM通道5
#define GPIO13_PIN         13
#define GPIO14_PIN         14

typedef enum {
    GAS_NORMAL = 0,
    GAS_ALARM = 1
} GasSensorState;

// ========== AHT20 温湿度采集相关宏定义和函数整合 ===========
#define CONFIG_I2C_MASTER_BUS_ID 1
#define CONFIG_I2C_SCL_MASTER_PIN 16   // SCL: GPIO16, mode 2
#define CONFIG_I2C_SDA_MASTER_PIN 15   // SDA: GPIO15, mode 2
#define I2C_MASTER_PIN_MODE 2
#define I2C_SET_BAUDRATE 400000
#define I2C_MASTER_ADDR 0x0

#define AHT20_I2C_ADDR 0x38
#define AHT20_CMD_RESET 0xBA
#define AHT20_CMD_CALIBRATION 0xBE
#define AHT20_CMD_CALIBRATION_ARG0 0x08
#define AHT20_CMD_CALIBRATION_ARG1 0x00
#define AHT20_CMD_TRIGGER 0xAC
#define AHT20_CMD_TRIGGER_ARG0 0x33
#define AHT20_CMD_TRIGGER_ARG1 0x00
#define AHT20_CMD_STATUS 0x71

#define AHT20_STATUS_BUSY_MASK 0x80
#define AHT20_STATUS_CALI_MASK 0x08
#define AHT20_MAX_RETRY 10
#define AHT20_STATUS_RESPONSE_MAX 6
#define AHT20_RESOLUTION (1 << 20)

static void app_i2c_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, I2C_MASTER_PIN_MODE);
    uapi_pin_set_pull(CONFIG_I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(CONFIG_I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);
}

static int aht20_write(uint8_t *data, uint32_t len)
{
    i2c_data_t i2c_data = {0};
    i2c_data.send_buf = data;
    i2c_data.send_len = len;
    return uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, AHT20_I2C_ADDR, &i2c_data);
}

static int aht20_read(uint8_t *data, uint32_t len)
{
    i2c_data_t i2c_data = {0};
    i2c_data.receive_buf = data;
    i2c_data.receive_len = len;
    return uapi_i2c_master_read(CONFIG_I2C_MASTER_BUS_ID, AHT20_I2C_ADDR, &i2c_data);
}

static int aht20_reset(void)
{
    uint8_t cmd = AHT20_CMD_RESET;
    return aht20_write(&cmd, 1);
}

static int aht20_calibrate(void)
{
    uint8_t status_cmd = AHT20_CMD_STATUS;
    uint8_t status[1] = {0};
    int ret;
    ret = aht20_write(&status_cmd, 1);
    if (ret != 0) return -1;
    ret = aht20_read(status, 1);
    if (ret != 0) return -2;
    if ((status[0] & AHT20_STATUS_BUSY_MASK) || ((status[0] & AHT20_STATUS_CALI_MASK) == 0)) {
        aht20_reset();
        osDelay(20);
        uint8_t cal_cmd[3] = {AHT20_CMD_CALIBRATION, AHT20_CMD_CALIBRATION_ARG0, AHT20_CMD_CALIBRATION_ARG1};
        aht20_write(cal_cmd, 3);
        osDelay(40);
        ret = aht20_write(&status_cmd, 1);
        if (ret != 0) return -3;
        ret = aht20_read(status, 1);
        if (ret != 0) return -4;
        if ((status[0] & AHT20_STATUS_CALI_MASK) == 0) {
            return -5;
        }
    }
    return 0;
}

static int aht20_start_measure(void)
{
    uint8_t cmd[3] = {AHT20_CMD_TRIGGER, AHT20_CMD_TRIGGER_ARG0, AHT20_CMD_TRIGGER_ARG1};
    return aht20_write(cmd, 3);
}

static int aht20_get_measure(float *temp, float *humi)
{
    uint8_t buffer[AHT20_STATUS_RESPONSE_MAX] = {0};
    int ret, i;
    for (i = 0; i < AHT20_MAX_RETRY; i++) {
        ret = aht20_read(buffer, sizeof(buffer));
        if (ret != 0) return -1;
        if ((buffer[0] & AHT20_STATUS_BUSY_MASK) == 0) break;
        osDelay(10);
    }
    if (i == AHT20_MAX_RETRY) return -2;
    uint32_t humi_raw = buffer[1];
    humi_raw = (humi_raw << 8) | buffer[2];
    humi_raw = (humi_raw << 4) | ((buffer[3] & 0xF0) >> 4);
    *humi = humi_raw / (float)AHT20_RESOLUTION * 100.0f;
    uint32_t temp_raw = buffer[3] & 0x0F;
    temp_raw = (temp_raw << 8) | buffer[4];
    temp_raw = (temp_raw << 8) | buffer[5];
    *temp = temp_raw / (float)AHT20_RESOLUTION * 200.0f - 50.0f;
    return 0;
}

/* 将uint16的uuid数字转化为bt_uuid_t */
static void bts_data_to_uuid_len2(uint16_t uuid_data, bt_uuid_t *out_uuid)
{
    out_uuid->uuid_len = UART16_LEN;
    out_uuid->uuid[0] = (uint8_t)(uuid_data >> 8); /* 8: octet bit num */
    out_uuid->uuid[1] = (uint8_t)(uuid_data);
}

/* 设置注册服务时的name */
void ble_uart_set_device_name_value(const uint8_t *name, const uint8_t len)
{
    size_t len_name = sizeof(g_ble_uart_name_value);
    if (memcpy_s(g_ble_uart_name_value, len_name, name, len) != EOK) {
        osal_printk("%s memcpy name fail\n", BLE_UART_SERVER_ERROR);
    }
}

/* 创建服务 */
static void ble_uart_add_service(void)
{
    bt_uuid_t uart_service_uuid = { 0 };
    bts_data_to_uuid_len2(BLE_UART_UUID_SERVER_SERVICE, &uart_service_uuid);
    gatts_add_service(BLE_UART_SERVER_ID, &uart_service_uuid, true);
}

/* 添加uart发送服务的所有特征和描述符 */
static void ble_uart_add_tx_characters_and_descriptors(uint8_t server_id, uint16_t srvc_handle)
{
    osal_printk("%s TX characters:%d srv_handle:%d \n", BLE_UART_SERVER_LOG, server_id, srvc_handle);
    bt_uuid_t characters_uuid = { 0 };
    uint8_t characters_value[] = { 0x12, 0x34 };
    bts_data_to_uuid_len2(BLE_UART_CHARACTERISTIC_UUID_TX, &characters_uuid);
    gatts_add_chara_info_t character;
    character.chara_uuid = characters_uuid;
    character.properties = GATT_CHARACTER_PROPERTY_BIT_NOTIFY | GATT_CHARACTER_PROPERTY_BIT_READ;
    character.permissions = GATT_ATTRIBUTE_PERMISSION_READ | GATT_ATTRIBUTE_PERMISSION_WRITE;
    character.value_len = sizeof(characters_value);
    character.value = characters_value;
    gatts_add_characteristic(server_id, srvc_handle, &character);
    osal_printk("%s characters_uuid:%2x %2x\n", BLE_UART_SERVER_LOG, characters_uuid.uuid[0], characters_uuid.uuid[1]);

    static uint8_t ccc_val[] = { 0x01, 0x00 }; // notify
    bt_uuid_t ccc_uuid = { 0 };
    bts_data_to_uuid_len2(BLE_UART_CLIENT_CHARACTERISTIC_CONFIGURATION, &ccc_uuid);
    gatts_add_desc_info_t descriptor;
    descriptor.desc_uuid = ccc_uuid;
    descriptor.permissions = GATT_ATTRIBUTE_PERMISSION_READ | GATT_CHARACTER_PROPERTY_BIT_WRITE |
        GATT_ATTRIBUTE_PERMISSION_WRITE;
    descriptor.value_len = sizeof(ccc_val);
    descriptor.value = ccc_val;
    gatts_add_descriptor(server_id, srvc_handle, &descriptor);
    osal_printk("%s ccc_uuid:%2x %2x\n", BLE_UART_SERVER_LOG, characters_uuid.uuid[0], characters_uuid.uuid[1]);
}

/* 添加uart接收服务的所有特征和描述符 */
static void ble_uart_add_rx_characters_and_descriptors(uint8_t server_id, uint16_t srvc_handle)
{
    osal_printk("%s RX characters:%d srv_handle: %d \n", BLE_UART_SERVER_LOG, server_id, srvc_handle);
    bt_uuid_t characters_uuid = { 0 };
    uint8_t characters_value[] = { 0x12, 0x34 };
    bts_data_to_uuid_len2(BLE_UART_CHARACTERISTIC_UUID_RX, &characters_uuid);
    gatts_add_chara_info_t character;
    character.chara_uuid = characters_uuid;
    character.properties = GATT_CHARACTER_PROPERTY_BIT_READ | GATT_CHARACTER_PROPERTY_BIT_WRITE_NO_RSP;
    character.permissions = GATT_ATTRIBUTE_PERMISSION_READ | GATT_ATTRIBUTE_PERMISSION_WRITE;
    character.value_len = sizeof(characters_value);
    character.value = characters_value;
    gatts_add_characteristic(server_id, srvc_handle, &character);
    osal_printk("%s characters_uuid:%2x %2x\n", BLE_UART_SERVER_LOG, characters_uuid.uuid[0], characters_uuid.uuid[1]);

    bt_uuid_t ccc_uuid = { 0 };
    /* uart client characteristic configuration value for test */
    static uint8_t ccc_val[] = { 0x00, 0x00 };
    bts_data_to_uuid_len2(BLE_UART_CLIENT_CHARACTERISTIC_CONFIGURATION, &ccc_uuid);
    gatts_add_desc_info_t descriptor;
    descriptor.desc_uuid = ccc_uuid;
    descriptor.permissions = GATT_ATTRIBUTE_PERMISSION_READ | GATT_ATTRIBUTE_PERMISSION_WRITE;
    descriptor.value_len = sizeof(ccc_val);
    descriptor.value = ccc_val;
    gatts_add_descriptor(server_id, srvc_handle, &descriptor);
    osal_printk("%s ccc_uuid:%2x %2x\n", BLE_UART_SERVER_LOG, characters_uuid.uuid[0], characters_uuid.uuid[1]);
}

bool bts_uart_compare_uuid(bt_uuid_t *uuid1, bt_uuid_t *uuid2)
{
    if (uuid1->uuid_len != uuid2->uuid_len) {
        return false;
    }
    if (memcmp(uuid1->uuid, uuid2->uuid, uuid1->uuid_len) != 0) {
        return false;
    }
    return true;
}

/* 服务添加回调 */
static void ble_uart_server_service_add_cbk(uint8_t server_id, bt_uuid_t *uuid, uint16_t handle, errcode_t status)
{
    osal_printk("%s add characters_and_descriptors cbk service:%d, srv_handle:%d, uuid_len:%d, status:%d, uuid:",
                BLE_UART_SERVER_LOG, server_id, handle, uuid->uuid_len, status);
    for (int8_t i = 0; i < uuid->uuid_len; i++) {
        osal_printk("%02x ", uuid->uuid[i]);
    }
    osal_printk("\n");
    ble_uart_add_tx_characters_and_descriptors(server_id, handle);
    ble_uart_add_rx_characters_and_descriptors(server_id, handle);
    gatts_start_service(server_id, handle);
}

/* 特征添加回调 */
static void ble_uart_server_characteristic_add_cbk(uint8_t server_id, bt_uuid_t *uuid, uint16_t service_handle,
                                                   gatts_add_character_result_t *result, errcode_t status)
{
    osal_printk("%s add character cbk service:%d service_hdl: %d char_hdl: %d char_val_hdl: %d uuid_len: %d \n",
                BLE_UART_SERVER_LOG, server_id, service_handle, result->handle, result->value_handle, uuid->uuid_len);
    osal_printk("uuid:");
    for (int8_t i = 0; i < uuid->uuid_len; i++) {
        osal_printk("%02x ", uuid->uuid[i]);
    }
    bt_uuid_t characters_cbk_uuid = { 0 };
    bts_data_to_uuid_len2(BLE_UART_CHARACTERISTIC_UUID_TX, &characters_cbk_uuid);
    characters_cbk_uuid.uuid_len = uuid->uuid_len;
    if (bts_uart_compare_uuid(uuid, &characters_cbk_uuid)) {
        g_notify_indicate_handle = result->value_handle;
    }
    osal_printk("%s status:%d indicate_handle:%d\n", BLE_UART_SERVER_LOG, status, g_notify_indicate_handle);
}

/* 描述符添加回调 */
static void ble_uart_server_descriptor_add_cbk(uint8_t server_id, bt_uuid_t *uuid, uint16_t service_handle,
                                               uint16_t handle, errcode_t status)
{
    osal_printk("%s service:%d service_hdl: %d desc_hdl: %d uuid_len: %d \n",
                BLE_UART_SERVER_LOG, server_id, service_handle, handle, uuid->uuid_len);
    osal_printk("uuid:");
    for (int8_t i = 0; i < uuid->uuid_len; i++) {
        osal_printk("%02x ", (uint8_t)uuid->uuid[i]);
    }
    osal_printk("%s status:%d\n", BLE_UART_SERVER_LOG, status);
}

/* 开始服务回调 */
static void ble_uart_server_service_start_cbk(uint8_t server_id, uint16_t handle, errcode_t status)
{
    g_service_num++;
    if ((g_service_num == BLE_UART_SERVICE_NUM) && (status == 0)) {
        osal_printk("%s start service cbk , start adv\n", BLE_UART_SERVER_LOG);
        ble_uart_set_adv_data();
        ble_uart_start_adv();
    }
    osal_printk("%s start service:%2d service_hdl: %d status: %d\n",
                BLE_UART_SERVER_LOG, server_id, handle, status);
}

static void ble_uart_receive_write_req_cbk(uint8_t server_id, uint16_t conn_id, gatts_req_write_cb_t *write_cb_para,
                                           errcode_t status)
{
    osal_printk("%s ble uart write cbk server_id:%d, conn_id:%d, status%d\n",
        BLE_UART_SERVER_LOG, server_id, conn_id, status);
    osal_printk("%s ble uart write cbk len:%d, data:%s\n",
                BLE_UART_SERVER_LOG, write_cb_para->length, write_cb_para->value);
    if ((write_cb_para->length > 0) && write_cb_para->value) {
        uapi_uart_write(CONFIG_BLE_UART_BUS, (uint8_t *)(write_cb_para->value), write_cb_para->length, 0);
    }
}

static void ble_uart_receive_read_req_cbk(uint8_t server_id, uint16_t conn_id, gatts_req_read_cb_t *read_cb_para,
    errcode_t status)
{
    osal_printk("%s ReceiveReadReq--server_id:%d conn_id:%d\n", BLE_UART_SERVER_LOG, server_id, conn_id);
    osal_printk("%s request_id:%d, att_handle:%d offset:%d, need_rsp:%d, is_long:%d\n",
                BLE_UART_SERVER_LOG, read_cb_para->request_id, read_cb_para->handle, read_cb_para->offset,
                read_cb_para->need_rsp, read_cb_para->is_long);
    osal_printk("%s status:%d\n", BLE_UART_SERVER_LOG, status);
}

static void ble_uart_mtu_changed_cbk(uint8_t server_id, uint16_t conn_id, uint16_t mtu_size, errcode_t status)
{
    osal_printk("%s MtuChanged--server_id:%d conn_id:%d\n", BLE_UART_SERVER_LOG, server_id, conn_id);
    osal_printk("%s mtusize:%d, status:%d\n", BLE_UART_SERVER_LOG, mtu_size, status);
}

static void ble_uart_server_adv_enable_cbk(uint8_t adv_id, adv_status_t status)
{
    osal_printk("%s adv enable cbk adv_id:%d status:%d\n", BLE_UART_SERVER_LOG, adv_id, status);
}

static void ble_uart_server_adv_disable_cbk(uint8_t adv_id, adv_status_t status)
{
    osal_printk("%s adv disable adv_id: %d, status:%d\n", BLE_UART_SERVER_LOG, adv_id, status);
}

void ble_uart_server_connect_change_cbk(uint16_t conn_id, bd_addr_t *addr, gap_ble_conn_state_t conn_state,
                                        gap_ble_pair_state_t pair_state, gap_ble_disc_reason_t disc_reason)
{
    g_ble_uart_conn_id = conn_id;
    g_connection_state = (uint8_t)conn_state;
    osal_printk("%s connect state change conn_id: %d, status: %d, pair_status:%d, addr %x disc_reason %x\n",
                BLE_UART_SERVER_LOG, conn_id, conn_state, pair_state, addr[0], disc_reason);
    if (conn_state == GAP_BLE_STATE_CONNECTED) {
        return;
    } else if (conn_state == GAP_BLE_STATE_DISCONNECTED) {
        ble_uart_set_adv_data();
        ble_uart_start_adv();
    }
}
void ble_uart_server_pair_result_cb(uint16_t conn_id, const bd_addr_t *addr, errcode_t status)
{
    osal_printk("%s pair result conn_id: %d, status: %d, addr %x \n",
                BLE_UART_SERVER_LOG, conn_id, status, addr[0]);
}
static errcode_t ble_uart_server_register_callbacks(void)
{
    gap_ble_callbacks_t gap_cb = { 0 };
    gatts_callbacks_t service_cb = { 0 };
    
    gap_cb.start_adv_cb = ble_uart_server_adv_enable_cbk;
    gap_cb.conn_state_change_cb = ble_uart_server_connect_change_cbk;
    gap_cb.stop_adv_cb = ble_uart_server_adv_disable_cbk;
    gap_cb.pair_result_cb = ble_uart_server_pair_result_cb;
    errcode_t ret = gap_ble_register_callbacks(&gap_cb);

    service_cb.add_service_cb = ble_uart_server_service_add_cbk;
    service_cb.add_characteristic_cb = ble_uart_server_characteristic_add_cbk;
    service_cb.add_descriptor_cb = ble_uart_server_descriptor_add_cbk;
    service_cb.start_service_cb = ble_uart_server_service_start_cbk;
    service_cb.read_request_cb = ble_uart_receive_read_req_cbk;
    service_cb.write_request_cb = ble_uart_receive_write_req_cbk;
    service_cb.mtu_changed_cb = ble_uart_mtu_changed_cbk;
    ret = gatts_register_callbacks(&service_cb);
    if (ret != ERRCODE_BT_SUCCESS) {
        osal_printk("%s reg service cbk failed ret = %d\n", BLE_UART_SERVER_ERROR, ret);
        return ret;
    }
#if (CORE_NUMS < 2)
    enable_ble();
#endif
    return ret;
}

static void *ble_uart_server_main_task(const char *arg)
{
    UNUSED(arg);
    // 初始化气体传感器输入
    uapi_pin_set_mode(GAS_SENSOR_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(GAS_SENSOR_PIN, GPIO_DIRECTION_INPUT);
    // 初始化风扇PWM输出
    uapi_pin_set_mode(PWM_FAN_PIN, PIN_MODE_1);
    uapi_gpio_set_dir(PWM_FAN_PIN, GPIO_DIRECTION_OUTPUT);
    // 初始化GPIO3/6为高电平，GPIO10为低电平
    uapi_pin_set_mode(GPIO3_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(GPIO3_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO3_PIN, GPIO_LEVEL_HIGH);
    uapi_pin_set_mode(GPIO6_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(GPIO6_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO6_PIN, GPIO_LEVEL_HIGH);
    uapi_pin_set_mode(GPIO10_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(GPIO10_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO10_PIN, GPIO_LEVEL_LOW);
    // 初始化PWM
    uapi_pwm_deinit();
    uapi_pwm_init();
    pwm_config_t pwm_cfg = {
        .low_time = 100,
        .high_time = 100,
        .offset_time = 0,
        .cycles = 0,
        .repeat = true
    };
    uapi_pwm_open(PWM_FAN_CHANNEL, &pwm_cfg);
    uapi_pwm_unregister_interrupt(PWM_FAN_CHANNEL);
    uint8_t channel_id = PWM_FAN_CHANNEL;
    uapi_pwm_set_group(0, &channel_id, 1);
    // 默认风扇关闭
    uapi_pwm_stop_group(0);
    uapi_pin_set_mode(PWM_FAN_PIN, PIN_MODE_0);
    uapi_gpio_set_val(PWM_FAN_PIN, GPIO_LEVEL_LOW);
    // 初始化GPIO5为PWM输出（50%占空比）
    uapi_pin_set_mode(PWM_GPIO5_PIN, PIN_MODE_1);
    uapi_gpio_set_dir(PWM_GPIO5_PIN, GPIO_DIRECTION_OUTPUT);
    pwm_config_t pwm5_cfg = {
        .low_time = 100,
        .high_time = 100,
        .offset_time = 0,
        .cycles = 0,
        .repeat = true
    };
    uapi_pwm_open(PWM_GPIO5_CHANNEL, &pwm5_cfg);
    uapi_pwm_unregister_interrupt(PWM_GPIO5_CHANNEL);
    uint8_t channel5_id = PWM_GPIO5_CHANNEL;
    uapi_pwm_set_group(1, &channel5_id, 1); // 分组1，避免和风扇冲突
    uapi_pwm_start_group(1);
    // 初始化GPIO13为低电平
    uapi_pin_set_mode(GPIO13_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(GPIO13_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO13_PIN, GPIO_LEVEL_LOW);
    // 初始化GPIO14为高电平
    uapi_pin_set_mode(GPIO14_PIN, PIN_MODE_0);
    uapi_gpio_set_dir(GPIO14_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(GPIO14_PIN, GPIO_LEVEL_HIGH);
    // ========== 新增：AHT20温湿度传感器初始化 ==========
    app_i2c_init_pin();
    if (uapi_i2c_master_init(CONFIG_I2C_MASTER_BUS_ID, I2C_SET_BAUDRATE, I2C_MASTER_ADDR) != 0) {
        osal_printk("I2C init failed!\r\n");
        return NULL;
    }
    osal_printk("I2C init success!\r\n");
    osDelay(20); // AHT20上电后需等待20ms
    int ret;
    while ((ret = aht20_calibrate()) != 0) {
        osal_printk("AHT20 sensor init/calibrate failed! ret=%d\r\n", ret);
        osal_msleep(100);
    }
    osal_printk("AHT20 sensor init success!\r\n");
    osal_printk("AHT20 Temperature and Humidity Demo Start!\r\n");
    // ========== 新增：温度状态变量 ==========
    typedef enum { TEMP_STATE_LOW, TEMP_STATE_HIGH } TempState;
    TempState lastTempState = TEMP_STATE_HIGH; // 默认假设上电时>=25度
    // ========== 主循环 ==========
    GasSensorState lastState = GAS_NORMAL;
    float temp = 0, humi = 0;
    while (1) {
        // 1. 气体传感器检测与BLE上报
        uint32_t sensorValue = uapi_gpio_get_val(GAS_SENSOR_PIN);
        GasSensorState newState = (sensorValue == GPIO_LEVEL_LOW) ? GAS_ALARM : GAS_NORMAL;
        if (newState != lastState) {
            if (newState == GAS_ALARM) {
                uapi_pin_set_mode(PWM_FAN_PIN, PIN_MODE_1);
                uapi_pwm_start_group(0);
                osal_printk("Harmful gas detected\r\n");
                uint8_t cmd = 0x01;
                errcode_t ret = ble_uart_server_send_input_report(&cmd, 1);
                osal_printk("[BLE Server] Send 0x01 to client, ret=%d\n", ret);
            } else {
                uapi_pwm_stop_group(0);
                uapi_pin_set_mode(PWM_FAN_PIN, PIN_MODE_0);
                uapi_gpio_set_val(PWM_FAN_PIN, GPIO_LEVEL_LOW);
                osal_printk("Gas normal\r\n");
                uint8_t cmd = 0x02;
                errcode_t ret = ble_uart_server_send_input_report(&cmd, 1);
                osal_printk("[BLE Server] Send 0x02 to client, ret=%d\n", ret);
            }
            lastState = newState;
        }
        // 2. 温湿度采集与BLE上报
        if (aht20_start_measure() == 0) {
            osDelay(80);
            if (aht20_get_measure(&temp, &humi) == 0) {
                int temp_int = (int)(temp * 100);
                int humi_int = (int)(humi * 100);
                osal_printk("Temperature: %d.%02d C, Humidity: %d.%02d%%\r\n", 
                           temp_int / 100, temp_int % 100, 
                           humi_int / 100, humi_int % 100);
                TempState newTempState = (temp < 27.0f) ? TEMP_STATE_LOW : TEMP_STATE_HIGH;
                if (newTempState != lastTempState) {
                    uint8_t cmd = (newTempState == TEMP_STATE_LOW) ? 0x03 : 0x04;
                    errcode_t ret = ble_uart_server_send_input_report(&cmd, 1);
                    osal_printk("[BLE Server] Send 0x%02x to client (temp=%.2f), ret=%d\n", cmd, temp, ret);
                    lastTempState = newTempState;
                }
            } else {
                osal_printk("AHT20 read error!\r\n");
            }
        } else {
            osal_printk("AHT20 trigger measure failed!\r\n");
        }
        osal_msleep(DETECTION_PERIOD_MS);
    }
    return NULL;
}

void ble_uart_server_init(void)
{
    (void)osal_msleep(5000); /* 延时5s，等待SLE初始化完毕 */
    ble_uart_server_register_callbacks();
    enable_ble();
    errcode_t ret = 0;
    bt_uuid_t app_uuid = { 0 };
    bd_addr_t ble_addr = { 0 };
    app_uuid.uuid_len = sizeof(g_uart_server_app_uuid);
    if (memcpy_s(app_uuid.uuid, app_uuid.uuid_len, g_uart_server_app_uuid, sizeof(g_uart_server_app_uuid)) != EOK) {
        osal_printk("%s add server app uuid memcpy failed\n", BLE_UART_SERVER_ERROR);
        return;
    }
    ble_addr.type = BLE_PUBLIC_DEVICE_ADDRESS;
    if (memcpy_s(ble_addr.addr, BD_ADDR_LEN, g_ble_uart_server_addr, sizeof(g_ble_uart_server_addr)) != EOK) {
        osal_printk("%s add server app addr memcpy failed\n", BLE_UART_SERVER_ERROR);
        return;
    }
    gap_ble_set_local_name(g_ble_uart_name_value, sizeof(g_ble_uart_name_value));
    gap_ble_set_local_addr(&ble_addr);
    ret = gatts_register_server(&app_uuid, &g_server_id);
    if ((ret != ERRCODE_BT_SUCCESS) || (g_server_id == INVALID_SERVER_ID)) {
        osal_printk("%s add server failed\r\n", BLE_UART_SERVER_ERROR);
        return;
    }
    ble_uart_add_service(); /* 添加uart服务 */
    osal_printk("%s beginning add service\r\n", BLE_UART_SERVER_LOG);
    bth_ota_init();
    // 启动主检测任务
    osThreadAttr_t attr;
    attr.name = "BLEUartMainTask";
    attr.stack_size = 0x1000;
    attr.priority = (osPriority_t)(20);
    if (osThreadNew((osThreadFunc_t)ble_uart_server_main_task, NULL, &attr) == NULL) {
        osal_printk("[BLE Server] Failed to create MainTask!\r\n");
    }
}

/* device向host发送数据：input report */
errcode_t ble_uart_server_send_input_report(uint8_t *data, uint16_t len)
{
    gatts_ntf_ind_t param = { 0 };
    uint16_t conn_id = g_ble_uart_conn_id;
    param.attr_handle = g_notify_indicate_handle;
    param.value_len = len;
    param.value = data;
    osal_printk("%s send input report indicate_handle:%d\n", BLE_UART_SERVER_LOG, g_notify_indicate_handle);
    gatts_notify_indicate(BLE_UART_SERVER_ID, conn_id, &param);
    return ERRCODE_BT_SUCCESS;
}

uint8_t ble_uart_get_connection_state(void)
{
    return g_connection_state;
}