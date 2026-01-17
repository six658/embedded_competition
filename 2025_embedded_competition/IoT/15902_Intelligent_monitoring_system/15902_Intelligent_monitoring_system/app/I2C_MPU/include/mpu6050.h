#ifndef __MPU6050_H__
#define __MPU6050_H__

#include <stdint.h>

typedef struct {
    int16_t accel_x;
    int16_t accel_y;
    int16_t accel_z;
    int16_t temp;
    int16_t gyro_x;
    int16_t gyro_y;
    int16_t gyro_z;
} mpu6050_data_t;

// 初始化MPU6050，返回0成功，非0失败
int mpu6050_init(void);

// 读取MPU6050数据，返回0成功，非0失败
int mpu6050_read(mpu6050_data_t *data);

#endif // __MPU6050_H__