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

#include "pinctrl.h"
#include "uart.h"
#include "watchdog.h"
#include "osal_debug.h"
#include "soc_osal.h"
#include "app_init.h"
#include "driver/uart.h"
#include "driver/pinctrl.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <time.h>

// WHEELTEC_G60模块配置
#define GPS_UART_BAUDRATE 9600  // 先尝试9600波特率，确保兼容性
#define GPS_UART_DATA_BITS UART_DATA_BIT_8
#define GPS_UART_STOP_BITS UART_STOP_BIT_1
#define GPS_UART_PARITY_BIT UART_PARITY_NONE
#define GPS_UART_BUFFER_SIZE 1024  // 减小缓冲区，避免数据堆积
#define CONFIG_GPS_UART_TXD_PIN 15
#define CONFIG_GPS_UART_RXD_PIN 16
#define CONFIG_GPS_UART_PIN_MODE 1
#define CONFIG_GPS_UART_BUS_ID 1

// GPS任务配置
#define GPS_TASK_STACK_SIZE 0x1000
#define GPS_TASK_DURATION_MS 50   // 减少延时，提高数据接收频率
#define GPS_TASK_PRIO 17

// NMEA语句最大长度
#define NMEA_MAX_LENGTH 128

// 波特率测试列表
static const int baud_rates[] = {9600, 4800, 38400, 57600, 115200};
#define BAUD_RATE_COUNT 5

// GPS数据结构
typedef struct {
    float latitude;      // 纬度
    float longitude;     // 经度
    float altitude;      // 海拔
    float speed;         // 速度
    float course;        // 航向
    int satellites;      // 卫星数量
    char timestamp[16];  // 时间戳
    char date[16];       // 日期
    bool valid;          // 数据是否有效
    int fix_quality;     // 定位质量
    float hdop;          // 水平精度因子
    float vdop;          // 垂直精度因子
    float pdop;          // 位置精度因子
    char fix_mode[8];    // 定位模式
} gps_data_t;

static uint8_t g_gps_uart_rx_buff[GPS_UART_BUFFER_SIZE] = {0};
static gps_data_t g_gps_data = {0};

// 统计变量
static int checksum_errors = 0;
static int nmea_messages = 0;
static int total_bytes_received = 0;
static int current_baud_rate = 9600;
static bool baud_rate_detected = false;

// 改进的数据缓冲区管理
static char g_data_buffer[2048] = {0};
static int g_buffer_pos = 0;
static int g_buffer_overflow_count = 0;

// 数据范围跟踪变量
static struct {
    char time_min[16];
    char time_max[16];
    float lat_min;
    float lat_max;
    float lon_min;
    float lon_max;
    float alt_min;
    float alt_max;
    int sat_min;
    int sat_max;
    bool initialized;
} g_data_range = {0};



// 前向声明
static void update_data_range(void);

// 改进的 NMEA 校验和验证
static bool verify_nmea_checksum(const char* line) {
    if (!line || strlen(line) < 4) return false;
    
    char *asterisk = strchr(line, '*');
    if (!asterisk) return false;
    
    // 确保校验和部分有足够的字符
    if (strlen(asterisk) < 3) return false;
    
    // 检查校验和格式是否正确（应该是2位十六进制）
    char checksum_str[3] = {0};
    strncpy(checksum_str, asterisk + 1, 2);
    
    // 验证校验和字符是否为有效的十六进制
    for (int i = 0; i < 2; i++) {
        if (!((checksum_str[i] >= '0' && checksum_str[i] <= '9') ||
              (checksum_str[i] >= 'A' && checksum_str[i] <= 'F') ||
              (checksum_str[i] >= 'a' && checksum_str[i] <= 'f'))) {
            return false;
        }
    }
    
    // 计算校验和
    unsigned char checksum = 0;
    for (const char* p = line + 1; p < asterisk; p++) {
        checksum ^= *p;
    }
    
    // 解析期望的校验和
    unsigned char expected_checksum = 0;
    if (sscanf(asterisk + 1, "%2hhx", &expected_checksum) != 1) {
        return false;
    }
    
    return checksum == expected_checksum;
}

// 设置GPS模块引脚
static void gps_uart_init_pin(void)
{
    printf("GPS: 初始化引脚配置...\r\n");
    int tx_result = uapi_pin_set_mode(CONFIG_GPS_UART_TXD_PIN, CONFIG_GPS_UART_PIN_MODE);
    int rx_result = uapi_pin_set_mode(CONFIG_GPS_UART_RXD_PIN, CONFIG_GPS_UART_PIN_MODE);
    printf("GPS: 引脚配置结果 - TX:%d (结果:%d), RX:%d (结果:%d)\r\n", 
           CONFIG_GPS_UART_TXD_PIN, tx_result, CONFIG_GPS_UART_RXD_PIN, rx_result);
}

