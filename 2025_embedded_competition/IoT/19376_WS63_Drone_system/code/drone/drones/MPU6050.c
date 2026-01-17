#include "mpu6050.h"
#include "soc_osal.h"
#include "string.h"
#include "osal_debug.h"
#include "stdio.h"
char buff_test[30];
// 初始化MPU6050
uint8_t MPU_Init(i2c_bus_t bus)
{
    uint8_t res;
    
    // Hi3863的I2C初始化已经在外部完成，这里不需要再初始化
    
    MPU_Write_Byte(bus, MPU_PWR_MGMT1_REG, 0X80);  // 复位MPU6050
    osal_msleep(100);
    MPU_Write_Byte(bus, MPU_PWR_MGMT1_REG, 0X00);  // 唤醒MPU6050
    MPU_Set_Gyro_Fsr(bus, 3);                      // 陀螺仪传感器,±2000dps
    MPU_Set_Accel_Fsr(bus, 0);                     // 加速度传感器,±2g
    MPU_Set_Rate(bus, 50);                         // 设置采样率50Hz
    MPU_Write_Byte(bus, MPU_INT_EN_REG, 0X00);     // 关闭所有中断
    MPU_Write_Byte(bus, MPU_USER_CTRL_REG, 0X00);  // I2C主模式关闭
    MPU_Write_Byte(bus, MPU_FIFO_EN_REG, 0X00);    // 关闭FIFO
    MPU_Write_Byte(bus, MPU_INTBP_CFG_REG, 0X80);  // INT引脚低电平有效
    
    res = MPU_Read_Byte(bus, MPU_DEVICE_ID_REG);
    sprintf(buff_test,"read_byte = %d\r\n",res);
    osal_printk(buff_test);
    if(res == 0x98||res == 104)  // 器件ID正确
    {
        MPU_Write_Byte(bus, MPU_PWR_MGMT1_REG, 0X01);  // 设置CLKSEL,PLL X轴为参考
        MPU_Write_Byte(bus, MPU_PWR_MGMT2_REG, 0X00);  // 加速度与陀螺仪都工作
        MPU_Set_Rate(bus, 50);                         // 设置采样率为50Hz
    }
    else 
    {
        return 1;
    }
    return 0;
}

// 设置陀螺仪传感器满量程范围
uint8_t MPU_Set_Gyro_Fsr(i2c_bus_t bus, uint8_t fsr)
{
    return MPU_Write_Byte(bus, MPU_GYRO_CFG_REG, fsr<<3);
}

// 设置加速度传感器满量程范围
uint8_t MPU_Set_Accel_Fsr(i2c_bus_t bus, uint8_t fsr)
{
    return MPU_Write_Byte(bus, MPU_ACCEL_CFG_REG, fsr<<3);
}

// 设置数字低通滤波器
uint8_t MPU_Set_LPF(i2c_bus_t bus, uint16_t lpf)
{
    uint8_t data = 0;
    if(lpf >= 188) data = 1;
    else if(lpf >= 98) data = 2;
    else if(lpf >= 42) data = 3;
    else if(lpf >= 20) data = 4;
    else if(lpf >= 10) data = 5;
    else data = 6;
    
    return MPU_Write_Byte(bus, MPU_CFG_REG, data);
}

// 设置采样率(假定Fs=1KHz)
uint8_t MPU_Set_Rate(i2c_bus_t bus, uint16_t rate)
{
    uint8_t data;
    if(rate > 1000) rate = 1000;
    if(rate < 4) rate = 4;
    
    data = 1000/rate - 1;
    data = MPU_Write_Byte(bus, MPU_SAMPLE_RATE_REG, data);
    return MPU_Set_LPF(bus, rate/2);  // 自动设置LPF为采样率的一半
}

// 获取温度值
short MPU_Get_Temperature(i2c_bus_t bus)
{
    uint8_t buf[2];
    short raw;
    float temp;
    
    MPU_Read_Len(bus, MPU_ADDR, MPU_TEMP_OUTH_REG, 2, buf);
    raw = ((uint16_t)buf[0]<<8) | buf[1];
    temp = 36.53 + ((double)raw)/340;
    
    return temp*100;
}

