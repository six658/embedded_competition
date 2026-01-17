#include "app_init.h"
#include "systick.h"
#include "tcxo.h"
#include "los_memory.h"
#include "securec.h"
#include "soc_osal.h"
#include "common_def.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "sle_rgb_client.h"

#undef THIS_FILE_ID
#define THIS_FILE_ID BTH_GLE_SAMPLE_UUID_CLIENT

#define SLE_MTU_SIZE_DEFAULT        1500
#define SLE_SEEK_INTERVAL_DEFAULT   100
#define SLE_SEEK_WINDOW_DEFAULT     100
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16
#define SPEED_DEFAULT_CONN_INTERVAL 0x14
#define SPEED_DEFAULT_TIMEOUT_MULTIPLIER 0x1f4
#define SPEED_DEFAULT_SCAN_INTERVAL 400
#define SPEED_DEFAULT_SCAN_WINDOW 20

// RGB数据结构体
typedef struct {
    uint8_t red;
    uint8_t green;
    uint8_t blue;
    uint32_t timestamp;
    uint16_t brightness;
} rgb_data_t;

static int g_recv_pkt_num = 0;
static uint64_t g_count_before_get_us;
static uint64_t g_count_after_get_us;
static uint32_t g_rgb_count = 0;  // RGB数据接收计数

#ifdef CONFIG_LARGE_THROUGHPUT_CLIENT
#define RECV_PKT_CNT 1000
#else
#define RECV_PKT_CNT 1
#endif
static int g_rssi_sum = 0;
static int g_rssi_number = 0;

static sle_announce_seek_callbacks_t g_seek_cbk = {0};
static sle_connection_callbacks_t    g_connect_cbk = {0};
static ssapc_callbacks_t             g_ssapc_cbk = {0};
static sle_addr_t                    g_remote_addr = {0};
static uint16_t                      g_conn_id = 0;
static ssapc_find_service_result_t   g_find_service_result = {0};

// 函数前向声明
static void process_rgb_data(uint8_t *data, uint16_t len);
static const char* get_color_name(uint8_t r, uint8_t g, uint8_t b);
static void print_rgb_analysis(rgb_data_t *rgb);
void sle_start_scan(void);
int sle_rgb_client_init(void); // 修正: 确保声明和定义一致


static const char* get_color_name(uint8_t r, uint8_t g, uint8_t b)
{
    uint16_t total = r + g + b;
    
    if (total < 50) {
        return "BLACK";
    } else if (total > 600) {
        return "WHITE";
    } else if (r > g && r > b && r > 150) {
        return "RED";
    } else if (g > r && g > b && g > 150) {
        return "GREEN";
    } else if (b > r && b > g && b > 150) {
        return "BLUE";
    } else if (r > 150 && g > 150 && b < 100) {
        return "YELLOW";
    } else if (r > 150 && g < 100 && b > 150) {
        return "MAGENTA";
    } else if (r < 100 && g > 150 && b > 150) {
        return "CYAN";
    } else {
        return "MIXED";
    }
}

static void print_rgb_analysis(rgb_data_t *rgb)
{
    printf("\r\n========== RGB数据分析 ==========\r\n");
    printf("接收次数: %u\r\n", g_rgb_count);
    printf("RGB值: R=%d, G=%d, B=%d\r\n", rgb->red, rgb->green, rgb->blue);
    printf("亮度: %d\r\n", rgb->brightness);
    printf("主要颜色: %s\r\n", get_color_name(rgb->red, rgb->green, rgb->blue));
    printf("时间戳: %u\r\n", rgb->timestamp);
    
    if (rgb->brightness > 0) {
        float r_ratio = (float)rgb->red / rgb->brightness * 100;
        float g_ratio = (float)rgb->green / rgb->brightness * 100;
        float b_ratio = (float)rgb->blue / rgb->brightness * 100;
        printf("颜色比例: R=%.1f%%, G=%.1f%%, B=%.1f%%\r\n", r_ratio, g_ratio, b_ratio);
    }
    printf("================================\r\n");
}

static void process_rgb_data(uint8_t *data, uint16_t len)
{
    rgb_data_t rgb_data = {0};
    
    if (len < sizeof(rgb_data_t)) {
        printf("警告: 接收到的数据长度不足 (期望:%zu, 实际:%d)\r\n", 
               sizeof(rgb_data_t), len);
        
        if (len >= 3) {
            rgb_data.red = data[0];
            rgb_data.green = data[1];
            rgb_data.blue = data[2];
            rgb_data.brightness = rgb_data.red + rgb_data.green + rgb_data.blue;
            rgb_data.timestamp = g_rgb_count;
        } else {
            printf("错误: 数据长度太短，无法解析RGB值\r\n");
            return;
        }
    } else {
        (void)memcpy_s(&rgb_data, sizeof(rgb_data_t), data, sizeof(rgb_data_t));
    }
    
    g_rgb_count++;
    
    printf("\r\n[SLE RGB] 收到第%u个RGB数据包\r\n", g_rgb_count);
    print_rgb_analysis(&rgb_data);
    
    printf("RGB_DATA:%d,%d,%d,%d,%u\r\n", 
           rgb_data.red, rgb_data.green, rgb_data.blue, 
           rgb_data.brightness, g_rgb_count);
}