// 初始化GPS串口配置
static void gps_uart_init_config(void)
{
    printf("GPS: 初始化串口配置...\r\n");
    
    uart_attr_t attr = {
        .baud_rate = current_baud_rate,
        .data_bits = GPS_UART_DATA_BITS,
        .stop_bits = GPS_UART_STOP_BITS,
        .parity = GPS_UART_PARITY_BIT,
        .flow_ctrl = UART_FLOW_CTRL_SOFT
    };

    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_GPS_UART_TXD_PIN, 
        .rx_pin = CONFIG_GPS_UART_RXD_PIN, 
        .cts_pin = PIN_NONE, 
        .rts_pin = PIN_NONE
    };
    
    printf("GPS: UART配置 - 波特率:%d, 数据位:%d, 停止位:%d, 校验位:%d\r\n", 
           current_baud_rate, GPS_UART_DATA_BITS, GPS_UART_STOP_BITS, GPS_UART_PARITY_BIT);
    printf("GPS: UART引脚 - TX:%d, RX:%d\r\n", pin_config.tx_pin, pin_config.rx_pin);
    
    int deinit_result = uapi_uart_deinit(CONFIG_GPS_UART_BUS_ID);
    printf("GPS: UART反初始化结果: %d\r\n", deinit_result);
    
    uart_buffer_config_t uart_buffer_config = {
        .rx_buffer = g_gps_uart_rx_buff,
        .rx_buffer_size = GPS_UART_BUFFER_SIZE
    };
    
    int res = uapi_uart_init(CONFIG_GPS_UART_BUS_ID, &pin_config, &attr, NULL, &uart_buffer_config);
    if (res != 0) {
        printf("GPS: UART初始化失败 res = %d (0x%02x)\r\n", res, res);
    } else {
        printf("GPS: UART初始化成功 - 波特率:%d\r\n", current_baud_rate);
    }
}

// 简化的波特率检测函数
static bool detect_baud_rate(void)
{
    printf("GPS: 开始波特率自动检测...\r\n");
    
    for (int i = 0; i < BAUD_RATE_COUNT; i++) {
        current_baud_rate = baud_rates[i];
        printf("GPS: 测试波特率: %d\r\n", current_baud_rate);
        
        // 重新初始化UART
        gps_uart_init_config();
        
        // 等待一段时间接收数据
        int total_received = 0;
        int valid_chars = 0;
        
        for (int j = 0; j < 50; j++) {  // 减少测试次数，避免崩溃
            memset(g_gps_uart_rx_buff, 0, GPS_UART_BUFFER_SIZE);
            int received = uapi_uart_read(CONFIG_GPS_UART_BUS_ID, g_gps_uart_rx_buff, GPS_UART_BUFFER_SIZE, 10);
            
            if (received > 0) {
                total_received += received;
                
                // 检查是否包含可打印字符
                for (int k = 0; k < received; k++) {
                    uint8_t byte = g_gps_uart_rx_buff[k];
                    if (byte >= 32 && byte <= 126) {
                        valid_chars++;
                    }
                }
            }
            
            osal_mdelay(10);  // 增加延时
        }
        
        printf("GPS: 波特率 %d - 接收字节: %d, 有效字符: %d\r\n", 
               current_baud_rate, total_received, valid_chars);
        
        // 如果有效字符比例较高，认为找到了正确的波特率
        if (total_received > 0 && (float)valid_chars / total_received > 0.5) {
            printf("GPS: 找到正确波特率: %d (有效字符比例: %.1f%%)\r\n", 
                   current_baud_rate, (float)valid_chars / total_received * 100);
            baud_rate_detected = true;
            return true;
        }
    }
    
    printf("GPS: 波特率检测失败，使用默认波特率: %d\r\n", current_baud_rate);
    return false;
}

// 配置WHEELTEC_G60模块
static void configure_g60_module(void)
{
    printf("GPS: 配置WHEELTEC_G60模块...\r\n");
    
    // G60模块专用配置命令 - 优化配置，减少数据输出
    const char* config_commands[] = {
        "$PMTK314,0,1,0,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0,0*28\r\n",  // 只输出GGA和RMC
        "$PMTK220,1000*1F\r\n",  // 设置输出频率为1Hz
        "$PMTK314,0,1,0,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0,0*29\r\n",  // 启用GSA语句
        "$PMTK314,0,1,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0*2A\r\n",  // 启用GSV语句
        "$PMTK314,0,1,0,1,1,1,0,0,0,0,0,0,0,0,0,0,0,0,0*2A\r\n"   // 禁用其他不必要的数据
    };
    
    for (int i = 0; i < 5; i++) {
        uapi_uart_write(CONFIG_GPS_UART_BUS_ID, (uint8_t*)config_commands[i], strlen(config_commands[i]), 1000);
        osal_mdelay(200);
    }
    
    printf("GPS: G60模块配置完成\r\n");
}

// 解析NMEA语句中的字段
static char* parse_nmea_field(char* str, int field_num)
{
    static char field[32];
    int i = 0;
    int current_field = 0;
    
    while (*str && current_field < field_num) {
        if (*str == ',') {
            current_field++;
        }
        str++;
    }
    
    if (current_field == field_num && *str) {
        i = 0;
        while (*str && *str != ',' && *str != '*' && i < 31) {
            field[i++] = *str++;
        }
        field[i] = '\0';
        return field;
    }
    
    return NULL;
}

