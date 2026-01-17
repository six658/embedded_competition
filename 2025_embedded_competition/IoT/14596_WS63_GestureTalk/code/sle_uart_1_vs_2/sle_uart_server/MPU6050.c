#include "pinctrl.h"
#include "i2c.h"
#include "soc_osal.h"
#include "app_init.h"
#include <stdint.h>
#include "gpio.h"
#include <stdio.h>


#include "MPU6050.h"
#include <stdlib.h> // 包含stdlib.h以使用malloc和free
#include "math.h"
#include "calculation.h"



void MPU6050_WriteReg(uint8_t RegAddress, uint8_t Data)
{
    i2c_data_t mpudata = {0};
    uint8_t databuff[2] = {RegAddress, Data};
    mpudata.send_buf = databuff;
    mpudata.send_len = sizeof(databuff);
    uint32_t ret = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, MPU6050_ADDRESS, &mpudata);
    if (ret != ERRCODE_SUCC)
    {
        osal_printk("i2c%d master send error %x !\r\n", CONFIG_I2C_MASTER_BUS_ID, ret);
    }
}

uint8_t MPU6050_ReadReg(uint8_t RegAddress)
{
    i2c_data_t mpudata1 = {0};
    uint8_t databuff[2] = {0};
    mpudata1.send_buf = &RegAddress;
    mpudata1.send_len = sizeof(RegAddress);
    mpudata1.receive_buf = databuff;
    mpudata1.receive_len = sizeof(databuff);
    uint32_t ret = uapi_i2c_master_writeread(CONFIG_I2C_MASTER_BUS_ID, MPU6050_ADDRESS, &mpudata1);
    if (ret != ERRCODE_SUCC)
    {
        osal_printk("i2c%d master read error %x!\r\n", CONFIG_I2C_MASTER_BUS_ID, ret);
    }
    return databuff[0];
}

void MPU6050_Reg_Init(void)
{
    /*MPU6050寄存器初始化，需要对照MPU6050手册的寄存器描述配置，此处仅配置了部分重要的寄存器*/
    MPU6050_WriteReg(MPU6050_RA_PWR_MGMT_1, 0X80); // 复位MPU6050(手册上写的是0x40!,原来的代码是0x80)
    osal_udelay(20000);
    MPU6050_WriteReg(MPU6050_RA_PWR_MGMT_1, 0X00);  // 唤醒MPU6050
    MPU6050_WriteReg(MPU6050_RA_INT_ENABLE, 0X00);  // 关闭所有中断
    MPU6050_WriteReg(MPU6050_RA_USER_CTRL, 0X00);   // I2C主模式关闭
    MPU6050_WriteReg(MPU6050_RA_FIFO_EN, 0X00);     // 关闭FIFO
    MPU6050_WriteReg(MPU6050_RA_INT_PIN_CFG, 0X80); // 中断的逻辑电平模式,设置为0，中断信号为高电；设置为1，中断信号为低电平时。
    // MotionInterrupt();                              // 运动中断
    MPU6050_WriteReg(MPU6050_RA_CONFIG, 0x04);       // 配置外部引脚采样和DLPF数字低通滤波器
    MPU6050_WriteReg(MPU6050_RA_ACCEL_CONFIG, 0x18); // 加速度传感器量程和高通滤波器配置
    MPU6050_WriteReg(MPU6050_GYRO_CONFIG, 0x18);    //陀螺仪传感器量程
    MPU6050_WriteReg(MPU6050_RA_INT_PIN_CFG, 0X1C);  // INT引脚低电平平时
    MPU6050_WriteReg(MPU6050_RA_INT_ENABLE, 0x40);   // 中断使能寄存器
}




void app_i2c_init_pin(void)
{
    /* I2C pinmux. */
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    // 设置数据线上拉
    uapi_pin_set_pull(CONFIG_I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_STRONG_UP);
    uapi_pin_set_pull(CONFIG_I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_STRONG_UP);
    // 设置默认为低电平
    uapi_gpio_set_val(CONFIG_I2C_SCL_MASTER_PIN, GPIO_LEVEL_HIGH);
    uapi_gpio_set_val(CONFIG_I2C_SDA_MASTER_PIN, GPIO_LEVEL_HIGH);
    osal_printk("i2c_init_pin succ");

}



void MPU6050_i2c_init(void)
{
    uint32_t baudrate = I2C_SET_BAUDRATE;
    uint8_t hscode = I2C_MASTER_ADDR;
    app_i2c_init_pin();
    errcode_t ret = uapi_i2c_master_init(CONFIG_I2C_MASTER_BUS_ID, baudrate, hscode);
    if (ret != 0)
    {
        osal_printk("i2c init failed, ret = %0x\r\n", ret);
    }
}

void MPU6050_Init(void)
{
    
    MPU6050_i2c_init();   // 初始化MPU6050
    for(uint8_t i = 0; i < SENSOR_COUNT; i++)
    {
        select_mpu_channel(i); // 选择MPU6050通道
        osal_mdelay(10);    // 等待10ms，确保通道切换稳定
        MPU6050_Reg_Init();           // 配置MPU6050寄存器
    }

}



void MPU6050_GetData(MPU6050_SensorData* data)
{
    

    uint8_t DataH, DataL;

    // 读取加速度计数据
    DataH = MPU6050_ReadReg(MPU6050_ACCEL_XOUT_H);
    DataL = MPU6050_ReadReg(MPU6050_ACCEL_XOUT_L);
    data->acc_x = (int16_t)(DataH << 8 | DataL) / 2048.0f;

    DataH = MPU6050_ReadReg(MPU6050_ACCEL_YOUT_H);
    DataL = MPU6050_ReadReg(MPU6050_ACCEL_YOUT_L);
    data->acc_y = (int16_t)(DataH << 8 | DataL) / 2048.0f;

    DataH = MPU6050_ReadReg(MPU6050_ACCEL_ZOUT_H);
    DataL = MPU6050_ReadReg(MPU6050_ACCEL_ZOUT_L);
    data->acc_z = (int16_t)(DataH << 8 | DataL) / 2048.0f;

    // 读取陀螺仪数据
    DataH = MPU6050_ReadReg(MPU6050_GYRO_XOUT_H);
    DataL = MPU6050_ReadReg(MPU6050_GYRO_XOUT_L);
    data->gyro_x = (int16_t)(DataH << 8 | DataL) / 16.4f;

    DataH = MPU6050_ReadReg(MPU6050_GYRO_YOUT_H);
    DataL = MPU6050_ReadReg(MPU6050_GYRO_YOUT_L);
    data->gyro_y = (int16_t)(DataH << 8 | DataL) / 16.4f;

    DataH = MPU6050_ReadReg(MPU6050_GYRO_ZOUT_H);
    DataL = MPU6050_ReadReg(MPU6050_GYRO_ZOUT_L);
    data->gyro_z = (int16_t)(DataH << 8 | DataL) / 16.4f;

}

// 选择mpu
void select_mpu_channel(uint8_t id)
{
    if (id > 7) 
        return; // PCA9548A 只有8个通道（0~7）

    uint8_t ctrl = (1 << id);  
    i2c_data_t i2c_data = {0};
    i2c_data.send_buf = &ctrl;
    i2c_data.send_len = sizeof(ctrl);

    int ret = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, PCA9548A_ADDRESS, &i2c_data);
    if (ret != 0) 
    {
        printf("I2C write to PCA9548A failed: %d\n", ret);
    }
}


   







