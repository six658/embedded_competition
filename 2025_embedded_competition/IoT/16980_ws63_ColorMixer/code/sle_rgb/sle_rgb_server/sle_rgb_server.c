#include "app_init.h"
#include "watchdog.h"
#include "tcxo.h"
#include "systick.h"
#include "los_memory.h"
#include "securec.h"
#include "errcode.h"
#include "osal_addr.h"
#include "soc_osal.h"
#include "common_def.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "pinctrl.h"
#include <math.h>
#include <string.h>

#include "sle_common.h"
#include "sle_errcode.h"
#include "sle_ssap_server.h"
#include "sle_connection_manager.h"
#include "sle_device_discovery.h"

#include "sle_rgb_server_adv.h"
#include "sle_rgb_server.h"

/**************************************************************************************************/
/* 1. TCS3200 传感器驱动实现                                                                     */
/**************************************************************************************************/
#define TCS3200_S0_PIN 10
#define TCS3200_S1_PIN 11
#define TCS3200_S2_PIN 12
#define TCS3200_S3_PIN 13
#define TCS3200_OUT_PIN 9
#define MEASUREMENT_TIME_MS 500
#define SAMPLE_COUNT 5

typedef struct {
    long white_r, white_g, white_b;
    long black_r, black_g, black_b;
    float gain_r, gain_g, gain_b;
    float offset_r, offset_g, offset_b;
    bool is_calibrated;
} tcs3200_calibration_t;

static volatile uint32_t pulse_count = 0;
static volatile uint32_t system_tick_counter = 0;
static tcs3200_calibration_t g_calibration = {0};

// 校准模式选择 - 可以通过修改这个值来选择校准方式
#define USE_PRESET_CALIBRATION 1  // 1: 使用预设数据, 0: 手动校准

static void system_tick_update(void)
{
    while (1) {
        osal_msleep(1);
        system_tick_counter++;
    }
}

static void TCS3200_GPIO_ISR(uint8_t pin, uintptr_t param)
{
    unused(pin);
    unused(param);
    pulse_count++;
}

static float calculate_std_dev(long *data, int size, long mean)
{
    if (size <= 1) {
        return 0.0f;
    }
    
    float sum_sq_diff = 0.0;
    for (int i = 0; i < size; i++) {
        sum_sq_diff += (data[i] - mean) * (data[i] - mean);
    }
    return sqrt(sum_sq_diff / size);
}

static void remove_outliers(long *data, int size, long *result)
{
    if (size == 0) {
        *result = 0;
        return;
    }
    
    long sum = 0;
    for (int i = 0; i < size; i++) {
        sum += data[i];
    }
    long mean = sum / size;
    
    float std_dev = calculate_std_dev(data, size, mean);
    
    sum = 0;
    int valid_count = 0;
    for (int i = 0; i < size; i++) {
        if (fabs(data[i] - mean) <= std_dev * 2.0f) {
            sum += data[i];
            valid_count++;
        }
    }
    
    *result = (valid_count > 0) ? (sum / valid_count) : mean;
}

static long TCS3200_Measure_Frequency_Precise(void)
{
    long frequencies[SAMPLE_COUNT];
    
    for (int i = 0; i < SAMPLE_COUNT; i++) {
        pulse_count = 0;
        uint32_t start_tick = system_tick_counter;
        osal_msleep(MEASUREMENT_TIME_MS);
        uint32_t end_tick = system_tick_counter;
        uint32_t measured_pulses = pulse_count;
        uint32_t actual_time_ms = end_tick - start_tick;
        
        frequencies[i] = (actual_time_ms > 0) ? (long)((double)measured_pulses * 1000.0 / actual_time_ms) : 0;
    }
    
    long final_freq;
    remove_outliers(frequencies, SAMPLE_COUNT, &final_freq);
    return final_freq;
}

static void TCS3200_Set_Filter(uint8_t level_s2, uint8_t level_s3)
{
    uapi_gpio_set_val(TCS3200_S2_PIN, level_s2);
    uapi_gpio_set_val(TCS3200_S3_PIN, level_s3);
    osal_msleep(100);
}

/**
 * @brief 使用预设校准数据初始化
 */
