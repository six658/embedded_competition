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
#include "i2c.h"
#include "osal_debug.h"
#include "soc_osal.h"
#include "cmsis_os2.h"
#include "max30102.h"
#include <string.h>
#include <math.h>

#define CONFIG_I2C_MASTER_BUS_ID 1
#define MAX30102_MAX_RETRY 10

// 血氧计算相关参数
#define MAX30102_BUFFER_SIZE 100
#define MAX30102_MIN_PEAK_DISTANCE 30
#define MAX30102_MAX_PEAK_DISTANCE 200

static uint32_t red_buffer[MAX30102_BUFFER_SIZE];
static uint32_t ir_buffer[MAX30102_BUFFER_SIZE];
static uint8_t buffer_index = 0;
static uint8_t buffer_full = 0;

// I2C读写函数
static uint32_t MAX30102_I2C_Read(uint8_t *buffer, uint32_t buffLen)
{
    uint16_t dev_addr = MAX30102_I2C_ADDR;
    i2c_data_t data = {0};
    data.receive_buf = buffer;
    data.receive_len = buffLen;
    uint32_t retval = uapi_i2c_master_read(CONFIG_I2C_MASTER_BUS_ID, dev_addr, &data);
    if (retval != 0) {
        printf("MAX30102 I2C Read failed, %0X!\n", retval);
        return retval;
    }
    return 0;
}

static uint32_t MAX30102_I2C_Write(uint8_t *buffer, uint32_t buffLen)
{
    uint16_t dev_addr = MAX30102_I2C_ADDR;
    i2c_data_t data = {0};
    data.send_buf = buffer;
    data.send_len = buffLen;
    uint32_t retval = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, dev_addr, &data);
    if (retval != 0) {
        printf("MAX30102 I2C Write failed, %0X!\n", retval);
        return retval;
    }
    return 0;
}

// 寄存器读写函数
uint32_t MAX30102_ReadRegister(uint8_t reg_addr, uint8_t *data)
{
    uint8_t cmd[1] = {reg_addr};
    uint32_t retval = MAX30102_I2C_Write(cmd, 1);
    if (retval != 0) {
        return retval;
    }
    
    osDelay(1); // 短暂延时
    
    return MAX30102_I2C_Read(data, 1);
}

uint32_t MAX30102_WriteRegister(uint8_t reg_addr, uint8_t data)
{
    uint8_t cmd[2] = {reg_addr, data};
    return MAX30102_I2C_Write(cmd, 2);
}

// 软复位
uint32_t MAX30102_Reset(void)
{
    uint32_t retval = MAX30102_WriteRegister(MAX30102_REG_MODE_CONFIG, 0x40);
    if (retval != 0) {
        return retval;
    }
    
    osDelay(100); // 等待复位完成
    return 0;
}

// 初始化MAX30102
uint32_t MAX30102_Init(void)
{
    uint32_t retval = 0;
    uint8_t part_id = 0;
    
    // 软复位
    retval = MAX30102_Reset();
    if (retval != 0) {
        printf("MAX30102 reset failed!\n");
        return retval;
    }
    
    // 检查器件ID
    retval = MAX30102_ReadRegister(MAX30102_REG_PART_ID, &part_id);
    if (retval != 0) {
        printf("MAX30102 read part ID failed!\n");
        return retval;
    }
    
    if (part_id != 0x15) {
        printf("MAX30102 part ID error: 0x%02X\n", part_id);
        return 1;
    }
    
    printf("MAX30102 part ID: 0x%02X\n", part_id);
    
    // 配置FIFO
    retval = MAX30102_WriteRegister(MAX30102_REG_FIFO_CONFIG, 
                                   MAX30102_FIFO_AVG_4 | 0x0F); // 4样本平均，FIFO满时16个样本
    if (retval != 0) {
        return retval;
    }
    
    // 配置SPO2模式
    retval = MAX30102_WriteRegister(MAX30102_REG_MODE_CONFIG, MAX30102_MODE_SPO2);
    if (retval != 0) {
        return retval;
    }
    
    // 配置SPO2参数
    retval = MAX30102_WriteRegister(MAX30102_REG_SPO2_CONFIG, 
                                   MAX30102_SPO2_HI_RES_EN | MAX30102_SPO2_100HZ | 0x07);
    if (retval != 0) {
        return retval;
    }
    
    // 配置LED电流
    retval = MAX30102_WriteRegister(MAX30102_REG_LED1_PA, MAX30102_LED_CURRENT_24_0MA); // 红光LED
    if (retval != 0) {
        return retval;
    }
    
    retval = MAX30102_WriteRegister(MAX30102_REG_LED2_PA, MAX30102_LED_CURRENT_24_0MA); // 红外LED
    if (retval != 0) {
        return retval;
    }
    
    // 清空缓冲区
    memset(red_buffer, 0, sizeof(red_buffer));
    memset(ir_buffer, 0, sizeof(ir_buffer));
    buffer_index = 0;
    buffer_full = 0;
    
    printf("MAX30102 initialized successfully!\n");
    return 0;
}

