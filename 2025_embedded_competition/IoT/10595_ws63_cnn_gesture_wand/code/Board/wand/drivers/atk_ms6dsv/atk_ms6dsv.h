#ifndef __ATK_MS6DSV_H__
#define __ATK_MS6DSV_H__

#include "lsm6dsv16x_reg.h"
#include <stdint.h>

/* 引脚定义 */
#define ATK_MS6DSV_I2C_SCL_GPIO_PIN 16
#define ATK_MS6DSV_I2C_SDA_GPIO_PIN 15
#define ATK_MS6DSV_I2C_BAUDRATE 100000

#define LITEOS_MODE_PIN_I2C 2
#define LITEOS_I2C_MASTER_ADDR 0x0
#define LITEOS_I2C_MASTER_BUS_ID 1

/* 错误定义 */
#define ATK_MS6DSV_SUCESS 0
#define ATK_MS6DSV_FAILURE 1
#define ATK_MS6DSV_DATA_NOT_READY 2

/* 导出模块对象 */
extern stmdev_ctx_t atk_ms6dsv;

/* 函数定义 */

/**
 * @brief 初始化 atk_ms6dsv 姿态传感器模块
 *
 * @return uint8_t
 */
uint8_t atk_ms6dsv_init(void);

/**
 * @brief 读取 加速度 数据
 *
 * @param acc_mg
 * @return uint8_t
 */
uint8_t atk_ms6dsv_read_acceleration(float *acc_mg);

/**
 * @brief 读取 角度 数据
 *
 * @param gyro_mg
 * @return uint8_t
 */
uint8_t atk_ms6dsv_read_angular_rate(float *gyro_mg);

uint8_t atk_ms6dsv_read_acceleration_angular_rate(float *acc_mg,
                                                  float *angular_rate_mdps);

#endif // __ATK_MS6DSV_H__