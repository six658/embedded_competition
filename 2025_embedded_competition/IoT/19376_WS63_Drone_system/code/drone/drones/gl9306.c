/**
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: UART Sample Source with Optical Flow Processing. \n
 *
 * History: \n
 * 2023-06-29, Create file. \n
 * 2023-11-15, Add optical flow distance conversion. \n
 */
#include "pinctrl.h"
#include "soc_osal.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "user_drone.h"
#include <string.h>
#include <math.h>  // 添加数学函数支持
#include "stdio.h"

#define OPTICAL_FLOW_PACKET_SIZE  9    // 光流数据包固定9字节
#define OPTICAL_FLOW_HEADER       0xFE // 包头标识
#define OPTICAL_FLOW_FOOTER       0xAA // 包尾标识

#define UART_BAUDRATE                      19200
#define UART_DATA_BITS                     3
#define UART_STOP_BITS                     1
#define UART_PARITY_BIT                    0
#define UART_TRANSFER_SIZE                 512
#define CONFIG_UART_INT_WAIT_MS            5

#define UART_TASK_STACK_SIZE               0x1000
#define UART_TASK_DURATION_MS              1000
#define UART_TASK_PRIO                     (osPriority_t)(17)
#define CONFIG_UART_POLL_TRANSFER_MODE

// 新增校准参数默认值
#define DEFAULT_HEIGHT             1.0f    // 默认高度0.1米
#define DEFAULT_CONVERSION_FACTOR  0.001f  // 默认转换系数

char buffer_flow[128];

#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
static uint8_t g_app_uart_tx_buff[UART_TRANSFER_SIZE] = "Optical Flow Processing";
#endif
static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = { 0 };

static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};

#define CONFIG_UART_TXD_PIN        8
#define CONFIG_UART_RXD_PIN        7
#define CONFIG_UART_BUS_ID         2

// 光流数据结构体（增强版）
typedef struct {
    int16_t delta_x;      // X轴位移值（像素）
    int16_t delta_y;      // Y轴位移值（像素）
    float distance_x;     // X轴实际位移（米）
    float distance_y;     // Y轴实际位移（米）
    uint8_t quality;      // 图像质量
    uint32_t packet_count;// 成功接收包计数
    uint32_t error_count; // 校验错误计数
    float total_distance_x;   // X轴累积位移(米)
    float total_distance_y;   // Y轴累积位移(米)
} OpticalFlowData;

static OpticalFlowData g_flow_data = {
    .total_distance_x = 0,
    .total_distance_y = 0
}; // 全局光流数据结构体
static uint8_t g_flow_rx_buffer[OPTICAL_FLOW_PACKET_SIZE]; // 专用接收缓冲区

// 新增全局参数
static float g_height = DEFAULT_HEIGHT;           // 当前高度（米）
static float g_conversion_factor = DEFAULT_CONVERSION_FACTOR; // 转换系数

// 新增：安装角度（度）
static float g_installation_angle = 0.0f; 

/* 新增参数设置接口 */
void set_optical_flow_params(float height, float conversion_factor, float angle)
{
    g_height = height;
    g_conversion_factor = conversion_factor;
    g_installation_angle = angle;
}

/* 距离转换函数 */
static void convert_to_distance(OpticalFlowData* data)
{
    // 基本转换：像素位移 → 物理距离
    float instant_x = data->delta_x * g_height * g_conversion_factor;
    float instant_y = data->delta_y * g_height * g_conversion_factor;



    data->distance_x = instant_x;
    data->distance_y = instant_y;
    
    if(instant_x<=0.001&&instant_x>=-0.001) instant_x = 0;
    if(instant_y<=0.001&&instant_y>=-0.001) instant_y = 0;
    data->total_distance_x += instant_x;
    data->total_distance_y += instant_y;
    // 坐标系旋转处理（考虑传感器安装角度）
    if (fabsf(g_installation_angle) > 0.1f) {
        float rad = g_installation_angle * M_PI / 180.0f;
        float cos_angle = cosf(rad);
        float sin_angle = sinf(rad);
        
        float x = data->distance_x;
        float y = data->distance_y;
        
        data->distance_x = x * cos_angle - y * sin_angle;
        data->distance_y = x * sin_angle + y * cos_angle;
    }
}

/* 光流数据解析函数 */
static void optical_flow_parse(const uint8_t* data)
{
    /* 1. 基础校验 */
    if (data[0] != OPTICAL_FLOW_HEADER ||   // 包头校验
        data[8] != OPTICAL_FLOW_FOOTER ||   // 包尾校验
        data[1] != 0x04) {                  // 数据长度校验
        g_flow_data.error_count++;
        return;
    }

    /* 2. 校验和计算 */
    uint8_t calc_checksum = (uint8_t)(data[2] + data[3] + data[4] + data[5]);
    if (calc_checksum != data[6]) {
        g_flow_data.error_count++;
        return;
    }

    /* 
     * 3. 位移数据解析 
     * 参考图四数据格式：
     * [](@replace=1)

     * 字节3-4: X轴位移 (低字节在前)
     * 字节5-6: Y轴位移 (低字节在前)
     */
    g_flow_data.delta_x = (int16_t)((data[3] << 8) | data[2]);
    g_flow_data.delta_y = (int16_t)((data[5] << 8) | data[4]);
    
    /* 4. 质量数据保存 */
    g_flow_data.quality = data[7];
    
    /* 5. 转换为实际距离 */
    convert_to_distance(&g_flow_data);
    
    /* 6. 更新包计数 */
    g_flow_data.packet_count++;
}