// 解析GPGGA语句（全球定位系统固定数据）
static void parse_gpgga(const char* nmea)
{
    char* str = (char*)nmea;
    char* field;
    
    // 检查语句类型
    if (strncmp(str, "$GPGGA", 6) != 0 && strncmp(str, "$GNGGA", 6) != 0) {
        return;
    }
    
    // 解析时间
    field = parse_nmea_field(str, 1);
    if (field && strlen(field) >= 6) {
        strncpy(g_gps_data.timestamp, field, 15);
        g_gps_data.timestamp[15] = '\0';
    }
    
    // 解析纬度
    field = parse_nmea_field(str, 2);
    if (field && strlen(field) > 0) {
        g_gps_data.latitude = atof(field);
    }
    
    // 解析纬度方向
    field = parse_nmea_field(str, 3);
    if (field && *field == 'S') {
        g_gps_data.latitude = -g_gps_data.latitude;
    }
    
    // 解析经度
    field = parse_nmea_field(str, 4);
    if (field && strlen(field) > 0) {
        g_gps_data.longitude = atof(field);
    }
    
    // 解析经度方向
    field = parse_nmea_field(str, 5);
    if (field && *field == 'W') {
        g_gps_data.longitude = -g_gps_data.longitude;
    }
    
    // 解析定位质量
    field = parse_nmea_field(str, 6);
    if (field) {
        g_gps_data.fix_quality = atoi(field);
        g_gps_data.valid = (g_gps_data.fix_quality > 0);
    }
    
    // 解析卫星数量
    field = parse_nmea_field(str, 7);
    if (field && strlen(field) > 0) {
        g_gps_data.satellites = atoi(field);
    }
    
    // 解析HDOP
    field = parse_nmea_field(str, 8);
    if (field && strlen(field) > 0) {
        g_gps_data.hdop = atof(field);
    }
    
    // 解析海拔
    field = parse_nmea_field(str, 9);
    if (field && strlen(field) > 0) {
        g_gps_data.altitude = atof(field);
    }
    
    // 调试输出（每10次显示一次）
    static int debug_count = 0;
    debug_count++;
    if (debug_count % 10 == 0) {
        printf("GPS调试: 卫星数=%d, 海拔=%.1f, 定位质量=%d\r\n", 
               g_gps_data.satellites, g_gps_data.altitude, g_gps_data.fix_quality);
    }
}

// 解析GPRMC语句（推荐最小定位信息）
static void parse_gprmc(const char* nmea)
{
    char* str = (char*)nmea;
    char* field;
    
    // 检查语句类型
    if (strncmp(str, "$GPRMC", 6) != 0 && strncmp(str, "$GNRMC", 6) != 0) {
        return;
    }
    
    // 解析时间
    field = parse_nmea_field(str, 1);
    if (field && strlen(field) >= 6) {
        strncpy(g_gps_data.timestamp, field, 15);
        g_gps_data.timestamp[15] = '\0';
    }
    
    // 解析状态
    field = parse_nmea_field(str, 2);
    if (field) {
        g_gps_data.valid = (*field == 'A');
    }
    
    // 解析纬度
    field = parse_nmea_field(str, 3);
    if (field && strlen(field) > 0) {
        g_gps_data.latitude = atof(field);
    }
    
    // 解析纬度方向
    field = parse_nmea_field(str, 4);
    if (field && *field == 'S') {
        g_gps_data.latitude = -g_gps_data.latitude;
    }
    
    // 解析经度
    field = parse_nmea_field(str, 5);
    if (field && strlen(field) > 0) {
        g_gps_data.longitude = atof(field);
    }
    
    // 解析经度方向
    field = parse_nmea_field(str, 6);
    if (field && *field == 'W') {
        g_gps_data.longitude = -g_gps_data.longitude;
    }
    
    // 解析速度
    field = parse_nmea_field(str, 7);
    if (field && strlen(field) > 0) {
        g_gps_data.speed = atof(field) * 1.852; // 转换为km/h
    }
    
    // 解析航向
    field = parse_nmea_field(str, 8);
    if (field && strlen(field) > 0) {
        g_gps_data.course = atof(field);
    }
    
    // 解析日期
    field = parse_nmea_field(str, 9);
    if (field && strlen(field) >= 6) {
        strncpy(g_gps_data.date, field, 15);
        g_gps_data.date[15] = '\0';
    }
}

// 解析GPGSA语句（当前卫星信息）
static void parse_gpgsa(const char* line) {
    char* str = (char*)line;
    char* field;
    
    if (strncmp(str, "$GPGSA", 6) != 0 && strncmp(str, "$GNGSA", 6) != 0) {
        return;
    }
    
    // 解析定位模式
    field = parse_nmea_field(str, 2);
    if (field) {
        strncpy(g_gps_data.fix_mode, field, 7);
        g_gps_data.fix_mode[7] = '\0';
    }
    
    // 解析PDOP
    field = parse_nmea_field(str, 15);
    if (field && strlen(field) > 0) {
        g_gps_data.pdop = atof(field);
    }
    
    // 解析HDOP
    field = parse_nmea_field(str, 16);
    if (field && strlen(field) > 0) {
        g_gps_data.hdop = atof(field);
    }
    
    // 解析VDOP
    field = parse_nmea_field(str, 17);
    if (field && strlen(field) > 0) {
        g_gps_data.vdop = atof(field);
    }
}

