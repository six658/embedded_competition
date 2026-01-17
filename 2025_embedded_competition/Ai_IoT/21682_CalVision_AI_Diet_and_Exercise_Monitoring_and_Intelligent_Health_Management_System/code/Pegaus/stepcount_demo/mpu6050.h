#ifndef MPU6050_H
#define MPU6050_H

#include <stdio.h>
#include <unistd.h>
#include <stdint.h>
#include <limits.h>//用于 INT16_MIN/MAX

#include "iot_i2c.h"
#include "iot_errno.h"
#include "iot_gpio.h"

// 传感器数据结构体,原本的传感器数据
typedef struct
{
    int16_t accel_x, accel_y, accel_z; // 加速度 (LSB)
    int16_t gyro_x, gyro_y, gyro_z;    // 陀螺仪 (LSB)
    float temp;                        // 温度 (℃)
} MPU6050_Data;

// MPU6050寄存器定义
#define MPU6050_ADDR (0x68 << 1)      // I2C地址（AD0接地）
#define MPU6050_REG_PWR_MGMT_1 0x6B   // 电源管理寄存器
#define MPU6050_REG_ACCEL_XOUT_H 0x3B // 加速度计数据起始地址
#define MPU6050_REG_GYRO_XOUT_H 0x43  // 陀螺仪数据起始地址
#define MPU6050_REG_WHO_AM_I 0x75     // 设备ID寄存器

// 初始化MPU6050
uint32_t MPU6050_Init(uint8_t i2c_id, uint32_t baudrate);

// 读取传感器数据
uint32_t MPU6050_ReadData(MPU6050_Data *data);

// 读取设备ID（用于验证通信）
uint32_t MPU6050_ReadID(uint8_t *id);

// 单独读取陀螺仪数据的函数声明
uint32_t MPU6050_ReadGyro(int16_t *gyro_x, int16_t *gyro_y, int16_t *gyro_z);

// 单独读取加速度计数据的函数声明
uint32_t MPU6050_ReadAccel(int16_t *accel_x, int16_t *accel_y, int16_t *accel_z);

// 读取温度数据的函数声明
uint32_t MPU6050_ReadTemp(float *temperature);

#endif /* MPU6050_H */