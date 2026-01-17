
#include "securec.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "debug_print.h"
#include "pinctrl.h"
#include "gpio.h"
#include "pwm.h"
#include "osal_debug.h"

#define SLE_MTU_SIZE_DEFAULT 300
#define SLE_SEEK_INTERVAL_DEFAULT 100
#define SLE_SEEK_WINDOW_DEFAULT 100
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16

// 全局变量定义
static sle_announce_seek_callbacks_t g_seek_cbk = {0};
static sle_connection_callbacks_t g_connect_cbk = {0};
static ssapc_callbacks_t g_ssapc_cbk = {0};
static sle_addr_t g_remote_addr = {0};
static uint16_t g_conn_id = 0;
static ssapc_find_service_result_t g_find_service_result = {0};

// PWM控制相关定义
#define PWM_GPIO        3
#define PWM_GPIO1       9
#define GPIO1           11
#define GPIO2           12
#define GPIO3           13
#define GPIO4           14
#define PWM_PIN_MODE    1
#define PWM_CHANNEL     3
#define PWM_CHANNEL1    1
#define PWM_GROUP_ID    0
#define PWM_GROUP_ID1   1
#define TEST_TCXO_DELAY_1000MS 1000

// 控制指令定义
#define CMD_FORWARD   "FWD"
#define CMD_BACKWARD  "BACK"
#define CMD_LEFT      "LEFT"
#define CMD_STOP      "STOP"

// 函数声明
static void example_sle_start_scan(void);
static void execute_pwm_command(const char* command);
static void qidong(void);
static void pwm_taskQJ(void);
static void pwm_TH(void);
static void pwm_xj(void);

/**
 * PWM初始化
 */
