#include "mpu6050.h"
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "iot_i2c.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_errno.h"

static uint32_t MPU6050_ReadRegs(uint8_t startRegAddr, uint8_t *data, uint16_t len);
static uint8_t g_i2c_id = 0; // 保存I2C控制器编号

/* 写入MPU6050寄存器 */
static uint32_t MPU6050_WriteReg(uint8_t regAddr, uint8_t regValue)
{
    uint8_t buf[2] = {regAddr, regValue};
    return IoTI2cWrite(g_i2c_id, MPU6050_ADDR, buf, 2);
}

/* 读取MPU6050寄存器（连续读取多个） */
static uint32_t MPU6050_ReadRegs(uint8_t startRegAddr, uint8_t *data, uint16_t len)
{
    if (IoTI2cWrite(g_i2c_id, MPU6050_ADDR, &startRegAddr, 1) != IOT_SUCCESS)
    {
        return IOT_FAILURE;
    }
    return IoTI2cRead(g_i2c_id, MPU6050_ADDR, data, len);
}

/* 初始化MPU6050 */
uint32_t MPU6050_Init(uint8_t i2c_id, uint32_t baudrate)
{
    g_i2c_id = i2c_id;

    // 配置gpio复用为I2c功能
    IoTGpioInit(13); /* 初始化gpio13 */
    IoTGpioInit(14); /* 初始化gpio14 */

    IoSetFunc(13, IOT_IO_FUNC_GPIO_13_I2C0_SDA); // 手册里面定义的复用功能
    IoSetFunc(14, IOT_IO_FUNC_GPIO_14_I2C0_SCL);

    IoSetPull(13, IOT_IO_PULL_UP);
    IoSetPull(14, IOT_IO_PULL_UP);

    // 初始化I2C控制器
    if (IoTI2cInit(g_i2c_id, baudrate) != IOT_SUCCESS)
    {
        printf("[MPU6050] I2C init failed!\n");
        return IOT_FAILURE;
    }

    // 唤醒MPU6050（写入PWR_MGMT_1寄存器）这是一个电源管理的寄存器
    if (MPU6050_WriteReg(MPU6050_REG_PWR_MGMT_1, 0x00) != IOT_SUCCESS)
    {
        printf("[MPU6050] Wakeup failed!\n");
        return IOT_FAILURE;
    }

    return IOT_SUCCESS;
}

/* 读取设备ID */
uint32_t MPU6050_ReadID(uint8_t *id)
{
    return MPU6050_ReadRegs(MPU6050_REG_WHO_AM_I, id, 1);
}

/* 读取完整传感器数据 */
uint32_t MPU6050_ReadData(MPU6050_Data *data)
{
    uint8_t raw_data[14]; // 14字节：加速度(6) + 温度(2) + 陀螺仪(6)

    if (MPU6050_ReadRegs(MPU6050_REG_ACCEL_XOUT_H, raw_data, 14) != IOT_SUCCESS)
    {
        return IOT_FAILURE;
    }

    // 解析加速度（高位在前）
    data->accel_x = (int16_t)((raw_data[0] << 8) | raw_data[1]);
    data->accel_y = (int16_t)((raw_data[2] << 8) | raw_data[3]);
    data->accel_z = (int16_t)((raw_data[4] << 8) | raw_data[5]);

    // 解析温度（原始值转换为℃）
    int16_t temp_raw = (int16_t)((raw_data[6] << 8) | raw_data[7]);
    data->temp = (float)temp_raw / 340.0f + 36.53f;

    // 解析陀螺仪
    data->gyro_x = (int16_t)((raw_data[8] << 8) | raw_data[9]);
    data->gyro_y = (int16_t)((raw_data[10] << 8) | raw_data[11]);
    data->gyro_z = (int16_t)((raw_data[12] << 8) | raw_data[13]);

    return IOT_SUCCESS;
}