// 获取陀螺仪原始值
uint8_t MPU_Get_Gyroscope(i2c_bus_t bus, short *gx, short *gy, short *gz)
{
    uint8_t buf[6], res;
    
    res = MPU_Read_Len(bus, MPU_ADDR, MPU_GYRO_XOUTH_REG, 6, buf);
    if(res == 0)
    {
        *gx = ((uint16_t)buf[0]<<8) | buf[1];
        *gy = ((uint16_t)buf[2]<<8) | buf[3];
        *gz = ((uint16_t)buf[4]<<8) | buf[5];
    }
    return res;
}

// 获取加速度原始值
uint8_t MPU_Get_Accelerometer(i2c_bus_t bus, short *ax, short *ay, short *az)
{
    uint8_t buf[6], res;
    
    res = MPU_Read_Len(bus, MPU_ADDR, MPU_ACCEL_XOUTH_REG, 6, buf);
    if(res == 0)
    {
        *ax = ((uint16_t)buf[0]<<8) | buf[1];
        *ay = ((uint16_t)buf[2]<<8) | buf[3];
        *az = ((uint16_t)buf[4]<<8) | buf[5];
    }
    return res;
}

// IIC连续写
uint8_t MPU_Write_Len(i2c_bus_t bus, uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf)
{
    uint8_t send_buf[len + 1];
    send_buf[0] = reg;
    memcpy(&send_buf[1], buf, len);
    
    i2c_data_t i2c_data = {
        .send_buf = send_buf,
        .send_len = len + 1,
        .receive_buf = NULL,
        .receive_len = 0
    };
    
    return uapi_i2c_master_write(bus, addr, &i2c_data);
}

// IIC连续读
uint8_t MPU_Read_Len(i2c_bus_t bus, uint8_t addr, uint8_t reg, uint8_t len, uint8_t *buf)
{
    // 先写入寄存器地址
    i2c_data_t write_data = {
        .send_buf = &reg,
        .send_len = 1,
        .receive_buf = NULL,
        .receive_len = 0
    };
    
    errcode_t ret = uapi_i2c_master_write(bus, addr, &write_data);
    if(ret != ERRCODE_SUCC) {
        return 1;
    }
    
    // 然后读取数据
    i2c_data_t read_data = {
        .send_buf = NULL,
        .send_len = 0,
        .receive_buf = buf,
        .receive_len = len
    };
    
    ret = uapi_i2c_master_read(bus, addr, &read_data);
    return (ret == ERRCODE_SUCC) ? 0 : 1;
}

// IIC写一个字节
uint8_t MPU_Write_Byte(i2c_bus_t bus, uint8_t reg, uint8_t data)
{
    uint8_t buf[2] = {reg, data};
    
    i2c_data_t i2c_data = {
        .send_buf = buf,
        .send_len = 2,
        .receive_buf = NULL,
        .receive_len = 0
    };
    
    return (uapi_i2c_master_write(bus, MPU_ADDR, &i2c_data) == ERRCODE_SUCC) ? 0 : 1;
}

// IIC读一个字节
uint8_t MPU_Read_Byte(i2c_bus_t bus, uint8_t reg)
{
    uint8_t data = 0;
    
    // 先写入寄存器地址
    i2c_data_t write_data = {
        .send_buf = &reg,
        .send_len = 1,
        .receive_buf = NULL,
        .receive_len = 0
    };
    
    errcode_t ret = uapi_i2c_master_write(bus, MPU_ADDR, &write_data);
    if(ret != ERRCODE_SUCC) {
        return 0;
    }
    
    // 然后读取数据
    i2c_data_t read_data = {
        .send_buf = NULL,
        .send_len = 0,
        .receive_buf = &data,
        .receive_len = 1
    };
    
    ret = uapi_i2c_master_read(bus, MPU_ADDR, &read_data);
    return (ret == ERRCODE_SUCC) ? data : 0;
}