static bool TCS3200_Init_Calibration_Data(void)
{
    printf("\r\n[TCS3200] === 使用预设校准数据 ===\r\n");
    
    // 使用您提供的校准数据
    g_calibration.black_r = 5230;
    g_calibration.black_g = 5382;
    g_calibration.black_b = 6388;
    g_calibration.white_r = 66693;
    g_calibration.white_g = 68105;
    g_calibration.white_b = 81252;
    
    printf("[TCS3200] 预设黑色参考值 (R,G,B): %ld, %ld, %ld Hz\r\n", 
           g_calibration.black_r, g_calibration.black_g, g_calibration.black_b);
    printf("[TCS3200] 预设白色参考值 (R,G,B): %ld, %ld, %ld Hz\r\n", 
           g_calibration.white_r, g_calibration.white_g, g_calibration.white_b);
    
    // 验证校准数据的有效性
    if ((g_calibration.white_r - g_calibration.black_r) == 0 || 
        (g_calibration.white_g - g_calibration.black_g) == 0 || 
        (g_calibration.white_b - g_calibration.black_b) == 0) {
        printf("[TCS3200] 错误：预设校准数据无效（白色和黑色读数相同）！\r\n");
        return false;
    }
    
    // 计算校准系数
    g_calibration.gain_r = 255.0f / (g_calibration.white_r - g_calibration.black_r);
    g_calibration.gain_g = 255.0f / (g_calibration.white_g - g_calibration.black_g);
    g_calibration.gain_b = 255.0f / (g_calibration.white_b - g_calibration.black_b);
    
    g_calibration.offset_r = -g_calibration.black_r * g_calibration.gain_r;
    g_calibration.offset_g = -g_calibration.black_g * g_calibration.gain_g;
    g_calibration.offset_b = -g_calibration.black_b * g_calibration.gain_b;
    
    printf("[TCS3200] 计算的校准系数:\r\n");
    printf("[TCS3200] 增益 (R,G,B): %f, %f, %f\r\n", 
           (double)g_calibration.gain_r, (double)g_calibration.gain_g, (double)g_calibration.gain_b);
    printf("[TCS3200] 偏移 (R,G,B): %f, %f, %f\r\n", 
           (double)g_calibration.offset_r, (double)g_calibration.offset_g, (double)g_calibration.offset_b);
    
    g_calibration.is_calibrated = true;
    printf("[TCS3200] === 预设校准数据加载成功 ===\r\n\r\n");
    
    return true;
}

static uint8_t TCS3200_Frequency_To_RGB(long frequency, char color)
{
    if (!g_calibration.is_calibrated) return 0;
    
    float rgb_value = 0;
    switch (color) {
        case 'R':
            rgb_value = frequency * g_calibration.gain_r + g_calibration.offset_r;
            break;
        case 'G':
            rgb_value = frequency * g_calibration.gain_g + g_calibration.offset_g;
            break;
        case 'B':
            rgb_value = frequency * g_calibration.gain_b + g_calibration.offset_b;
            break;
        default:
            return 0;
    }
    
    if (rgb_value < 0) rgb_value = 0;
    if (rgb_value > 255) rgb_value = 255;
    
    return (uint8_t)(rgb_value + 0.5f);
}

static void TCS3200_Detect_Color_Precise(uint8_t* red, uint8_t* green, uint8_t* blue)
{
    if (!g_calibration.is_calibrated) {
        *red = *green = *blue = 0;
        return;
    }
    
    TCS3200_Set_Filter(GPIO_LEVEL_LOW, GPIO_LEVEL_LOW);
    long red_freq = TCS3200_Measure_Frequency_Precise();
    *red = TCS3200_Frequency_To_RGB(red_freq, 'R');
    
    TCS3200_Set_Filter(GPIO_LEVEL_HIGH, GPIO_LEVEL_HIGH);
    long green_freq = TCS3200_Measure_Frequency_Precise();
    *green = TCS3200_Frequency_To_RGB(green_freq, 'G');
    
    TCS3200_Set_Filter(GPIO_LEVEL_LOW, GPIO_LEVEL_HIGH);
    long blue_freq = TCS3200_Measure_Frequency_Precise();
    *blue = TCS3200_Frequency_To_RGB(blue_freq, 'B');
    
    // 打印频率信息用于调试
    printf("[TCS3200] 频率测量: R=%ld->%d, G=%ld->%d, B=%ld->%d\r\n", 
           red_freq, *red, green_freq, *green, blue_freq, *blue);
}