static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_2);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_2);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity = UART_PARITY_BIT
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_UART_BUS_ID); 
    uapi_uart_init(CONFIG_UART_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
}

#if defined(CONFIG_UART_INT_TRANSFER_MODE)
static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART_BUS_ID);
        return;
    }

    uint8_t *buff = (uint8_t *)buffer;
    if (memcpy_s(g_app_uart_rx_buff, length, buff, length) != EOK) {
        osal_printk("uart%d int mode data copy fail!\r\n", CONFIG_UART_BUS_ID);
        return;
    }
    g_app_uart_int_rx_flag = 1;
}

static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    uint8_t *buff = (void *)buffer;
    for (uint32_t i = 0; i < length; i++) {
        osal_printk("uart%d write data[%d] = %d\r\n", CONFIG_UART_BUS_ID, i, buff[i]);
    }
}
#endif

void gl9306_data(void)
{
    uint16_t received = uapi_uart_read(CONFIG_UART_BUS_ID, 
                                          g_flow_rx_buffer,
                                          OPTICAL_FLOW_PACKET_SIZE,
                                          CONFIG_UART_INT_WAIT_MS);
        
        if (received == OPTICAL_FLOW_PACKET_SIZE) {
            optical_flow_parse(g_flow_rx_buffer);  // 解析有效数据包
            
            // 输出距离信息
            sprintf(buffer_flow,"Total: X=%.3fm Y=%.3fm | Instant: X=%.3f Y=%.3f\n",
            g_flow_data.total_distance_x,
            g_flow_data.total_distance_y,
            g_flow_data.distance_x,
            g_flow_data.distance_y);


            osal_printk(buffer_flow);
        } 
        else if (received > 0) {
            // 处理不完整包
            osal_printk("Flow: Incomplete packet! Size=%u\r\n", received);
            g_flow_data.error_count++;
        }

}

/* 光流处理主任务 */
void *optical_flow_task(const char *arg)
{
    unused(arg);
    app_uart_init_pin();
    app_uart_init_config();

    // 初始化参数（可在外部调整）
    set_optical_flow_params(DEFAULT_HEIGHT, DEFAULT_CONVERSION_FACTOR, 0.0f);
    
    while (1) {
        // 精确接收9字节数据包
        uint16_t received = uapi_uart_read(CONFIG_UART_BUS_ID, 
                                          g_flow_rx_buffer,
                                          OPTICAL_FLOW_PACKET_SIZE,
                                          CONFIG_UART_INT_WAIT_MS);
        
        if (received == OPTICAL_FLOW_PACKET_SIZE) {
            optical_flow_parse(g_flow_rx_buffer);  // 解析有效数据包
            
            // 输出距离信息
            sprintf(buffer_flow,"Total: X=%.3fm Y=%.3fm | Instant: X=%.3f Y=%.3f\n",
            g_flow_data.total_distance_x,
            g_flow_data.total_distance_y,
            g_flow_data.distance_x,
            g_flow_data.distance_y);


            osal_printk(buffer_flow);
        } 
        else if (received > 0) {
            // 处理不完整包
            osal_printk("Flow: Incomplete packet! Size=%u\r\n", received);
            g_flow_data.error_count++;
        }
        
        osal_msleep(40);  // 适当降低CPU占用
    }
    
    return NULL;
}

/* 对外接口函数 */
// 获取最新光流数据
void get_optical_flow_data(OpticalFlowData* out_data)
{
    memcpy(out_data, &g_flow_data, sizeof(OpticalFlowData));
}

// 重置光流统计数据
void reset_optical_flow_stats(void)
{
    g_flow_data.packet_count = 0;
    g_flow_data.error_count = 0;
}

// 手动触发校准（示例）
void calibrate_optical_flow(float known_distance)
{
    if (g_flow_data.packet_count > 10 && known_distance > 0.1f) {
        // 计算平均位移
        float avg_delta = (fabsf(g_flow_data.delta_x) + fabsf(g_flow_data.delta_y)) / 2.0f;
        
        // 计算新的转换系数
        float new_factor = known_distance / (avg_delta * g_height);
        
        // 应用新系数
        g_conversion_factor = new_factor;
        sprintf(buffer_flow,"Calibration: New factor=%.6f\n", new_factor);
        osal_printk(buffer_flow);
        
        // 重置统计
        reset_optical_flow_stats();
    }
}