// 解析GPGSV语句（可见卫星信息）
static void parse_gpgsv(const char* line) {
    if (strncmp(line, "$GPGSV", 6) != 0 && strncmp(line, "$GNGSV", 6) != 0) {
        return;
    }
    
    // GSV语句主要用于显示卫星信息，这里不详细解析
}

// 解析NMEA语句
static void parse_nmea_line(const char* line) {
    // 验证校验和
    if (!verify_nmea_checksum(line)) {
        checksum_errors++;
        // 只在调试模式下显示校验错误
        if (checksum_errors % 10 == 0) {  // 每10个错误显示一次
            printf("GPS: NMEA校验错误累计: %d\r\n", checksum_errors);
        }
        return;
    }
    
    nmea_messages++;
    
    // 根据语句类型进行解析
    if (strncmp(line, "$GPGGA", 6) == 0 || strncmp(line, "$GNGGA", 6) == 0) {
        parse_gpgga(line);
        // 更新数据范围
        update_data_range();
    } else if (strncmp(line, "$GPRMC", 6) == 0 || strncmp(line, "$GNRMC", 6) == 0) {
        parse_gprmc(line);
        // 更新数据范围
        update_data_range();
    } else if (strncmp(line, "$GPGSA", 6) == 0 || strncmp(line, "$GNGSA", 6) == 0) {
        parse_gpgsa(line);
    } else if (strncmp(line, "$GPGSV", 6) == 0 || strncmp(line, "$GNGSV", 6) == 0) {
        parse_gpgsv(line);
    }
}

// 改进的数据处理函数
static void process_nmea_data(char *data, int len) {
    // 检查缓冲区溢出
    if (g_buffer_pos + len >= (int)sizeof(g_data_buffer)) {
        g_buffer_overflow_count++;
        printf("GPS: 缓冲区溢出，重置缓冲区 (溢出次数: %d)\r\n", g_buffer_overflow_count);
        g_buffer_pos = 0;
        memset(g_data_buffer, 0, sizeof(g_data_buffer));
    }
    
    // 添加新数据到缓冲区
    memcpy(g_data_buffer + g_buffer_pos, data, len);
    g_buffer_pos += len;
    g_data_buffer[g_buffer_pos] = '\0';
    
    // 处理完整的NMEA语句
    char *line_start = g_data_buffer;
    char *line_end;
    
    while ((line_end = strstr(line_start, "\r\n")) != NULL) {
        int line_len = line_end - line_start;
        
        // 确保行以 $ 开头且长度合理
        if (line_len > 10 && line_len < NMEA_MAX_LENGTH && line_start[0] == '$') {
            // 临时保存完整的行
            char temp_line[NMEA_MAX_LENGTH];
            strncpy(temp_line, line_start, line_len);
            temp_line[line_len] = '\0';
            
            // 检查是否包含校验和
            if (strchr(temp_line, '*') != NULL) {
                parse_nmea_line(temp_line);
            }
        }
        
        // 移动到下一行
        line_start = line_end + 2;
    }
    
    // 保留剩余的不完整数据
    int remaining = g_data_buffer + g_buffer_pos - line_start;
    if (remaining > 0 && remaining < (int)sizeof(g_data_buffer)) {
        memmove(g_data_buffer, line_start, remaining);
        g_buffer_pos = remaining;
        g_data_buffer[g_buffer_pos] = '\0';
    } else {
        g_buffer_pos = 0;
        memset(g_data_buffer, 0, sizeof(g_data_buffer));
    }
}

// 打印GPS数据
static void print_gps_data(void)
{
    printf("=== GPS Location Data ===\r\n");
    printf("Time: %s\r\n", g_gps_data.timestamp[0] ? g_gps_data.timestamp : "");
    printf("Date: %s\r\n", g_gps_data.date[0] ? g_gps_data.date : "");
    printf("Latitude: %.6f°\r\n", g_gps_data.latitude);
    printf("Longitude: %.6f°\r\n", g_gps_data.longitude);
    printf("Altitude: %.2f m\r\n", g_gps_data.altitude);
    printf("Speed: %.2f km/h\r\n", g_gps_data.speed);
    printf("Course: %.1f°\r\n", g_gps_data.course);
    printf("Satellites: %d\r\n", g_gps_data.satellites);
    printf("Fix Quality: %d\r\n", g_gps_data.fix_quality);
    printf("HDOP: %.2f\r\n", g_gps_data.hdop);
    printf("VDOP: %.2f\r\n", g_gps_data.vdop);
    printf("PDOP: %.2f\r\n", g_gps_data.pdop);
    printf("Status: %s\r\n", g_gps_data.valid ? "Valid" : "Invalid");
    printf("NMEA Messages: %d\r\n", nmea_messages);
    printf("Checksum Errors: %d\r\n", checksum_errors);
    printf("==================\r\n");
}