static bool TCS3200_Init(void)
{
    printf("[TCS3200] 正在初始化传感器...\r\n");
    
    // 创建系统时钟任务
    osal_task *tick_task = osal_kthread_create((osal_kthread_handler)system_tick_update, NULL, "sys_tick", 1024);
    if (tick_task == NULL) {
        printf("[TCS3200] 创建系统时钟任务失败。\r\n");
        return false;
    }
    osal_kthread_set_priority(tick_task, 30);
    
    // 初始化GPIO
    uapi_pin_set_mode(TCS3200_S0_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_S0_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(TCS3200_S1_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_S1_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(TCS3200_S2_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_S2_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(TCS3200_S3_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_S3_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_pin_set_mode(TCS3200_OUT_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(TCS3200_OUT_PIN, GPIO_DIRECTION_INPUT);
    
    // 注册GPIO中断
    if (uapi_gpio_register_isr_func(TCS3200_OUT_PIN, GPIO_INTERRUPT_RISING_EDGE, TCS3200_GPIO_ISR) != ERRCODE_SUCC) {
        printf("[TCS3200] 注册GPIO中断失败。\r\n");
        return false;
    }
    uapi_gpio_enable_interrupt(TCS3200_OUT_PIN);
    
    // 设置频率缩放为20%
    uapi_gpio_set_val(TCS3200_S0_PIN, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(TCS3200_S1_PIN, GPIO_LEVEL_LOW);
    
    printf("[TCS3200] 传感器初始化成功。\r\n");
    return true;
}

/**************************************************************************************************/
/* 2. SLE 功能及主任务                                                                          */
/**************************************************************************************************/
#define RGB_KTHREAD_SIZE 0x2000
#define RGB_KTHREAD_PROI 26
#define UUID_LEN_2 2

// SLE 全局变量
static uint16_t g_sle_conn_hdl = 0;
static uint8_t g_server_id = 0;
static uint16_t g_service_handle = 0;
static uint16_t g_property_handle = 0;
static bool g_client_connected = false;
static osal_task *g_data_send_task = NULL;

// UUID 处理函数
static void encode2byte_little(uint8_t* ptr, uint16_t data)
{
    *(ptr + 1) = (uint8_t)(data >> 8);
    *ptr = (uint8_t)data;
}

static uint8_t sle_uuid_base[] = {
    0x37, 0xBE, 0xA8, 0x80, 0xFC, 0x70, 0x11, 0xEA,
    0xB7, 0x20, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
};

static void sle_uuid_set_base(sle_uuid_t *out)
{
    (void)memcpy_s(out->uuid, SLE_UUID_LEN, sle_uuid_base, SLE_UUID_LEN);
    out->len = UUID_LEN_2;
}

static void sle_uuid_setu2(uint16_t u2, sle_uuid_t *out)
{
    sle_uuid_set_base(out);
    out->len = UUID_LEN_2;
    encode2byte_little(&out->uuid[14], u2);
}

// 数据发送任务
static void rgb_data_send_task(void)
{
    rgb_data_packet_t rgb_packet;
    uint32_t measurement_count = 0;
    errcode_t ret;
    uint32_t consecutive_failures = 0;

    printf("[RGB Server] 客户端已连接，开始RGB数据测量和发送...\r\n");
    
    while (g_client_connected) {
        measurement_count++;
        printf("\r\n[RGB Server] 正在进行第 %u 次测量...\r\n", measurement_count);
        
        // 测量RGB值
        TCS3200_Detect_Color_Precise(&rgb_packet.red, &rgb_packet.green, &rgb_packet.blue);

        rgb_packet.timestamp = measurement_count;
        rgb_packet.brightness = (uint16_t)rgb_packet.red + rgb_packet.green + rgb_packet.blue;
        rgb_packet.reserved = 0;

        // 输出RGB值到串口
        printf("[RGB Server] RGB测量结果: R=%d, G=%d, B=%d, 亮度=%d\r\n", 
               rgb_packet.red, rgb_packet.green, rgb_packet.blue, rgb_packet.brightness);
        
        // 发送数据给客户端
        if (g_sle_conn_hdl != 0) {
            ssaps_ntf_ind_t param = {0};
            param.handle = g_property_handle;
            param.type = SSAP_PROPERTY_TYPE_VALUE;
            param.value = (uint8_t*)&rgb_packet;
            param.value_len = sizeof(rgb_data_packet_t);
            
            ret = ssaps_notify_indicate(g_server_id, g_sle_conn_hdl, &param);
            if (ret == ERRCODE_SLE_SUCCESS) {
                printf("[RGB Server] RGB数据发送成功\r\n");
                consecutive_failures = 0;
            } else {
                consecutive_failures++;
                printf("[RGB Server] RGB数据发送失败, err: %d (连续失败次数: %u)\r\n", ret, consecutive_failures);
                
                if (consecutive_failures >= 3) {
                    printf("[RGB Server] 连续发送失败次数过多，可能连接已断开\r\n");
                    break;
                }
            }
        }
        
        // 喂狗防止超时
        uapi_watchdog_kick();
        osal_msleep(2000); // 2秒测量一次
    }
    
    printf("[RGB Server] RGB数据测量任务退出\r\n");
    g_data_send_task = NULL;
}

// 启动数据发送任务
static void start_data_send_task(void)
{
    if (g_data_send_task != NULL) {
        printf("[RGB Server] 数据发送任务已存在\r\n");
        return;
    }
    
    osal_kthread_lock();
    g_data_send_task = osal_kthread_create((osal_kthread_handler)rgb_data_send_task, 0, "RGB_Send_Task", RGB_KTHREAD_SIZE);
    if (g_data_send_task != NULL) {
        osal_kthread_set_priority(g_data_send_task, RGB_KTHREAD_PROI + 1);
        printf("[RGB Server] RGB数据测量任务已创建并启动\r\n");
    } else {
        printf("[RGB Server] 创建RGB数据测量任务失败\r\n");
    }
    osal_kthread_unlock();
}

// SSAP 回调函数
static void ssaps_read_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_read_cb_t *read_cb_para, errcode_t status)
{
    unused(server_id);
    unused(conn_id);
    unused(status);
    printf("[RGB Server] 收到读取请求, handle:%x\r\n", read_cb_para->handle);
}

static void ssaps_write_request_cbk(uint8_t server_id, uint16_t conn_id, ssaps_req_write_cb_t *write_cb_para, errcode_t status)
{
    unused(server_id);
    unused(conn_id);
    unused(status);
    printf("[RGB Server] 收到写入请求, handle:%x\r\n", write_cb_para->handle);
}

static void sle_ssaps_register_cbks(void)
{
    ssaps_callbacks_t cbk = {0};
    cbk.read_request_cb = ssaps_read_request_cbk;
    cbk.write_request_cb = ssaps_write_request_cbk;
    ssaps_register_callbacks(&cbk);
}

// SLE 连接回调函数
static void sle_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr, 
                                          sle_acb_state_t conn_state, sle_pair_state_t pair_state, 
                                          sle_disc_reason_t disc_reason)
{
    unused(addr);
    unused(pair_state);
    
    printf("[RGB Server] 连接状态变化: conn_id:%u, state:%d\r\n", conn_id, conn_state);
    
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        g_sle_conn_hdl = conn_id;
        g_client_connected = true;
        printf("[RGB Server] 客户端已连接，conn_id = %u\r\n", conn_id);
        
        // 立即启动RGB测量任务
        start_data_send_task();
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        g_client_connected = false;
        printf("[RGB Server] 客户端已断开连接 (原因:%d)\r\n", disc_reason);
        g_sle_conn_hdl = 0;
        
        // 重新开始广播
        errcode_t ret = sle_start_announce(SLE_ADV_HANDLE_DEFAULT);
        if (ret != ERRCODE_SLE_SUCCESS) {
            printf("[RGB Server] 重新启动广播失败: %d\r\n", ret);
        } else {
            printf("[RGB Server] 重新启动广播成功，等待新的客户端连接\r\n");
        }
    }
}

static void sle_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    unused(addr);
    printf("[RGB Server] 配对完成: conn_id:%u, status:%d\r\n", conn_id, status);
}

static void sle_conn_register_cbks(void)
{
    sle_connection_callbacks_t cbks = {0};
    cbks.connect_state_changed_cb = sle_connect_state_changed_cbk;
    cbks.pair_complete_cb = sle_pair_complete_cbk;
    sle_connection_register_callbacks(&cbks);
}

// SLE 服务创建
static errcode_t sle_rgb_server_add(void)
{
    errcode_t ret;
    
    // 注册服务器
    sle_uuid_t app_uuid = {0};
    ret = ssaps_register_server(&app_uuid, &g_server_id);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[RGB Server] 注册服务器失败: %d\r\n", ret);
        return ret;
    }
    
    // 添加服务
    sle_uuid_t service_uuid = {0};
    sle_uuid_setu2(SLE_UUID_SERVER_SERVICE, &service_uuid);
    ret = ssaps_add_service_sync(g_server_id, &service_uuid, 1, &g_service_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[RGB Server] 添加服务失败: %d\r\n", ret);
        return ret;
    }

    // 添加特征
    ssaps_property_info_t property = {0};
    property.permissions = SSAP_PERMISSION_READ;
    sle_uuid_setu2(SLE_UUID_SERVER_NTF_REPORT, &property.uuid);
    property.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_NOTIFY;
    ret = ssaps_add_property_sync(g_server_id, g_service_handle, &property, &g_property_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[RGB Server] 添加特征失败: %d\r\n", ret);
        return ret;
    }

    // 添加描述符
    ssaps_desc_info_t descriptor = {0};
    uint8_t ntf_value[] = {0x01, 0x0};
    descriptor.permissions = SSAP_PERMISSION_READ | SSAP_PERMISSION_WRITE;
    descriptor.operate_indication = SSAP_OPERATE_INDICATION_BIT_READ | SSAP_OPERATE_INDICATION_BIT_WRITE;
    descriptor.type = SSAP_DESCRIPTOR_CLIENT_CONFIGURATION;
    descriptor.value = ntf_value;
    descriptor.value_len = sizeof(ntf_value);
    ret = ssaps_add_descriptor_sync(g_server_id, g_service_handle, g_property_handle, &descriptor);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[RGB Server] 添加描述符失败: %d\r\n", ret);
        return ret;
    }

    // 启动服务
    ret = ssaps_start_service(g_server_id, g_service_handle);
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[RGB Server] 启动服务失败: %d\r\n", ret);
        return ret;
    }
    
    printf("[RGB Server] SLE服务创建成功: server_id:%u, service_hdl:%u, prop_hdl:%u\r\n", 
           g_server_id, g_service_handle, g_property_handle);
    return ERRCODE_SLE_SUCCESS;
}

