#include "../inc/mpu6050.h"
#include "pinctrl.h"
#include "i2c.h"
#include "soc_osal.h"
#include "gpio.h"

#define MPU6050_ADDRESS 0x68
#define I2C_SET_BAUDRATE 400000
#define I2C_MASTER_ADDR 0x0
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2

#define MPU6050_PWR_MGMT_1 0x6B
#define MPU6050_PWR_MGMT_2 0x6C
#define MPU6050_SMPLRT_DIV 0x19
#define MPU6050_CONFIG 0x1A
#define MPU6050_GYRO_CONFIG 0x1B
#define MPU6050_ACCEL_CONFIG 0x1C
#define MPU6050_ACCEL_XOUT_H 0x3B
#define MPU6050_GYRO_XOUT_H 0x43

static void app_i2c_init_pin(void);
static void MPU6050_WriteReg(uint8_t reg, uint8_t data);
static uint8_t MPU6050_ReadReg(uint8_t reg);

static void app_i2c_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_pull(CONFIG_I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_STRONG_UP);
    uapi_pin_set_pull(CONFIG_I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_STRONG_UP);
    uapi_gpio_set_val(CONFIG_I2C_SCL_MASTER_PIN, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(CONFIG_I2C_SDA_MASTER_PIN, GPIO_LEVEL_HIGH);
}

static void MPU6050_WriteReg(uint8_t reg, uint8_t data)
{
    i2c_data_t mpudata = {0};
    uint8_t databuff[2] = {reg, data};
    mpudata.send_buf = databuff;
    mpudata.send_len = sizeof(databuff);
    uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, MPU6050_ADDRESS, &mpudata);
}

static uint8_t MPU6050_ReadReg(uint8_t reg)
{
    i2c_data_t mpudata = {0};
    uint8_t data[2] = {0};
    mpudata.send_buf = &reg;
    mpudata.send_len = 1;
    mpudata.receive_buf = data;
    mpudata.receive_len = 1;
    uapi_i2c_master_writeread(CONFIG_I2C_MASTER_BUS_ID, MPU6050_ADDRESS, &mpudata);
    return data[0];
}

void MPU6050_Init(void)
{
    app_i2c_init_pin();
    uapi_i2c_master_init(CONFIG_I2C_MASTER_BUS_ID, I2C_SET_BAUDRATE, I2C_MASTER_ADDR);

    MPU6050_WriteReg(MPU6050_PWR_MGMT_1, 0x01);
    MPU6050_WriteReg(MPU6050_PWR_MGMT_2, 0x00);
    MPU6050_WriteReg(MPU6050_SMPLRT_DIV, 0x09);
    MPU6050_WriteReg(MPU6050_CONFIG, 0x06);
    MPU6050_WriteReg(MPU6050_GYRO_CONFIG, 0x18);
    MPU6050_WriteReg(MPU6050_ACCEL_CONFIG, 0x18);
}

void MPU6050_GetData(MPU6050_Data_t *data)
{
    uint8_t buf[14];

    for (int i = 0; i < 14; i++)
    {
        buf[i] = MPU6050_ReadReg(MPU6050_ACCEL_XOUT_H + i);
    }

    data->accel.x = (int16_t)((buf[0] << 8) | buf[1]);
    data->accel.y = (int16_t)((buf[2] << 8) | buf[3]);
    data->accel.z = (int16_t)((buf[4] << 8) | buf[5]);

    data->gyro.x = (int16_t)((buf[8] << 8) | buf[9]);
    data->gyro.y = (int16_t)((buf[10] << 8) | buf[11]);
    data->gyro.z = (int16_t)((buf[12] << 8) | buf[13]);
}