// 更新数据范围
static void update_data_range(void)
{
    // 只更新有效的数据
    if (strlen(g_gps_data.timestamp) == 0 || !g_gps_data.valid) {
        return;
    }
    
    if (!g_data_range.initialized) {
        // 初始化数据范围
        strcpy(g_data_range.time_min, g_gps_data.timestamp);
        strcpy(g_data_range.time_max, g_gps_data.timestamp);
        g_data_range.lat_min = g_gps_data.latitude;
        g_data_range.lat_max = g_gps_data.latitude;
        g_data_range.lon_min = g_gps_data.longitude;
        g_data_range.lon_max = g_gps_data.longitude;
        g_data_range.alt_min = g_gps_data.altitude;
        g_data_range.alt_max = g_gps_data.altitude;
        g_data_range.sat_min = g_gps_data.satellites;
        g_data_range.sat_max = g_gps_data.satellites;
        g_data_range.initialized = true;
    } else {
        // 更新数据范围
        if (strlen(g_gps_data.timestamp) >= 6 && strcmp(g_gps_data.timestamp, g_data_range.time_min) < 0) {
            strcpy(g_data_range.time_min, g_gps_data.timestamp);
        }
        if (strlen(g_gps_data.timestamp) >= 6 && strcmp(g_gps_data.timestamp, g_data_range.time_max) > 0) {
            strcpy(g_data_range.time_max, g_gps_data.timestamp);
        }
        
        if (g_gps_data.latitude > 0 && g_gps_data.latitude < g_data_range.lat_min) g_data_range.lat_min = g_gps_data.latitude;
        if (g_gps_data.latitude > 0 && g_gps_data.latitude > g_data_range.lat_max) g_data_range.lat_max = g_gps_data.latitude;
        
        if (g_gps_data.longitude > 0 && g_gps_data.longitude < g_data_range.lon_min) g_data_range.lon_min = g_gps_data.longitude;
        if (g_gps_data.longitude > 0 && g_gps_data.longitude > g_data_range.lon_max) g_data_range.lon_max = g_gps_data.longitude;
        
        if (g_gps_data.altitude > 0 && g_gps_data.altitude < g_data_range.alt_min) g_data_range.alt_min = g_gps_data.altitude;
        if (g_gps_data.altitude > 0 && g_gps_data.altitude > g_data_range.alt_max) g_data_range.alt_max = g_gps_data.altitude;
        
        if (g_gps_data.satellites > 0 && g_gps_data.satellites < g_data_range.sat_min) g_data_range.sat_min = g_gps_data.satellites;
        if (g_gps_data.satellites > 0 && g_gps_data.satellites > g_data_range.sat_max) g_data_range.sat_max = g_gps_data.satellites;
    }
    

}

