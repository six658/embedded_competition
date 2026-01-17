#include "pinctrl.h"
#include "soc_osal.h"
#include "i2c.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "common_def.h"
#include "systick.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "stdio.h"
#ifndef __MPU6050_H__
#define __MPU6050_H__

// Yaw专用数据结构体
typedef struct {
    // 原始数据
    int16_t Gyro_Z_RAW;   // Z轴陀螺仪原始值
    
    // 物理量
    float Gz;             // Z轴角速度(°/s)
    
    // 角度数据
    float KalmanYaw;      // 卡尔曼滤波后的Yaw角(°)
    float RawYaw;         // 原始积分Yaw角(°)
    float yaw;
} MPU6050_Yaw_t;

// 卡尔曼滤波器结构体
typedef struct {
    float Q_angle;    // 过程噪声协方差(角度)
    float Q_bias;     // 过程噪声协方差(零偏)
    float R_measure;  // 测量噪声协方差
    
    float angle;      // 计算出的角度
    float bias;       // 陀螺仪零偏
    float P[2][2];    // 误差协方差矩阵
} Kalman_t;

// 函数声明
errcode_t MPU6050_Yaw_Init(void);
void MPU6050_Read_Gyro_Z(MPU6050_Yaw_t *DataStruct);
void MPU6050_Update_Yaw(MPU6050_Yaw_t *DataStruct);
double Kalman_getAngle(Kalman_t *Kalman, double newAngle, double newRate, double dt);
void MPU6050_Calibrate_Gyro_Z(MPU6050_Yaw_t *DataStruct, uint16_t samples);
void MPU6050_Reset_Yaw(MPU6050_Yaw_t *DataStruct);

#endif /* __MPU6050_H__ */



