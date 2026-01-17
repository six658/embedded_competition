#include "mpu6050.h"
#include <stdio.h>
#include <unistd.h>
#include "hi_i2c.h"
#include "hi_io.h"

#define I2C_IDX         0
#define MPU6050_REG_PWR_MGMT_1   0x6B
#define MPU6050_REG_ACCEL_XOUT_H 0x3B

#ifndef MPU6050_I2C_ADDR
#define MPU6050_I2C_ADDR 0x68
#endif

// 静态函数声明，防止隐式声明警告和类型冲突
static int mpu6050_write_byte(uint8_t reg, uint8_t data);
static int mpu6050_read_bytes(uint8_t reg, uint8_t *buf, uint8_t len);

int mpu6050_init(void)
{
    // 正确的I2C0复用宏
    hi_io_set_func(HI_IO_NAME_GPIO_13, HI_IO_FUNC_GPIO_14_I2C0_SCL);
    hi_io_set_func(HI_IO_NAME_GPIO_14, HI_IO_FUNC_GPIO_13_I2C0_SDA);

    printf("[MPU6050] Initializing I2C...\r\n");
    hi_i2c_init(I2C_IDX, 400000);

    printf("[MPU6050] Writing to PWR_MGMT_1 (0x%02X)...\r\n", MPU6050_REG_PWR_MGMT_1);
    int ret = mpu6050_write_byte(MPU6050_REG_PWR_MGMT_1, 0x00);
    if (ret != 0) {
        printf("[MPU6050] Write failed with error code: %d\r\n", ret);
        return -1;
    }
    usleep(10000);
    return 0;
}

int mpu6050_read(mpu6050_data_t *data)
{
    uint8_t buf[14] = {0};
    if (mpu6050_read_bytes(MPU6050_REG_ACCEL_XOUT_H, buf, 14) != 0) {
        printf("[MPU6050] Read sensor data failed!\r\n");
        return -1;
    }
    data->accel_x = (int16_t)((buf[0] << 8) | buf[1]);
    data->accel_y = (int16_t)((buf[2] << 8) | buf[3]);
    data->accel_z = (int16_t)((buf[4] << 8) | buf[5]);
    data->temp    = (int16_t)((buf[6] << 8) | buf[7]);
    data->gyro_x  = (int16_t)((buf[8] << 8) | buf[9]);
    data->gyro_y  = (int16_t)((buf[10] << 8) | buf[11]);
    data->gyro_z  = (int16_t)((buf[12] << 8) | buf[13]);
    return 0;
}

static int mpu6050_write_byte(uint8_t reg, uint8_t data)
{
    hi_i2c_data i2c_data = {0};
    uint8_t buf[2] = {reg, data};
    i2c_data.send_buf = buf;
    i2c_data.send_len = 2;
    return hi_i2c_write(I2C_IDX, (MPU6050_I2C_ADDR << 1), &i2c_data);
}

static int mpu6050_read_bytes(uint8_t reg, uint8_t *buf, uint8_t len)
{
    hi_i2c_data i2c_data = {0};
    i2c_data.send_buf = &reg;
    i2c_data.send_len = 1;
    i2c_data.receive_buf = buf;
    i2c_data.receive_len = len;
    return hi_i2c_read(I2C_IDX, (MPU6050_I2C_ADDR << 1), &i2c_data);
}