// SLE 服务启动
static errcode_t sle_rgb_server_start(void)
{
    errcode_t ret;
    
    printf("[RGB Server] 正在启动SLE协议栈...\r\n");
    
    // 启用SLE
    ret = enable_sle();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[RGB Server] 启用SLE失败: %d\r\n", ret);
        return ret;
    }
    printf("[RGB Server] SLE协议栈已使能。\r\n");
    
    // 注册回调函数
    sle_conn_register_cbks();
    sle_ssaps_register_cbks();
    
    // 创建服务
    ret = sle_rgb_server_add();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[RGB Server] 错误：创建SLE服务失败！\r\n");
        return ret;
    }

    // 启动广播
    ret = sle_rgb_server_adv_init();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("[RGB Server] 错误：启动广播失败！\r\n");
        return ret;
    }
    
    printf("[RGB Server] SLE服务和广播已启动，等待客户端连接...\r\n");
    return ERRCODE_SLE_SUCCESS;
}

// 主初始化函数
static int sle_rgb_init(void)
{
    printf("\r\n=== RGB传感器服务器 (预设校准数据版) ===\r\n");
    osal_msleep(1000);

    // 1. 初始化传感器
    if (!TCS3200_Init()) {
        printf("[RGB Server] 传感器初始化失败\r\n");
        return -1;
    }

    // 2. 校准传感器
    printf("[RGB Server] 使用预设校准数据模式\r\n");
    if (!TCS3200_Init_Calibration_Data()) {
        printf("[RGB Server] 预设校准数据加载失败\r\n");
        return -1;
    }

    // 3. 启动SLE服务
    if (sle_rgb_server_start() != ERRCODE_SLE_SUCCESS) {
        printf("[RGB Server] SLE服务启动失败\r\n");
        return -1;
    }
    
    printf("[RGB Server] 系统初始化完成，等待客户端连接以开始RGB测量\r\n");
    
    // 主循环 - 保持任务运行
    while (1) {
        osal_msleep(10000); // 10秒检查一次
        uapi_watchdog_kick();
    }
    
    return 0;
}

// 程序入口
static void sle_rgb_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_rgb_init, 0, "RGB_Server_Task", RGB_KTHREAD_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, RGB_KTHREAD_PROI);
        printf("[RGB Server] 主任务创建成功\r\n");
    } else {
        printf("[RGB Server] 主任务创建失败\r\n");
    }
    osal_kthread_unlock();
}

// 应用入口
app_run(sle_rgb_entry);