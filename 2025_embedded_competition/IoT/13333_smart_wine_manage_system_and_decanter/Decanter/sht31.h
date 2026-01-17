#ifndef __SHT30_H
#define __SHT30_H

#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "i2c.h"
#include "soc_osal.h"

/*****************辰哥单片机设计******************
											STM32
 * 文件			:	SHT30温湿度传感器头文件 (硬件IIC版本)                   
 * 版本			: V2.0
 * 日期			: 2024.9.9
 * MCU			:	STM32F103C8T6
 * 接口			:	硬件IIC							
 * BILIBILI	:	辰哥单片机设计
 * CSDN			:	辰哥单片机设计
 * 作者			:	辰哥
**********************BEGIN***********************/

// SHT30 设备地址定义
#define SHT30_ADDR_WRITE    0x44    // SHT30写地址 (ADDR引脚接地)
#define SHT30_ADDR_WRITE_H  0x45    // SHT30写地址 (ADDR引脚接VDD)

// SHT30 命令定义
#define SHT30_READ_HUMITURE     0x2C06  // 读取温湿度命令(高重复性测量)
#define SHT30_SOFT_RESET        0x30A2  // 软件复位命令
#define SHT30_HEATER_ENABLE     0x306D  // 加热器使能命令
#define SHT30_HEATER_DISABLE    0x3066  // 加热器失能命令
#define SHT30_READ_STATUS       0xF32D  // 读取状态寄存器命令
#define SHT30_CLEAR_STATUS      0x3041  // 清除状态寄存器命令

// 不同精度的测量命令
#define SHT30_MEAS_HIGHREP_STRETCH      0x2C06  // 高重复性测量，时钟延展
#define SHT30_MEAS_MEDREP_STRETCH       0x2C0D  // 中重复性测量，时钟延展
#define SHT30_MEAS_LOWREP_STRETCH       0x2C10  // 低重复性测量，时钟延展
#define SHT30_MEAS_HIGHREP              0x2400  // 高重复性测量，无时钟延展
#define SHT30_MEAS_MEDREP               0x240B  // 中重复性测量，无时钟延展
#define SHT30_MEAS_LOWREP               0x2416  // 低重复性测量，无时钟延展

// 周期性测量命令
#define SHT30_MEAS_PERIODIC_05_H        0x2032  // 0.5 mps, 高重复性
#define SHT30_MEAS_PERIODIC_05_M        0x2024  // 0.5 mps, 中重复性
#define SHT30_MEAS_PERIODIC_05_L        0x202F  // 0.5 mps, 低重复性
#define SHT30_MEAS_PERIODIC_1_H         0x2130  // 1 mps, 高重复性
#define SHT30_MEAS_PERIODIC_1_M         0x2126  // 1 mps, 中重复性
#define SHT30_MEAS_PERIODIC_1_L         0x212D  // 1 mps, 低重复性
#define SHT30_MEAS_PERIODIC_2_H         0x2236  // 2 mps, 高重复性
#define SHT30_MEAS_PERIODIC_2_M         0x2220  // 2 mps, 中重复性
#define SHT30_MEAS_PERIODIC_2_L         0x222B  // 2 mps, 低重复性
#define SHT30_MEAS_PERIODIC_4_H         0x2334  // 4 mps, 高重复性
#define SHT30_MEAS_PERIODIC_4_M         0x2322  // 4 mps, 中重复性
#define SHT30_MEAS_PERIODIC_4_L         0x2329  // 4 mps, 低重复性
#define SHT30_MEAS_PERIODIC_10_H        0x2737  // 10 mps, 高重复性
#define SHT30_MEAS_PERIODIC_10_M        0x2721  // 10 mps, 中重复性
#define SHT30_MEAS_PERIODIC_10_L        0x272A  // 10 mps, 低重复性

// 周期性测量读取命令
#define SHT30_FETCH_DATA                0xE000  // 获取测量数据
#define SHT30_BREAK                     0x3093  // 停止周期性测量

// 温湿度数据结构
typedef struct {
    float temperature;  // 摄氏温度
    float humidity;     // 相对湿度(%)
    uint8_t crc_ok;     // CRC校验结果
} SHT30_Data_t;

// 错误代码定义
typedef enum {
    SHT30_OK = 0,           // 成功
    SHT30_ERROR_I2C,        // I2C通信错误
    SHT30_ERROR_CRC,        // CRC校验错误
    SHT30_ERROR_TIMEOUT,    // 超时错误
    SHT30_ERROR_PARAM       // 参数错误
} SHT30_Error_t;

// 重复性等级定义
typedef enum {
    SHT30_REPEATABILITY_HIGH = 0,   // 高重复性
    SHT30_REPEATABILITY_MEDIUM,     // 中重复性
    SHT30_REPEATABILITY_LOW         // 低重复性
} SHT30_Repeatability_t;

// 测量频率定义（仅用于周期性测量）
typedef enum {
    SHT30_FREQUENCY_HZ5 = 0,    // 0.5 Hz
    SHT30_FREQUENCY_1HZ,        // 1 Hz
    SHT30_FREQUENCY_2HZ,        // 2 Hz
    SHT30_FREQUENCY_4HZ,        // 4 Hz
    SHT30_FREQUENCY_10HZ        // 10 Hz
} SHT30_Frequency_t;

// 函数声明
void SHT30_Init(void);
SHT30_Error_t SHT30_SoftReset(void);
void SHT30_CMD(uint16_t cmd);
uint8_t SHT30_Read_Humiture(int *temp, uint16_t *humi);
SHT30_Error_t SHT30_ReadData(SHT30_Data_t *data);
SHT30_Error_t SHT30_ReadDataWithRepeatability(SHT30_Data_t *data, SHT30_Repeatability_t repeatability);
SHT30_Error_t SHT30_StartPeriodicMeasurement(SHT30_Frequency_t frequency, SHT30_Repeatability_t repeatability);
SHT30_Error_t SHT30_StopPeriodicMeasurement(void);
SHT30_Error_t SHT30_ReadPeriodicData(SHT30_Data_t *data);
SHT30_Error_t SHT30_HeaterEnable(void);
SHT30_Error_t SHT30_HeaterDisable(void);
SHT30_Error_t SHT30_ReadStatus(uint16_t *status);
SHT30_Error_t SHT30_ClearStatus(void);
unsigned char SHT3X_CRC(uint8_t *data, uint8_t len);

// 内联函数：温度转换
static inline float SHT30_ConvertTemperature(uint16_t raw_temp) {
    return -45.0f + 175.0f * (float)raw_temp / 65535.0f;
}

// 内联函数：湿度转换
static inline float SHT30_ConvertHumidity(uint16_t raw_humi) {
    float humidity = 100.0f * (float)raw_humi / 65535.0f;
    // 湿度范围限制
    if (humidity > 100.0f) humidity = 100.0f;
    if (humidity < 0.0f) humidity = 0.0f;
    return humidity;
}

#endif /* __SHT30_H */