static void qidong(void)
{
    uapi_pin_set_mode(GPIO1, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(GPIO2, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO1, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO2, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(GPIO3, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_mode(GPIO4, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(GPIO3, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_dir(GPIO4, GPIO_DIRECTION_OUTPUT);
}

/**
 * 执行PWM控制
 */
static void execute_pwm_command(const char* command)
{
    PRINT("[CLIENT] 接收到指令: %s\n", command);
    
    if (strcmp(command, CMD_FORWARD) == 0) {
        pwm_taskQJ();
        PRINT("执行前进指令\n");
    }
    else if (strcmp(command, CMD_BACKWARD) == 0) {
        pwm_TH();
        PRINT("执行后退指令\n");
    }
    else if (strcmp(command, CMD_LEFT) == 0) {
        pwm_xj();
        PRINT("执行左转指令\n");
    }
    else {
        PRINT("未知指令: %s\n", command);
    }
}

/**
 * 前进控制
 */
static void pwm_taskQJ(void)
{
    int pwm = 60; // 60%占空比
    int period = 1000;
    int high_time = (period * pwm) / 100;
    int low_time = period - high_time;

    pwm_config_t cfg_no_repeat = {
        low_time,
        high_time,
        0,
        0,
        true
    };

    uapi_pin_set_mode(PWM_GPIO, PWM_PIN_MODE);
    uapi_pin_set_mode(PWM_GPIO1, PWM_PIN_MODE);
    qidong();
    uapi_gpio_set_val(GPIO1, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO2, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO3, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO4, GPIO_LEVEL_LOW);
    
    uapi_pwm_deinit();
    uapi_pwm_init();
    uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat);
    uapi_pwm_open(PWM_CHANNEL1, &cfg_no_repeat);
    
    uint8_t channel_id = PWM_CHANNEL;
    uint8_t channel_id1 = PWM_CHANNEL1;
    
    uapi_pwm_set_group(PWM_GROUP_ID, &channel_id, 1);
    uapi_pwm_set_group(PWM_GROUP_ID1, &channel_id1, 1);
    
    uapi_pwm_start_group(PWM_GROUP_ID);
    uapi_pwm_start_group(PWM_GROUP_ID1);
    osal_printk("电机前进\n");
    uapi_tcxo_delay_ms(TEST_TCXO_DELAY_1000MS);
    
    uapi_pwm_close(PWM_GROUP_ID);
    uapi_pwm_close(PWM_GROUP_ID1);
    osal_printk("停止\n");
    uapi_pwm_deinit();
}

/**
 * 后退控制
 */
static void pwm_TH(void)
{
    int pwm = 60; // 60%占空比
    int period = 1000;
    int high_time = (period * pwm) / 100;
    int low_time = period - high_time;

    pwm_config_t cfg_no_repeat = {
        low_time,
        high_time,
        0,
        0,
        true
    };

    uapi_pin_set_mode(PWM_GPIO, PWM_PIN_MODE);
    uapi_pin_set_mode(PWM_GPIO1, PWM_PIN_MODE);
    qidong();
    uapi_gpio_set_val(GPIO1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO2, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO3, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO4, GPIO_LEVEL_HIGH);
    
    uapi_pwm_deinit();
    uapi_pwm_init();
    uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat);
    uapi_pwm_open(PWM_CHANNEL1, &cfg_no_repeat);
    
    uint8_t channel_id = PWM_CHANNEL;
    uint8_t channel_id1 = PWM_CHANNEL1;
    
    uapi_pwm_set_group(PWM_GROUP_ID, &channel_id, 1);
    uapi_pwm_set_group(PWM_GROUP_ID1, &channel_id1, 1);
    
    uapi_pwm_start_group(PWM_GROUP_ID);
    uapi_pwm_start_group(PWM_GROUP_ID1);
    osal_printk("电机后退\n");
    uapi_tcxo_delay_ms(TEST_TCXO_DELAY_1000MS);
    
    uapi_pwm_close(PWM_GROUP_ID);
    uapi_pwm_close(PWM_GROUP_ID1);
    osal_printk("停止\n");
    uapi_pwm_deinit();
}

/**
 * 左转控制
 */
static void pwm_xj(void)
{
    int pwm = 60; // 60%占空比
    int period = 1000;
    int high_time = (period * pwm) / 100;
    int low_time = period - high_time;

    pwm_config_t cfg_no_repeat = {
        low_time,
        high_time,
        0,
        0,
        true
    };

    uapi_pin_set_mode(PWM_GPIO, PWM_PIN_MODE);
    uapi_pin_set_mode(PWM_GPIO1, PWM_PIN_MODE);
    qidong();
    uapi_gpio_set_val(GPIO1, GPIO_LEVEL_LOW);
    uapi_gpio_set_val(GPIO2, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO3, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(GPIO4, GPIO_LEVEL_LOW);
    
    uapi_pwm_deinit();
    uapi_pwm_init();
    uapi_pwm_open(PWM_CHANNEL, &cfg_no_repeat);
    uapi_pwm_open(PWM_CHANNEL1, &cfg_no_repeat);
    
    uint8_t channel_id = PWM_CHANNEL;
    uint8_t channel_id1 = PWM_CHANNEL1;
    
    uapi_pwm_set_group(PWM_GROUP_ID, &channel_id, 1);
    uapi_pwm_set_group(PWM_GROUP_ID1, &channel_id1, 1);
    
    uapi_pwm_start_group(PWM_GROUP_ID);
    uapi_pwm_start_group(PWM_GROUP_ID1);
    osal_printk("电机左转\n");
    uapi_tcxo_delay_ms(TEST_TCXO_DELAY_1000MS);
    
    uapi_pwm_close(PWM_GROUP_ID);
    uapi_pwm_close(PWM_GROUP_ID1);
    osal_printk("停止\n");
    uapi_pwm_deinit();
}

/**
 * LED通知回调函数
 */
static void example_led_notification_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data)
{
    // 创建指令缓冲区
    char command[16] = {0};
    uint8_t len = data->data_len < sizeof(command) ? data->data_len : sizeof(command)-1;
    memcpy(command, data->data, len);
    command[len] = '\0'; // 确保字符串终止
    
    // 执行PWM控制
    execute_pwm_command(command);
}

/**
 * SLE使能回调函数
 */
static void example_sle_enable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        example_sle_start_scan();
    }
}

/**
 * 扫描使能回调函数
 */
static void example_sle_seek_enable_cbk(errcode_t status)
{
    // 空实现
}

/**
 * 扫描禁用回调函数
 */
static void example_sle_seek_disable_cbk(errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        sle_connect_remote_device(&g_remote_addr);
    }
}

// 期望连接的设备地址
static uint8_t g_sle_expected_addr[SLE_ADDR_LEN] = {0x04, 0x01, 0x06, 0x08, 0x06, 0x03};

/**
 * 扫描结果回调函数
 */