void sle_sample_sle_enable_cbk(errcode_t status)
{
    if (status == 0) {
        printf("[Client] SLE使能成功，开始扫描...\r\n");
        sle_start_scan();
    } else {
        printf("[Client] SLE使能失败，状态码: %d\r\n", status);
    }
}

void sle_sample_seek_enable_cbk(errcode_t status)
{
    if (status == 0) {
        printf("[Client] 扫描启动成功\r\n");
    } else {
        printf("[Client] 扫描启动失败，状态码: %d\r\n", status);
    }
}

void sle_sample_seek_disable_cbk(errcode_t status)
{
    if (status == 0) {
        printf("[Client] 扫描停止，开始连接远程设备...\r\n");
        (void)sle_connect_remote_device(&g_remote_addr);
    }
}

void sle_sample_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data != NULL) {
        uint8_t target_mac[SLE_ADDR_LEN] = {0x11, 0x22, 0x33, 0x44, 0x55, 0x66};
        
        printf("[Client] 发现设备: %02x:%02x:%02x:%02x:%02x:%02x\r\n",
               seek_result_data->addr.addr[0], seek_result_data->addr.addr[1],
               seek_result_data->addr.addr[2], seek_result_data->addr.addr[3],
               seek_result_data->addr.addr[4], seek_result_data->addr.addr[5]);
        
        if (memcmp(seek_result_data->addr.addr, target_mac, SLE_ADDR_LEN) == 0) {
            printf("[Client] 找到目标设备，准备连接\r\n");
            (void)memcpy_s(&g_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
            (void)sle_stop_seek();
        }
    }
}

static void sle_rgb_notification_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(client_id);
    unused(status);
    
    if (data == NULL || data->data == NULL || data->data_len == 0) {
        printf("警告: 接收到空数据包\r\n");
        return;
    }
    
    (void)sle_read_remote_device_rssi(conn_id);
    
    printf("[SLE] 接收到数据包，长度: %d字节\r\n", data->data_len);
    process_rgb_data(data->data, data->data_len);
    
    if (g_recv_pkt_num == 0) {
        g_count_before_get_us = uapi_tcxo_get_us();
    } else if (g_recv_pkt_num == RECV_PKT_CNT) {
        g_count_after_get_us = uapi_tcxo_get_us();
        float time = (float)(g_count_after_get_us - g_count_before_get_us) / 1000000.0f;
        printf("传输统计: 时间=%.2fs, 包数=%d\r\n", time, RECV_PKT_CNT);
        g_recv_pkt_num = -1; // Reset counter after printing
        g_count_before_get_us = g_count_after_get_us;
    }
    g_recv_pkt_num++;
}

static void sle_rgb_indication_cb(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data,
    errcode_t status)
{
    unused(status);
    unused(conn_id);
    unused(client_id);
    
    if (data != NULL && data->data != NULL) {
        printf("[SLE Indication] 接收到RGB指示数据: 长度=%d\r\n", data->data_len);
        process_rgb_data(data->data, data->data_len);
    }
}

void sle_sample_seek_cbk_register(void)
{
    g_seek_cbk.sle_enable_cb = sle_sample_sle_enable_cbk;
    g_seek_cbk.seek_enable_cb = sle_sample_seek_enable_cbk;
    g_seek_cbk.seek_disable_cb = sle_sample_seek_disable_cbk;
    g_seek_cbk.seek_result_cb = sle_sample_seek_result_info_cbk;
}

void sle_sample_connect_state_changed_cbk(uint16_t conn_id, const sle_addr_t *addr,
    sle_acb_state_t conn_state, sle_pair_state_t pair_state, sle_disc_reason_t disc_reason)
{
    unused(addr);
    printf("[Client] 连接状态变化 - ID:%d, 状态:%d, 配对:%d\r\n", 
           conn_id, conn_state, pair_state);
    
    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        printf("[Client] 设备已连接\r\n");
        if (pair_state == SLE_PAIR_NONE) {
            printf("[Client] 开始配对...\r\n");
            (void)sle_pair_remote_device(&g_remote_addr);
        }
        g_conn_id = conn_id;
    } else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        printf("[Client] 设备已断开连接，原因: 0x%x\r\n", disc_reason);
    }
}