// 读取FIFO数据
uint32_t MAX30102_ReadFIFO(max30102_data_t *data, uint8_t num_samples)
{
    if (data == NULL || num_samples == 0) {
        return 1;
    }
    
    uint8_t fifo_data[6]; // 每个样本3字节，红光和红外各3字节
    uint32_t retval = 0;
    
    // 先发送FIFO数据寄存器地址
    uint8_t reg_addr = MAX30102_REG_FIFO_DATA;
    retval = MAX30102_I2C_Write(&reg_addr, 1);
    if (retval != 0) {
        return retval;
    }
    
    for (uint8_t i = 0; i < num_samples; i++) {
        retval = MAX30102_I2C_Read(fifo_data, 6);
        if (retval != 0) {
            return retval;
        }
        
        // 组合24位数据
        data[i].red_led = ((uint32_t)fifo_data[0] << 16) | 
                         ((uint32_t)fifo_data[1] << 8) | 
                         fifo_data[2];
        data[i].red_led &= 0x03FFFF; // 只取18位有效数据
        
        data[i].ir_led = ((uint32_t)fifo_data[3] << 16) | 
                        ((uint32_t)fifo_data[4] << 8) | 
                        fifo_data[5];
        data[i].ir_led &= 0x03FFFF; // 只取18位有效数据
    }
    
    return 0;
}

// 获取温度
uint32_t MAX30102_GetTemperature(float *temperature)
{
    if (temperature == NULL) {
        return 1;
    }
    
    uint8_t temp_int, temp_frac;
    uint32_t retval = 0;
    
    // 启动温度测量
    retval = MAX30102_WriteRegister(MAX30102_REG_TEMP_CONFIG, 0x01);
    if (retval != 0) {
        return retval;
    }
    
    osDelay(100); // 等待测量完成
    
    // 读取温度数据
    retval = MAX30102_ReadRegister(MAX30102_REG_TEMP_INTR, &temp_int);
    if (retval != 0) {
        return retval;
    }
    
    retval = MAX30102_ReadRegister(MAX30102_REG_TEMP_FRAC, &temp_frac);
    if (retval != 0) {
        return retval;
    }
    
    // 计算温度值
    *temperature = (float)temp_int + (float)temp_frac * 0.0625f;
    
    return 0;
}

// 简单的峰值检测算法
static uint8_t find_peaks(uint32_t *buffer, uint8_t buffer_size, uint8_t *peaks, uint8_t *num_peaks)
{
    if (buffer == NULL || peaks == NULL || num_peaks == NULL) {
        return 1;
    }
    
    *num_peaks = 0;
    
    for (uint8_t i = 2; i < buffer_size - 2; i++) {
        // 简单的峰值检测：当前点大于前后两个点
        if (buffer[i] > buffer[i-1] && buffer[i] > buffer[i-2] &&
            buffer[i] > buffer[i+1] && buffer[i] > buffer[i+2]) {
            
            // 检查峰值间距
            if (*num_peaks == 0 || (i - peaks[*num_peaks - 1]) >= MAX30102_MIN_PEAK_DISTANCE) {
                peaks[*num_peaks] = i;
                (*num_peaks)++;
                
                if (*num_peaks >= 10) { // 最多检测10个峰值
                    break;
                }
            }
        }
    }
    
    return 0;
}