// 格式化GPS数据输出
static void print_formatted_gps_data(void)
{
    // 检查是否有有效数据
    if (strlen(g_gps_data.timestamp) == 0 || !g_data_range.initialized) {
        printf("GPS: Waiting for positioning data...\r\n");
        return;
    }
    
    // 添加数据有效性检查
    if (g_data_range.lat_min <= 0 || g_data_range.lat_max <= 0 || 
        g_data_range.lon_min <= 0 || g_data_range.lon_max <= 0) {
        printf("GPS: Waiting for valid coordinate data...\r\n");
        return;
    }
    
    // 格式化时间范围显示
    char time_min_display[32] = {0};
    char time_max_display[32] = {0};
    char bj_time_min_display[32] = {0};
    char bj_time_max_display[32] = {0};
    if (strlen(g_data_range.time_min) >= 6) {
        time_min_display[0] = g_data_range.time_min[0];
        time_min_display[1] = g_data_range.time_min[1];
        time_min_display[2] = ':';
        time_min_display[3] = g_data_range.time_min[2];
        time_min_display[4] = g_data_range.time_min[3];
        time_min_display[5] = ':';
        time_min_display[6] = g_data_range.time_min[4];
        time_min_display[7] = g_data_range.time_min[5];
        time_min_display[8] = '\0';
        // 北京时间转换
        int hour = (g_data_range.time_min[0] - '0') * 10 + (g_data_range.time_min[1] - '0');
        hour = (hour + 8) % 24;
        if (hour >= 0 && hour < 24) {
            sprintf(bj_time_min_display, "%02d:%c%c:%c%c", hour, g_data_range.time_min[2], g_data_range.time_min[3], g_data_range.time_min[4], g_data_range.time_min[5]);
        } else {
            strcpy(bj_time_min_display, "Invalid");
        }
    }
    if (strlen(g_data_range.time_max) >= 6) {
        time_max_display[0] = g_data_range.time_max[0];
        time_max_display[1] = g_data_range.time_max[1];
        time_max_display[2] = ':';
        time_max_display[3] = g_data_range.time_max[2];
        time_max_display[4] = g_data_range.time_max[3];
        time_max_display[5] = ':';
        time_max_display[6] = g_data_range.time_max[4];
        time_max_display[7] = g_data_range.time_max[5];
        time_max_display[8] = '\0';
        // 北京时间转换
        int hour = (g_data_range.time_max[0] - '0') * 10 + (g_data_range.time_max[1] - '0');
        hour = (hour + 8) % 24;
        if (hour >= 0 && hour < 24) {
            sprintf(bj_time_max_display, "%02d:%c%c:%c%c", hour, g_data_range.time_max[2], g_data_range.time_max[3], g_data_range.time_max[4], g_data_range.time_max[5]);
        } else {
            strcpy(bj_time_max_display, "Invalid");
        }
    }
    
    // 格式化纬度范围显示
    char lat_min_display[32] = {0};
    char lat_max_display[32] = {0};
    if (g_data_range.lat_min > 0) {
        int lat_deg_min = (int)g_data_range.lat_min / 100;
        float lat_min_val = g_data_range.lat_min - (lat_deg_min * 100);
        if (lat_min_val >= 0 && lat_min_val < 60) {
            sprintf(lat_min_display, "%02d%06.3fN", lat_deg_min, lat_min_val);
        }
    }
    if (g_data_range.lat_max > 0) {
        int lat_deg_max = (int)g_data_range.lat_max / 100;
        float lat_max_val = g_data_range.lat_max - (lat_deg_max * 100);
        if (lat_max_val >= 0 && lat_max_val < 60) {
            sprintf(lat_max_display, "%02d%06.3fN", lat_deg_max, lat_max_val);
        }
    }
    
    // 格式化经度范围显示
    char lon_min_display[32] = {0};
    char lon_max_display[32] = {0};
    if (g_data_range.lon_min > 0) {
        int lon_deg_min = (int)g_data_range.lon_min / 100;
        float lon_min_val = g_data_range.lon_min - (lon_deg_min * 100);
        if (lon_min_val >= 0 && lon_min_val < 60) {
            sprintf(lon_min_display, "%03d%06.3fE", lon_deg_min, lon_min_val);
        }
    }
    if (g_data_range.lon_max > 0) {
        int lon_deg_max = (int)g_data_range.lon_max / 100;
        float lon_max_val = g_data_range.lon_max - (lon_deg_max * 100);
        if (lon_max_val >= 0 && lon_max_val < 60) {
            sprintf(lon_max_display, "%03d%06.3fE", lon_deg_max, lon_max_val);
        }
    }
    
    // 格式化海拔范围显示
    char alt_range_display[32] = {0};
    if (g_data_range.alt_min > 0 && g_data_range.alt_max > 0) {
        if (g_data_range.alt_min == g_data_range.alt_max) {
            sprintf(alt_range_display, "%.1f", g_data_range.alt_min);
        } else {
            sprintf(alt_range_display, "%.1f-%.1f", g_data_range.alt_min, g_data_range.alt_max);
        }
    }
    
    // 格式化卫星数范围显示
    char sat_range_display[16] = {0};
    if (g_data_range.sat_min > 0 && g_data_range.sat_max > 0) {
        if (g_data_range.sat_min == g_data_range.sat_max) {
            sprintf(sat_range_display, "%d", g_data_range.sat_min);
        } else {
            sprintf(sat_range_display, "%d-%d", g_data_range.sat_min, g_data_range.sat_max);
        }
    } else if (g_gps_data.satellites > 0) {
        sprintf(sat_range_display, "%d", g_gps_data.satellites);
    } else {
        strcpy(sat_range_display, "Unknown");
    }
    
    // 格式化海拔显示（如果范围为空，使用当前值）
    char alt_display[32] = {0};
    if (strlen(alt_range_display) > 0) {
        strcpy(alt_display, alt_range_display);
    } else if (g_gps_data.altitude > 0) {
        sprintf(alt_display, "%.1f", g_gps_data.altitude);
    } else {
        strcpy(alt_display, "Unknown");
    }
    
    // 输出格式化的GPS数据
    printf("Time: %s - %s (Real-time)\r\n", time_min_display, time_max_display);
    printf("Beijing Time: %s - %s (Real-time)\r\n", bj_time_min_display, bj_time_max_display);
    printf("Latitude: %s - %s\r\n", lat_min_display, lat_max_display);
    printf("Longitude: %s - %s\r\n", lon_min_display, lon_max_display);
    printf("Fix Quality: %d (%s)\r\n", g_gps_data.fix_quality, g_gps_data.valid ? "Valid" : "Invalid");
    printf("Satellites: %s\r\n", sat_range_display);
    printf("Altitude: %s m\r\n", alt_display);
    
    // 添加统计信息
    if (nmea_messages > 0) {
        printf("Statistics: NMEA messages %d, checksum errors %d\r\n", nmea_messages, checksum_errors);
    }
    printf("---\r\n");
}