void sle_sample_pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    unused(addr);
    printf("[Client] 配对完成 - 连接ID:%d, 状态:%d\r\n", conn_id, status);
    
    if (status == 0) {
        printf("[Client] 配对成功，开始信息交换...\r\n");
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        (void)ssapc_exchange_info_req(1, g_conn_id, &info);
    } else {
        printf("[Client] 配对失败\r\n");
    }
}

void sle_sample_update_cbk(uint16_t conn_id, errcode_t status, const sle_connection_param_update_evt_t *param)
{
    unused(status);
    printf("[Client] 连接参数更新 - ID:%d, 间隔:%02x\r\n", conn_id, param->interval);
}

void sle_sample_update_req_cbk(uint16_t conn_id, errcode_t status, const sle_connection_param_update_req_t *param)
{
    unused(conn_id);
    unused(status);
    printf("[Client] 连接参数更新请求 - 最小间隔:%02x, 最大间隔:%02x\r\n",
           param->interval_min, param->interval_max);
}

void sle_sample_read_rssi_cbk(uint16_t conn_id, int8_t rssi, errcode_t status)
{
    unused(conn_id);
    unused(status);
    g_rssi_sum += rssi;
    g_rssi_number++;
    if (g_rssi_number >= RECV_PKT_CNT) {
        printf("信号强度平均值: %d dBm\r\n", g_rssi_sum / g_rssi_number);
        g_rssi_sum = 0;
        g_rssi_number = 0;
    }
}

void sle_sample_connect_cbk_register(void)
{
    g_connect_cbk.connect_state_changed_cb = sle_sample_connect_state_changed_cbk;
    g_connect_cbk.pair_complete_cb = sle_sample_pair_complete_cbk;
    g_connect_cbk.connect_param_update_req_cb = sle_sample_update_req_cbk;
    g_connect_cbk.connect_param_update_cb = sle_sample_update_cbk;
    g_connect_cbk.read_rssi_cb = sle_sample_read_rssi_cbk;
}

void sle_sample_exchange_info_cbk(uint8_t client_id, uint16_t conn_id, ssap_exchange_info_t *param,
    errcode_t status)
{
    printf("[Client] 信息交换完成 - 客户端ID:%d, 状态:%d\r\n", client_id, status);
    if (param) {
        printf("[Client] MTU大小: %d, 版本: %d\r\n", param->mtu_size, param->version);
    }

    ssapc_find_structure_param_t find_param = {0};
    find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;
    find_param.start_hdl = 1;
    find_param.end_hdl = 0xFFFF;
    (void)ssapc_find_structure(0, conn_id, &find_param);
}

void sle_sample_find_structure_cbk(uint8_t client_id, uint16_t conn_id, ssapc_find_service_result_t *service,
    errcode_t status)
{
    printf("[Client] 发现服务 - 客户端:%d, 连接:%d, 状态:%d\r\n", client_id, conn_id, status);
    if (service) {
        printf("[Client] 服务句柄范围: 0x%02x - 0x%02x\r\n", service->start_hdl, service->end_hdl);
        g_find_service_result.start_hdl = service->start_hdl;
        g_find_service_result.end_hdl = service->end_hdl;
        (void)memcpy_s(&g_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
    }
}

void sle_sample_find_structure_cmp_cbk(uint8_t client_id, uint16_t conn_id,
    ssapc_find_structure_result_t *structure_result, errcode_t status)
{
    unused(conn_id);
    unused(structure_result);
    printf("[Client] 服务发现完成 - 客户端:%d, 状态:%d\r\n", client_id, status);
    
    if (status == 0) {
        printf("[Client] 准备开始接收RGB数据...\r\n");
        uint8_t start_cmd[] = "START_RGB";
        uint8_t len = sizeof(start_cmd) - 1;
        ssapc_write_param_t param = {0};
        param.handle = g_find_service_result.start_hdl + 2; // 通常特征值句柄在服务句柄之后
        param.type = SSAP_PROPERTY_TYPE_VALUE;
        param.data_len = len;
        param.data = start_cmd;
        (void)ssapc_write_req(0, g_conn_id, &param);
    }
}

void sle_sample_find_property_cbk(uint8_t client_id, uint16_t conn_id,
    ssapc_find_property_result_t *property, errcode_t status)
{
    unused(property); // 修正: 处理未使用的参数
    printf("[Client] 发现属性 - 客户端:%d, 连接:%d, 状态:%d\r\n", 
           client_id, conn_id, status);
}

void sle_sample_write_cfm_cbk(uint8_t client_id, uint16_t conn_id, ssapc_write_result_t *write_result,
    errcode_t status)
{
    unused(conn_id);
    unused(write_result);
    printf("[Client] 写入确认 - 客户端:%d, 状态:%d\r\n", client_id, status);
    if (status == 0) {
        printf("[Client] 命令发送成功，等待RGB数据...\r\n");
    }
}

void sle_sample_read_cfm_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *read_data,
    errcode_t status)
{
    printf("[Client] 读取确认 - 客户端:%d, 连接:%d, 状态:%d\r\n", client_id, conn_id, status);
    
    if (status == 0 && read_data != NULL) {
        printf("[Client] 读取数据长度: %d\r\n", read_data->data_len);
        if (read_data->data_len >= 3) {
            process_rgb_data(read_data->data, read_data->data_len);
        }
    }
}

