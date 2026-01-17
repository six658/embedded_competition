#include "mpu6050.h"
#include "i2c.h"
#include "math.h"
#include "soc_osal.h"
#define MPU6050_ADDR         0x68
#define MPU6050_PWR_MGMT_1   0x6B
#define MPU6050_ACCEL_XOUT_H 0x3B
#define I2C_BUS_USED         1    // 使用的是 bus 1
#define PI 3.14159265f

static bool I2C_WriteByte(uint8_t reg, uint8_t data)
{
    uint8_t tx_buf[2] = { reg, data };
    i2c_data_t data_packet = {
        .send_buf = tx_buf,
        .send_len = 2,
        .receive_buf = NULL,
        .receive_len = 0,
    };
    return uapi_i2c_master_write(I2C_BUS_USED, MPU6050_ADDR, &data_packet) == 0;
}

static bool I2C_ReadBytes(uint8_t reg, uint8_t *buf, uint8_t len)
{
    i2c_data_t data_packet = {
        .send_buf = &reg,
        .send_len = 1,
        .receive_buf = buf,
        .receive_len = len,
    };
    
    errcode_t ret = uapi_i2c_master_writeread(I2C_BUS_USED, MPU6050_ADDR, &data_packet);
    if (ret != 0) {
        osal_printk("I2C Read Fail! reg=0x%02X, ret=0x%X\r\n", reg, ret);
    }
    return ret == 0;
}
bool MPU6050_Init(void)
{
    return I2C_WriteByte(MPU6050_PWR_MGMT_1, 0x00);  // 唤醒 MPU6050
}

void MPU6050_ReadRaw(int16_t *ax, int16_t *ay, int16_t *az,
                     int16_t *gx, int16_t *gy, int16_t *gz)
{
    uint8_t buf[14];
    I2C_ReadBytes(MPU6050_ACCEL_XOUT_H, buf, 14);

    *ax = (int16_t)(buf[0] << 8 | buf[1]);
    *ay = (int16_t)(buf[2] << 8 | buf[3]);
    *az = (int16_t)(buf[4] << 8 | buf[5]);

    *gx = (int16_t)(buf[8] << 8 | buf[9]);
    *gy = (int16_t)(buf[10] << 8 | buf[11]);
    *gz = (int16_t)(buf[12] << 8 | buf[13]);
}

float MPU6050_ReadAngleX(void)
{
    int16_t ax, ay, az, gx, gy, gz;
    MPU6050_ReadRaw(&ax, &ay, &az, &gx, &gy, &gz);

    // 计算基于加速度的 X 轴角度（绕 Y 轴）
    return atan2f((float)ay, (float)az) * 180.0f / PI;
}

float MPU6050_ReadAngleRoll(void)   /* around X 轴 (Roll) */
{
    int16_t ax, ay, az, gx, gy, gz;
    MPU6050_ReadRaw(&ax, &ay, &az, &gx, &gy, &gz);
    return atan2f((float)ay, (float)az) * 180.0f / PI;
}

float MPU6050_ReadAnglePitch(void)  /* around Y 轴 (Pitch) */
{
    int16_t ax, ay, az, gx, gy, gz;
    MPU6050_ReadRaw(&ax, &ay, &az, &gx, &gy, &gz);
    return atan2f(-(float)ax, sqrtf((float)ay*ay + (float)az*az)) * 180.0f / PI;
}

