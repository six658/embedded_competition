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

#ifndef MAX30102_H
#define MAX30102_H

#include <stdint.h>

// MAX30102 I2C地址
#define MAX30102_I2C_ADDR 0x57

// 寄存器地址定义
#define MAX30102_REG_INTR_STATUS_1    0x00
#define MAX30102_REG_INTR_STATUS_2    0x01
#define MAX30102_REG_INTR_ENABLE_1    0x02
#define MAX30102_REG_INTR_ENABLE_2    0x03
#define MAX30102_REG_FIFO_WR_PTR      0x04
#define MAX30102_REG_OVF_COUNTER      0x05
#define MAX30102_REG_FIFO_RD_PTR      0x06
#define MAX30102_REG_FIFO_DATA        0x07
#define MAX30102_REG_FIFO_CONFIG      0x08
#define MAX30102_REG_MODE_CONFIG      0x09
#define MAX30102_REG_SPO2_CONFIG      0x0A
#define MAX30102_REG_LED1_PA          0x0C
#define MAX30102_REG_LED2_PA          0x0D
#define MAX30102_REG_TEMP_INTR        0x1F
#define MAX30102_REG_TEMP_FRAC        0x20
#define MAX30102_REG_TEMP_CONFIG      0x21
#define MAX30102_REG_REV_ID           0xFE
#define MAX30102_REG_PART_ID          0xFF

// 模式配置
#define MAX30102_MODE_HEART_RATE      0x02
#define MAX30102_MODE_SPO2            0x03
#define MAX30102_MODE_MULTI_LED       0x07

// SPO2配置
#define MAX30102_SPO2_HI_RES_EN       0x40
#define MAX30102_SPO2_1600HZ          0x03
#define MAX30102_SPO2_100HZ           0x00

// LED电流配置
#define MAX30102_LED_CURRENT_0_0MA    0x00
#define MAX30102_LED_CURRENT_4_4MA    0x01
#define MAX30102_LED_CURRENT_7_6MA    0x02
#define MAX30102_LED_CURRENT_11_0MA   0x03
#define MAX30102_LED_CURRENT_14_2MA   0x04
#define MAX30102_LED_CURRENT_17_4MA   0x05
#define MAX30102_LED_CURRENT_20_8MA   0x06
#define MAX30102_LED_CURRENT_24_0MA   0x07
#define MAX30102_LED_CURRENT_27_1MA   0x08
#define MAX30102_LED_CURRENT_30_6MA   0x09
#define MAX30102_LED_CURRENT_33_8MA   0x0A
#define MAX30102_LED_CURRENT_37_0MA   0x0B
#define MAX30102_LED_CURRENT_40_2MA   0x0C
#define MAX30102_LED_CURRENT_43_6MA   0x0D
#define MAX30102_LED_CURRENT_46_8MA   0x0E
#define MAX30102_LED_CURRENT_50_0MA   0x0F

// FIFO配置
#define MAX30102_FIFO_AVG_1           0x00
#define MAX30102_FIFO_AVG_2           0x20
#define MAX30102_FIFO_AVG_4           0x40
#define MAX30102_FIFO_AVG_8           0x60
#define MAX30102_FIFO_AVG_16          0x80
#define MAX30102_FIFO_AVG_32          0xA0

// 数据结构定义
typedef struct {
    uint32_t red_led;
    uint32_t ir_led;
    uint32_t red_value;    // 红光值
    uint32_t ir_value;     // 红外光值
    uint8_t heart_rate;    // 心率
    uint8_t spo2;          // 血氧饱和度
    float temperature;     // 温度
} max30102_data_t;

typedef struct {
    uint8_t heart_rate;
    uint8_t spo2;
    float temperature;
} max30102_result_t;

// 函数声明
uint32_t MAX30102_Init(void);
uint32_t MAX30102_Reset(void);
uint32_t MAX30102_ReadRegister(uint8_t reg_addr, uint8_t *data);
uint32_t MAX30102_WriteRegister(uint8_t reg_addr, uint8_t data);
uint32_t MAX30102_ReadFIFO(max30102_data_t *data, uint8_t num_samples);
uint32_t MAX30102_GetTemperature(float *temperature);
uint32_t MAX30102_GetHeartRateAndSpO2(uint8_t *heart_rate, uint8_t *spo2);
uint32_t MAX30102_StartMeasurement(void);
uint32_t MAX30102_StopMeasurement(void);
void MAX30102_AddData(uint32_t red_value, uint32_t ir_value);

#endif // MAX30102_H 