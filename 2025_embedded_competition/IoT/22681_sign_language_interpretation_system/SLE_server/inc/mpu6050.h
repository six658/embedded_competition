#ifndef __MPU6050_H__
#define __MPU6050_H__

#include <stdint.h>
#define CONFIG_I2C_MASTER_BUS_ID 1

typedef struct {
    struct {
        int16_t x;
        int16_t y;
        int16_t z;
    } accel;
    struct {
        int16_t x;
        int16_t y;
        int16_t z;
    } gyro;
} MPU6050_Data_t;



void MPU6050_Init(void);
void MPU6050_GetData(MPU6050_Data_t *data);

#endif