#ifndef MPU6050_H
#define MPU6050_H

#include <stdint.h>
#include <stdbool.h>
#include "cmsis_os2.h"
#include "gpio.h"
#include "pinctrl.h"
#include "common_def.h"
#include "i2c.h"
#include <bits/alltypes.h>

#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2

bool MPU6050_Init(void);
void MPU6050_ReadRaw(int16_t *ax, int16_t *ay, int16_t *az,
                     int16_t *gx, int16_t *gy, int16_t *gz);
float MPU6050_ReadAngleX(void);  // 获取基于加速度的 X 轴角度
float MPU6050_ReadAngleRoll(void);   // 横滚，基于加速度
float MPU6050_ReadAnglePitch(void);  // 俯仰，基于加速度


#endif