// 计算心率
static uint8_t calculate_heart_rate(uint8_t *peaks, uint8_t num_peaks)
{
    if (peaks == NULL || num_peaks < 2) {
        return 0;
    }
    
    uint32_t total_interval = 0;
    uint8_t valid_intervals = 0;
    
    for (uint8_t i = 1; i < num_peaks; i++) {
        uint8_t interval = peaks[i] - peaks[i-1];
        if (interval >= MAX30102_MIN_PEAK_DISTANCE && interval <= MAX30102_MAX_PEAK_DISTANCE) {
            total_interval += interval;
            valid_intervals++;
        }
    }
    
    if (valid_intervals == 0) {
        return 0;
    }
    
    // 计算平均心率 (60秒 / 平均间隔 * 采样率)
    // 假设采样率为100Hz
    float avg_interval = (float)total_interval / valid_intervals;
    uint8_t heart_rate = (uint8_t)(60.0f * 100.0f / avg_interval);
    
    return heart_rate;
}

// 计算血氧饱和度
static uint8_t calculate_spo2(uint32_t *red_buffer, uint32_t *ir_buffer, uint8_t buffer_size)
{
    if (red_buffer == NULL || ir_buffer == NULL || buffer_size == 0) {
        return 0;
    }
    
    // 计算红光和红外光的AC/DC比值
    uint32_t red_ac = 0, red_dc = 0;
    uint32_t ir_ac = 0, ir_dc = 0;
    
    // 计算DC分量（平均值）
    for (uint8_t i = 0; i < buffer_size; i++) {
        red_dc += red_buffer[i];
        ir_dc += ir_buffer[i];
    }
    red_dc /= buffer_size;
    ir_dc /= buffer_size;
    
    // 计算AC分量（标准差）
    for (uint8_t i = 0; i < buffer_size; i++) {
        int32_t red_diff = (int32_t)red_buffer[i] - (int32_t)red_dc;
        int32_t ir_diff = (int32_t)ir_buffer[i] - (int32_t)ir_dc;
        red_ac += red_diff * red_diff;
        ir_ac += ir_diff * ir_diff;
    }
    red_ac = (uint32_t)sqrt(red_ac / buffer_size);
    ir_ac = (uint32_t)sqrt(ir_ac / buffer_size);
    
    // 计算R值
    float r_value = (float)(red_ac * ir_dc) / (float)(ir_ac * red_dc);
    
    // 使用经验公式计算血氧饱和度
    // SpO2 = 104 - 17 * R
    uint8_t spo2 = (uint8_t)(104 - 17 * r_value);
    
    // 限制在合理范围内
    if (spo2 < 70) spo2 = 70;
    if (spo2 > 100) spo2 = 100;
    
    return spo2;
}

// 获取心率和血氧饱和度
uint32_t MAX30102_GetHeartRateAndSpO2(uint8_t *heart_rate, uint8_t *spo2)
{
    if (heart_rate == NULL || spo2 == NULL) {
        return 1;
    }
    
    if (!buffer_full) {
        *heart_rate = 0;
        *spo2 = 0;
        return 0;
    }
    
    uint8_t peaks[10];
    uint8_t num_peaks = 0;
    
    // 使用红外光数据计算心率
    if (find_peaks(ir_buffer, MAX30102_BUFFER_SIZE, peaks, &num_peaks) == 0) {
        *heart_rate = calculate_heart_rate(peaks, num_peaks);
    } else {
        *heart_rate = 0;
    }
    
    // 计算血氧饱和度
    *spo2 = calculate_spo2(red_buffer, ir_buffer, MAX30102_BUFFER_SIZE);
    
    return 0;
}

// 开始测量
uint32_t MAX30102_StartMeasurement(void)
{
    // 清空缓冲区
    memset(red_buffer, 0, sizeof(red_buffer));
    memset(ir_buffer, 0, sizeof(ir_buffer));
    buffer_index = 0;
    buffer_full = 0;
    
    return 0;
}

// 停止测量
uint32_t MAX30102_StopMeasurement(void)
{
    // 停止SPO2模式
    return MAX30102_WriteRegister(MAX30102_REG_MODE_CONFIG, 0x80);
}

// 添加数据到缓冲区
void MAX30102_AddData(uint32_t red_value, uint32_t ir_value)
{
    red_buffer[buffer_index] = red_value;
    ir_buffer[buffer_index] = ir_value;
    
    buffer_index++;
    if (buffer_index >= MAX30102_BUFFER_SIZE) {
        buffer_index = 0;
        buffer_full = 1;
    }
} 