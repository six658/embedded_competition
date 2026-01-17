#include "pinctrl.h"
#include "uart.h"
#include "osal_debug.h"
#include "soc_osal.h"
#include "app_init.h"
#include "string.h"
#include "cmsis_os2.h"
#include "pinctrl.h"
#include "gpio.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "platform_core_rom.h"
#include "UART2.h"
#include <stdio.h>  // 添加stdio.h用于sscanf函数

#define DELAY_TIME_MS 1
#define UART_RECV_SIZE 100  // 增加缓冲区大小以容纳完整定位数据



uint8_t gps_packet[GPS_PACKET_SIZE] = {0};  // 打包后的GPS数据


uint8_t uart2_recv[UART_RECV_SIZE] = {0};
volatile uint16_t recv_index = 0;  // 接收缓冲区索引
volatile uint8_t line_ready = 0;   // 行数据就绪标志

#define UART_INT_MODE 1

uart_buffer_config_t g_app_uart2_buffer_config = {
    .rx_buffer = uart2_recv,
    .rx_buffer_size = UART_RECV_SIZE
};

// 初始化 UART 引脚
void uart2_gpio_init(void)
{
    uapi_pin_set_mode(GPIO_07, PIN_MODE_2);
    uapi_pin_set_mode(GPIO_08, PIN_MODE_2);
}

// 初始化 UART 配置
void uart2_init_config(void)
{
    // 定义一个 uart_attr_t 类型的结构体变量 attr，用于存储 UART 的属性
    uart_attr_t attr = {
        .baud_rate = 115200, .data_bits = UART_DATA_BIT_8, .stop_bits = UART_STOP_BIT_1, .parity = UART_PARITY_NONE};

    uart_pin_config_t pin_config = {.tx_pin = GPIO_08, .rx_pin = GPIO_07, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
    uapi_uart_deinit(UART_BUS_2);
    int ret = uapi_uart_init(UART_BUS_2, &pin_config, &attr, NULL, &g_app_uart2_buffer_config);
    if (ret != 0) {
        printf("uart init failed ret = %02x\n", ret);
    }
}

// UART 接收完成回调函数 - 修改部分开始
#if (UART_INT_MODE)
void uart2_read_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    
    if (buffer == NULL || length == 0) {
        return;
    }
    
    // 复制数据到接收缓冲区
    const uint8_t *src = (const uint8_t *)buffer;
    for (uint16_t i = 0; i < length; i++) {
        // 检查缓冲区溢出
        if (recv_index < UART_RECV_SIZE) {
            // 将接收到的字符存入缓冲区
            uart2_recv[recv_index++] = src[i];
            
            // 检查是否接收到换行符（数据结束标志）
            if (src[i] == '\n') {
                line_ready = 1; // 设置行数据就绪标志
            }
        }
        else {
            // 缓冲区溢出，重置索引
            recv_index = 0;
        }
    }
}
#endif
// 修改部分结束

uint32_t uart2_send_buff(uint8_t *str, uint16_t len)
{
    uint32_t ret = 0;
   
    ret = uapi_uart_write(UART_BUS_2, str, len, 0xffffffff);
    if (ret != 0) {
        return ret;
    }
    return ret;
}


void uart2_init(void)
{
     //uint8_t len = 0;
     // 对 UART 相关的 GPIO 进行初始化
    uart2_gpio_init();
    // 对 UART 进行初始化配置
    uart2_init_config();
    // 如果定义了 UART_INT_MODE 宏，即使用中断模式
   

    // 注册串口回调函数
  
    if (uapi_uart_register_rx_callback(2, UART_RX_CONDITION_MASK_IDLE, 1, uart2_read_handler) == ERRCODE_SUCC) {
    }
   
       
    printf("uart2_init");
    
}

// 添加解析函数
void parse_location_data(void)
{
    // 转换为字符串以方便处理
    char str_buf[UART_RECV_SIZE + 1];
    memcpy(str_buf, uart2_recv, recv_index);
    str_buf[recv_index] = '\0';
    
    printf("Received data: %s\n", str_buf);
    
    // 查找 "Longitude:" 开始位置
    char *lon_start = strstr(str_buf, "Longitude:");
    if (lon_start == NULL) {
        printf("Longitude not found in data\n");
        return;
    }
    
    // 查找 "Latitude:" 开始位置
    char *lat_start = strstr(str_buf, "Latitude:");
    if (lat_start == NULL) {
        printf("Latitude not found in data\n");
        return;
    }
    
    // 移动指针到数值开始位置
    lon_start += 10; // strlen("Longitude:")
    lat_start += 9;  // strlen("Latitude:")
    
    // 提取经度值
    char *comma = strchr(lon_start, ',');
    if (comma != NULL) {
        *comma = '\0';
    }
    
    // 提取纬度值
    char *end = strchr(lat_start, '\r');
    if (end != NULL) {
        *end = '\0';
    } else {
        end = strchr(lat_start, '\n');
        if (end != NULL) {
            *end = '\0';
        }
    }
    
    double longitude_val = 0.0;
    double latitude_val = 0.0;
    
    // 将经度字符串转换为浮点数
    if (sscanf(lon_start, "%lf", &longitude_val) == 1) {
        printf("Longitude: %.6f\n", longitude_val);
    } else {
        printf("Failed to parse longitude\n");
    }
    
    // 将纬度字符串转换为浮点数
    if (sscanf(lat_start, "%lf", &latitude_val) == 1) {
        printf("Latitude: %.6f\n", latitude_val);
    } else {
        printf("Failed to parse latitude\n");
    }
    
    // 将经纬度值打包到gps_packet数组中
    memcpy(&gps_packet[0], &longitude_val, FLOAT_SIZE);         // 前8字节：经度
    memcpy(&gps_packet[FLOAT_SIZE], &latitude_val, FLOAT_SIZE); // 后8字节：纬度
    
    // 打印打包后的数据
    printf("GPS Packet: ");
    for (size_t i = 0; i < GPS_PACKET_SIZE; i++) {
        printf("%02X ", gps_packet[i]);
    }
    printf("\n");
}



// 主函数中处理定位数据的部分
void GPS_Info(void)
{
    
        // 处理接收到的数据
        parse_location_data();
            
        // 重置接收缓冲区
        memset(uart2_recv, 0, UART_RECV_SIZE);
        recv_index = 0;
        line_ready = 0;
            
        // 这里可以添加处理定位数据的代码
        // 例如：根据经纬度值执行相应的操作
}