#ifndef __CALCULATION_H__
#define __CALCULATION_H__


#define KI          0.001f //加速度观测值修正积分系数
#define KP          20.0f //比例系数KP
#define ALPHA 0.3f       //卡尔曼滤波系数
#include "MPU6050.h"


// 定义欧拉角结构体
typedef struct {
    float pitch;
    float roll;
    float yaw;
} EulerAngle;

// 四元数结构体
typedef struct {
    float w; 
    float x; 
    float y;
    float z;
} Quaternion;
// 使用四元数更新姿态

//extern Quaternion* q; 
//extern EulerAngle* eulerangle;

void update_quaternion(Quaternion* q, float gyro_x, float gyro_y, float gyro_z);

EulerAngle quaternion_to_euler(Quaternion q);
void update(MPU6050_SensorData* MPU6050Data,  Quaternion* q);
void get_dxdydz(uint8_t id, MPU6050_SensorData* data, float* dx, float* dy, float* dz);

#endif
