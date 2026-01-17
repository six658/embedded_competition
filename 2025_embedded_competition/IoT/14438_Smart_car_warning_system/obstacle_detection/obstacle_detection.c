#include "obstacle_detection.h"
#include "hi3863_comm.h"
#include <stdio.h>
#include <hi_i2c.h>
#include <hi_gpio.h>
#include <hi_time.h>
#include <hi_stdlib.h>

#define VL53L0X_ADDR 0x29 // 默认I2C地址
#define VL53L0X_REG_IDENTIFICATION_MODEL_ID 0x00c0
#define VL53L0X_REG_SYSRANGE_START 0x0000
#define VL53L0X_REG_RESULT_RANGE_STATUS 0x0014

static bool initialized = false;
static float distance_buffer[10];
static int buffer_index = 0;

// I2C通信函数
static int i2c_write(uint8_t addr, uint16_t reg, uint8_t data) {
    uint8_t write_data[3] = {reg >> 8, reg & 0xFF, data};
    hi_i2c_data i2c_data = {0};
    i2c_data.send_buf = write_data;
    i2c_data.send_len = 3;
    return hi_i2c_write(0, addr << 1, &i2c_data);
}

static int i2c_read(uint8_t addr, uint16_t reg, uint8_t *data, uint32_t len) {
    uint8_t write_data[2] = {reg >> 8, reg & 0xFF};
    hi_i2c_data i2c_data = {0};
    i2c_data.send_buf = write_data;
    i2c_data.send_len = 2;
    i2c_data.receive_buf = data;
    i2c_data.receive_len = len;
    return hi_i2c_writeread(0, addr << 1, &i2c_data);
}

// 初始化VL53L0X传感器
bool init_obstacle_detection() {
    uint8_t model_id[2];
    
    // 初始化I2C
    hi_i2c_init(0, 400000); // I2C0, 400kHz
    
    // 读取模型ID，验证传感器连接
    if (i2c_read(VL53L0X_ADDR, VL53L0X_REG_IDENTIFICATION_MODEL_ID, model_id, 2) != 0) {
        printf("Failed to read VL53L0X model ID\n");
        return false;
    }
    
    if (model_id[0] != 0xEE || model_id[1] != 0xAA) {
        printf("Invalid VL53L0X model ID: 0x%02X 0x%02X\n", model_id[0], model_id[1]);
        return false;
    }
    
    // 配置传感器为连续模式
    i2c_write(VL53L0X_ADDR, 0x0089, 0x00); // 设置为连续测量模式
    i2c_write(VL53L0X_ADDR, VL53L0X_REG_SYSRANGE_START, 0x01); // 启动测量
    
    // 初始化距离缓冲区
    for (int i = 0; i < 10; i++) {
        distance_buffer[i] = 0;
    }
    
    initialized = true;
    printf("Obstacle detection initialized\n");
    return true;
}

// 测量障碍物距离
float measure_distance() {
    if (!initialized) return -1;
    
    uint8_t status;
    uint16_t distance_mm;
    
    // 读取测量状态
    i2c_read(VL53L0X_ADDR, VL53L0X_REG_RESULT_RANGE_STATUS, &status, 1);
    
    // 检查测量是否完成
    if (status & 0x01) {
        // 读取距离值
        uint8_t data[2];
        i2c_read(VL53L0X_ADDR, 0x001E, data, 2);
        distance_mm = (data[0] << 8) | data[1];
        
        // 更新缓冲区
        distance_buffer[buffer_index++] = (float)distance_mm / 10.0f; // 转换为厘米
        if (buffer_index >= 10) buffer_index = 0;
        
        return (float)distance_mm / 10.0f; // 返回厘米
    }
    
    return -1; // 测量未完成
}

// 处理障碍物检测
void process_obstacle_detection() {
    if (!initialized) return;
    
    float distance = measure_distance();
    if (distance > 0) {
        // 应用中值滤波
        float filtered_distance = apply_median_filter();
        
        if (filtered_distance < OBSTACLE_ALERT_DISTANCE) {
            send_alert_to_hi3863(ALERT_OBSTACLE_DETECTED);
            printf("Obstacle alert sent: %.2f cm\n", filtered_distance);
        }
    }
}

// 应用中值滤波
float apply_median_filter() {
    // 复制缓冲区数据
    float sorted[10];
    for (int i = 0; i < 10; i++) {
        sorted[i] = distance_buffer[i];
    }
    
    // 冒泡排序
    for (int i = 0; i < 9; i++) {
        for (int j = i + 1; j < 10; j++) {
            if (sorted[i] > sorted[j]) {
                float temp = sorted[i];
                sorted[i] = sorted[j];
                sorted[j] = temp;
            }
        }
    }
    
    // 返回中值
    return sorted[5];
}

// 清理资源
void deinit_obstacle_detection() {
    if (!initialized) return;
    
    // 停止测量
    i2c_write(VL53L0X_ADDR, VL53L0X_REG_SYSRANGE_START, 0x00);
    
    // 关闭I2C
    hi_i2c_deinit(0);
    
    initialized = false;
    printf("Obstacle detection deinitialized\n");
}  