void sle_sample_ssapc_cbk_register(ssapc_notification_callback notification_cb,
    ssapc_indication_callback indication_cb)
{
    g_ssapc_cbk.exchange_info_cb = sle_sample_exchange_info_cbk;
    g_ssapc_cbk.find_structure_cb = sle_sample_find_structure_cbk;
    g_ssapc_cbk.find_structure_cmp_cb = sle_sample_find_structure_cmp_cbk;
    g_ssapc_cbk.ssapc_find_property_cbk = sle_sample_find_property_cbk;
    g_ssapc_cbk.write_cfm_cb = sle_sample_write_cfm_cbk;
    g_ssapc_cbk.read_cfm_cb = sle_sample_read_cfm_cbk;
    g_ssapc_cbk.notification_cb = notification_cb;
    g_ssapc_cbk.indication_cb = indication_cb;
}

void sle_speed_connect_param_init(void)
{
    sle_default_connect_param_t param = {0};
    param.enable_filter_policy = 0;
    param.gt_negotiate = 0;
    param.initiate_phys = 1;
    param.max_interval = SPEED_DEFAULT_CONN_INTERVAL;
    param.min_interval = SPEED_DEFAULT_CONN_INTERVAL;
    param.scan_interval = SPEED_DEFAULT_SCAN_INTERVAL;
    param.scan_window = SPEED_DEFAULT_SCAN_WINDOW;
    param.timeout = SPEED_DEFAULT_TIMEOUT_MULTIPLIER;
    (void)sle_default_connection_param_set(&param);
}

void sle_client_init(ssapc_notification_callback notification_cb, ssapc_indication_callback indication_cb)
{
    uint8_t local_addr[SLE_ADDR_LEN] = {0x13, 0x67, 0x5c, 0x07, 0x00, 0x52};
    sle_addr_t local_address;
    local_address.type = 0;
    (void)memcpy_s(local_address.addr, SLE_ADDR_LEN, local_addr, SLE_ADDR_LEN);
    
    printf("[Client] 初始化SLE客户端...\r\n");
    
    sle_sample_seek_cbk_register();
    sle_speed_connect_param_init();
    sle_sample_connect_cbk_register();
    sle_sample_ssapc_cbk_register(notification_cb, indication_cb);
    (void)sle_announce_seek_register_callbacks(&g_seek_cbk);
    (void)sle_connection_register_callbacks(&g_connect_cbk);
    (void)ssapc_register_callbacks(&g_ssapc_cbk);
    (void)enable_sle();
    (void)sle_set_local_addr(&local_address);
    
    printf("[Client] SLE客户端初始化完成\r\n");
}

void sle_start_scan(void)
{
    printf("[Client] 开始扫描SLE设备...\r\n");
    
    sle_seek_param_t param = {0};
    param.own_addr_type = 0;
    param.filter_duplicates = 0;
    param.seek_filter_policy = 0;
    param.seek_phys = 1;
    param.seek_type[0] = 0;
    param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;
    param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;
    (void)sle_set_seek_param(&param);
    (void)sle_start_seek();
}

int sle_rgb_client_init(void)
{
    printf("=== SLE RGB数据接收客户端启动 ===\r\n");
    printf("等待1秒后开始初始化...\r\n");
    osal_msleep(1000);
    
    sle_client_init(sle_rgb_notification_cb, sle_rgb_indication_cb);
    
    printf("客户端初始化完成，等待RGB数据传输...\r\n");
    return 0;
}

#define SLE_RGB_CLIENT_TASK_PRIO 26
#define SLE_RGB_CLIENT_STACK_SIZE 0x2000

static void sle_rgb_client_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_rgb_client_init, 0, 
                                      "RGBClientTask", SLE_RGB_CLIENT_STACK_SIZE);
    if (task_handle != NULL) {
        (void)osal_kthread_set_priority(task_handle, SLE_RGB_CLIENT_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

// 运行RGB客户端
app_run(sle_rgb_client_entry);