// GPS任务主函数 - 格式化输出版本
void *gps_task(const char *arg)
{
    (void)arg;
    
    printf("GPS: ==========================================\r\n");
    printf("GPS: WHEELTEC_G60模块任务开始运行...\r\n");
    printf("GPS: 任务优先级: %d\r\n", GPS_TASK_PRIO);
    printf("GPS: 任务栈大小: 0x%X\r\n", GPS_TASK_STACK_SIZE);
    printf("GPS: ==========================================\r\n");
    
    // 初始化阶段
    printf("GPS: 开始初始化引脚...\r\n");
    gps_uart_init_pin();
    
    printf("GPS: 开始波特率自动检测...\r\n");
    detect_baud_rate();
    
    printf("GPS: 开始配置G60模块...\r\n");
    configure_g60_module();
    
    printf("GPS: 模块初始化完成，开始接收数据...\r\n");
    printf("GPS: 硬件连接: GPS模块TX→GPIO%d, GPS模块RX→GPIO%d\r\n", CONFIG_GPS_UART_RXD_PIN, CONFIG_GPS_UART_TXD_PIN);
    printf("GPS: 当前波特率: %d\r\n", current_baud_rate);
    printf("GPS: UART总线ID: %d\r\n", CONFIG_GPS_UART_BUS_ID);
    printf("GPS: ==========================================\r\n");
    

    
    // 清空统计数据
    checksum_errors = 0;
    nmea_messages = 0;
    total_bytes_received = 0;
    g_buffer_overflow_count = 0;
    
    // 初始化GPS数据结构
    memset(&g_gps_data, 0, sizeof(g_gps_data));
    
    int test_count = 0;
    
    while (1) {
        test_count++;
        
        // 喂狗
        (void)uapi_watchdog_kick();
        
        // 清空缓冲区
        memset(g_gps_uart_rx_buff, 0, GPS_UART_BUFFER_SIZE);
        
        // 接收数据
        int received = uapi_uart_read(CONFIG_GPS_UART_BUS_ID, g_gps_uart_rx_buff, GPS_UART_BUFFER_SIZE, 50);
        
        if (received > 0) {
            total_bytes_received += received;
            
            // 处理接收到的数据
            g_gps_uart_rx_buff[received] = '\0';
            process_nmea_data((char*)g_gps_uart_rx_buff, received);
            
            // 每5次循环打印一次格式化的GPS数据，更频繁地更新显示
            if (test_count % 5 == 0) {
                print_formatted_gps_data();
            }
        }
        
        // 延时
        osal_mdelay(100);
    }
    
    return NULL;
}

// GPS任务入口函数
static void gps_entry(void)
{
    printf("GPS: 开始创建GPS任务...\r\n");
    osal_task *task_handle = NULL;
    
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)gps_task, 0, "GpsTask", GPS_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        printf("GPS: 任务创建成功，设置优先级...\r\n");
        osal_kthread_set_priority(task_handle, GPS_TASK_PRIO);
        osal_kfree(task_handle);
        printf("GPS: 任务已启动\r\n");
    } else {
        printf("GPS: 任务创建失败!\r\n");
    }
    osal_kthread_unlock();
}

// 简化测试函数
void simple_gps_test(void)
{
    printf("=== 简化GPS测试模式 ===\r\n");
    printf("GPS: 初始化引脚...\r\n");
    gps_uart_init_pin();
    
    printf("GPS: 初始化串口...\r\n");
    gps_uart_init_config();
    
    printf("GPS: 开始接收数据...\r\n");
    
    int test_count = 0;
    while (test_count < 50) {  // 只测试50次
        test_count++;
        
        memset(g_gps_uart_rx_buff, 0, GPS_UART_BUFFER_SIZE);
        int received = uapi_uart_read(CONFIG_GPS_UART_BUS_ID, g_gps_uart_rx_buff, GPS_UART_BUFFER_SIZE, 100);
        
        if (received > 0) {
            printf("=== Test #%d ===\r\n", test_count);
            printf("This receive: %d bytes\r\n", received);
            printf("Total receive: %d bytes\r\n", total_bytes_received);
            printf("This NMEA messages: %d\r\n", nmea_messages - (test_count > 1 ? nmea_messages : 0));
            printf("Total NMEA messages: %d\r\n", nmea_messages);
            
            // 显示接收到的原始数据
            printf("Received %d bytes data:\r\n", received);
            g_gps_uart_rx_buff[received] = '\0';
            char *data = (char*)g_gps_uart_rx_buff;
            
            // 只显示前100个字符
            int display_len = (received > 100) ? 100 : received;
            for (int i = 0; i < display_len; i++) {
                if (data[i] >= 32 && data[i] <= 126) {
                    printf("%c", data[i]);
                } else {
                    printf(".");
                }
            }
            if (received > 100) {
                printf("... (数据截断)");
            }
            printf("\r\n================\r\n");
            
            // 处理数据
            process_nmea_data((char*)g_gps_uart_rx_buff, received);
            
            // 打印GPS数据
            print_gps_data();
        }
        
        osal_mdelay(100);
    }
    
    printf("GPS: 简化测试完成\r\n");
}

// 硬件连接测试函数
void test_hardware_connection(void)
{
    printf("=== 硬件连接测试模式 ===\r\n");
    printf("GPS: 初始化引脚...\r\n");
    gps_uart_init_pin();
    
    printf("GPS: 初始化串口...\r\n");
    gps_uart_init_config();
    
    printf("GPS: 发送测试命令...\r\n");
    
    // 发送一些测试命令
    const char* test_commands[] = {
        "$PMTK000*32\r\n",  // 测试命令
        "$PMTK605*31\r\n",  // 查询版本
        "$PMTK000*32\r\n"   // 再次测试
    };
    
    for (int i = 0; i < 3; i++) {
        printf("GPS: 发送命令: %s", test_commands[i]);
        uapi_uart_write(CONFIG_GPS_UART_BUS_ID, (uint8_t*)test_commands[i], strlen(test_commands[i]), 1000);
        osal_mdelay(500);
        
        // 尝试读取响应
        memset(g_gps_uart_rx_buff, 0, GPS_UART_BUFFER_SIZE);
        int received = uapi_uart_read(CONFIG_GPS_UART_BUS_ID, g_gps_uart_rx_buff, GPS_UART_BUFFER_SIZE, 1000);
        
        if (received > 0) {
            printf("GPS: 收到响应: %d bytes\r\n", received);
            g_gps_uart_rx_buff[received] = '\0';
            printf("GPS: 响应内容: %s\r\n", (char*)g_gps_uart_rx_buff);
        } else {
            printf("GPS: 未收到响应\r\n");
        }
    }
    
    printf("GPS: 硬件连接测试完成\r\n");
}