static void example_sle_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data == NULL) return;

    if (memcmp((void *)seek_result_data->addr.addr, (void *)g_sle_expected_addr, SLE_ADDR_LEN) == 0) {
        memcpy(&g_remote_addr, &seek_result_data->addr, sizeof(sle_addr_t));
        sle_stop_seek();
    }
}

/**
 * 注册扫描回调函数
 */
static void example_sle_seek_cbk_register(void)
{
    g_seek_cbk.sle_enable_cb = example_sle_enable_cbk;
    g_seek_cbk.seek_enable_cb = example_sle_seek_enable_cbk;
    g_seek_cbk.seek_disable_cb = example_sle_seek_disable_cbk;
    g_seek_cbk.seek_result_cb = example_sle_seek_result_info_cbk;
}

/**
 * 连接状态改变回调函数
 */
static void example_sle_connect_state_changed_cbk(uint16_t conn_id,
                                                  const sle_addr_t *addr,
                                                  sle_acb_state_t conn_state,
                                                  sle_pair_state_t pair_state,
                                                  sle_disc_reason_t disc_reason)
{
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        if (pair_state == SLE_PAIR_NONE) {
            sle_pair_remote_device(&g_remote_addr);
        }
        g_conn_id = conn_id;
    }
}

/**
 * 配对完成回调函数
 */
static void example_sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        ssapc_exchange_info_req(1, conn_id, &info);
    }
}

/**
 * 注册连接回调函数
 */
static void example_sle_connect_cbk_register(void)
{
    g_connect_cbk.connect_state_changed_cb = example_sle_connect_state_changed_cbk;
    g_connect_cbk.pair_complete_cb = example_sle_pair_complete_cbk;
}

/**
 * 信息交换回调函数
 */
static void example_sle_exchange_info_cbk(uint8_t client_id,
                                          uint16_t conn_id,
                                          ssap_exchange_info_t *param,
                                          errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        ssapc_find_structure_param_t find_param = {0};
        find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;
        find_param.start_hdl = 1;
        find_param.end_hdl = 0xFFFF;
        ssapc_find_structure(0, conn_id, &find_param);
    }
}

/**
 * 查找服务结构回调函数
 */
static void example_sle_find_structure_cbk(uint8_t client_id,
                                           uint16_t conn_id,
                                           ssapc_find_service_result_t *service,
                                           errcode_t status)
{
    if (status == ERRCODE_SUCC) {
        memcpy(&g_find_service_result, service, sizeof(ssapc_find_service_result_t));
    }
}

/**
 * 注册SSAP客户端回调函数
 */
static void example_sle_ssapc_cbk_register(void)
{
    g_ssapc_cbk.exchange_info_cb = example_sle_exchange_info_cbk;
    g_ssapc_cbk.find_structure_cb = example_sle_find_structure_cbk;
    g_ssapc_cbk.notification_cb = example_led_notification_cbk;
}

/**
 * 开始扫描设备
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

/**
 * SLE客户端任务函数
 */
static int example_sle_led_client_task(const char *arg)
{
    unused(arg);
    osal_msleep(5000); // 等待SLE初始化

    PRINT("[SLE Client] 尝试启用星闪...\r\n");
    
    // 初始化GPIO
    qidong();
    
    // 注册回调
    example_sle_seek_cbk_register();
    example_sle_connect_cbk_register();
    example_sle_ssapc_cbk_register();
    
    if (sle_announce_seek_register_callbacks(&g_seek_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] 扫描回调注册失败!\r\n");
        return -1;
    }

    if (sle_connection_register_callbacks(&g_connect_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] 连接回调注册失败!\r\n");
        return -1;
    }

    if (ssapc_register_callbacks(&g_ssapc_cbk) != ERRCODE_SUCC) {
        PRINT("[SLE Client] SSAP回调注册失败!\r\n");
        return -1;
    }

    if (enable_sle() != ERRCODE_SUCC) {
        PRINT("[SLE Client] 星闪启用失败!\r\n");
        return -1;
    }
   
    return 0;
}

#define SLE_LED_CLI_TASK_PRIO 24
#define SLE_LED_CLI_STACK_SIZE 0x2000

/**
 * 创建SLE客户端任务
 */
static void example_sle_led_client_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)example_sle_led_client_task, 0, "SLELedClientTask",
                                      SLE_LED_CLI_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_LED_CLI_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

/* 运行SLE客户端入口函数 */
app_run(example_sle_led_client_entry);