// 串口基本功能测试函数
void test_uart_basic_function(void)
{
    printf("=== 串口基本功能测试模式 ===\r\n");
    printf("GPS: 初始化引脚...\r\n");
    gps_uart_init_pin();
    
    printf("GPS: 初始化串口...\r\n");
    gps_uart_init_config();
    
    printf("GPS: 开始串口回环测试...\r\n");
    
    // 发送测试数据
    const char* test_data = "Hello GPS Module!\r\n";
    printf("GPS: 发送测试数据: %s", test_data);
    uapi_uart_write(CONFIG_GPS_UART_BUS_ID, (uint8_t*)test_data, strlen(test_data), 1000);
    
    // 等待一段时间
    osal_mdelay(100);
    
    // 尝试读取数据
    memset(g_gps_uart_rx_buff, 0, GPS_UART_BUFFER_SIZE);
    int received = uapi_uart_read(CONFIG_GPS_UART_BUS_ID, g_gps_uart_rx_buff, GPS_UART_BUFFER_SIZE, 1000);
    
    if (received > 0) {
        printf("GPS: 收到数据: %d bytes\r\n", received);
        g_gps_uart_rx_buff[received] = '\0';
        printf("GPS: 数据内容: ");
        for (int i = 0; i < received; i++) {
            if (g_gps_uart_rx_buff[i] >= 32 && g_gps_uart_rx_buff[i] <= 126) {
                printf("%c", g_gps_uart_rx_buff[i]);
            } else {
                printf("\\x%02X", g_gps_uart_rx_buff[i]);
            }
        }
        printf("\r\n");
    } else {
        printf("GPS: 未收到数据\r\n");
    }
    
    printf("GPS: 串口基本功能测试完成\r\n");
}

// 详细的串口诊断函数
void test_uart_detailed_diagnosis(void)
{
    printf("=== 详细串口诊断模式 ===\r\n");
    
    // 测试不同的串口配置
    const int test_baud_rates[] = {9600, 4800, 38400, 57600, 115200};
    const char* test_strings[] = {
        "GPS Test 1\r\n",
        "GPS Test 2\r\n",
        "GPS Test 3\r\n"
    };
    
    for (int baud_idx = 0; baud_idx < 5; baud_idx++) {
        int test_baud = test_baud_rates[baud_idx];
        printf("\n--- 测试波特率: %d ---\r\n", test_baud);
        
        // 重新配置串口
        current_baud_rate = test_baud;
        gps_uart_init_config();
        
        // 发送测试数据
        for (int i = 0; i < 3; i++) {
            printf("发送: %s", test_strings[i]);
            uapi_uart_write(CONFIG_GPS_UART_BUS_ID, (uint8_t*)test_strings[i], strlen(test_strings[i]), 1000);
            osal_mdelay(50);
        }
        
        // 接收数据测试
        printf("接收数据测试:\r\n");
        int total_received = 0;
        int valid_chars = 0;
        
        for (int j = 0; j < 10; j++) {
            memset(g_gps_uart_rx_buff, 0, GPS_UART_BUFFER_SIZE);
            int received = uapi_uart_read(CONFIG_GPS_UART_BUS_ID, g_gps_uart_rx_buff, GPS_UART_BUFFER_SIZE, 100);
            
            if (received > 0) {
                total_received += received;
                printf("  接收 %d 字节: ", received);
                
                for (int k = 0; k < received; k++) {
                    if (g_gps_uart_rx_buff[k] >= 32 && g_gps_uart_rx_buff[k] <= 126) {
                        printf("%c", g_gps_uart_rx_buff[k]);
                        valid_chars++;
                    } else {
                        printf("\\x%02X", g_gps_uart_rx_buff[k]);
                    }
                }
                printf("\r\n");
            }
            
            osal_mdelay(20);
        }
        
        printf("波特率 %d 统计: 总字节=%d, 有效字符=%d\r\n", test_baud, total_received, valid_chars);
        
        if (total_received > 0 && valid_chars > total_received * 0.5) {
            printf("*** 波特率 %d 可能正确! ***\r\n", test_baud);
        }
    }
    
    printf("\n=== 详细串口诊断完成 ===\r\n");
}

// GPS应用入口函数
static void gps_app_entry(void)
{
    printf("GPS: GPS应用启动...\r\n");
    gps_entry();
}

// 注册应用
app_run(gps_app_entry); 