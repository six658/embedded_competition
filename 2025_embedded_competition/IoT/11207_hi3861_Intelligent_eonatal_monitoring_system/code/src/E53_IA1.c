/*
 * Copyright (c) 2020 Nanjing Xiaoxiongpai Intelligent Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include "cmsis_os2.h"
#include "E53_IA1.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_i2c.h"
#include "wifiiot_i2c_ex.h"

E53_IA1_Data_TypeDef E53_IA1_Data;

/***************************************************************
* 函数名称: E53_IA1_IO_Init
* 说    明: E53_IA1_GPIO初始化
* 参    数: 无
* 返 回 值: 无
***************************************************************/
static void E53_IA1_IO_Init(void)
{
    GpioInit();
    
    // GPIO配置
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_GPIO_DIR_OUT);
    
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_IO_FUNC_GPIO_14_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_GPIO_DIR_OUT);

    // 有I2C1配置（GPIO_0和GPIO_1）
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_IO_FUNC_GPIO_0_I2C1_SDA);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_1, WIFI_IOT_IO_FUNC_GPIO_1_I2C1_SCL);
    I2cInit(WIFI_IOT_I2C_IDX_1, 400000);
    I2cSetBaudrate(WIFI_IOT_I2C_IDX_1, 400000);
    
    // I2C0配置（GPIO_9和GPIO_10）用于MPU6050
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_IO_FUNC_GPIO_9_I2C0_SCL);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_I2C0_SDA);
    I2cInit(WIFI_IOT_I2C_IDX_0, 400000);
    I2cSetBaudrate(WIFI_IOT_I2C_IDX_0, 400000);
    
    // GPIO_3用于睡觉状态LED控制
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_3, WIFI_IOT_IO_FUNC_GPIO_3_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_3, WIFI_IOT_GPIO_DIR_OUT);
}

/***************************************************************
* 函数名称: Init_BH1750
* 说    明: 写命令初始化BH1750
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void Init_BH1750(void)
{
    WifiIotI2cData bh1750_i2c_data = {0};
    uint8_t send_data[1] = {0x01};
    bh1750_i2c_data.sendBuf = send_data;
    bh1750_i2c_data.sendLen = 1;
    I2cWrite(WIFI_IOT_I2C_IDX_1, (BH1750_Addr << 1) | 0x00, &bh1750_i2c_data);
}

/***************************************************************
* 函数名称: Start_BH1750
* 说    明: 启动BH1750
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void Start_BH1750(void)
{
    WifiIotI2cData bh1750_i2c_data = {0};
    uint8_t send_data[1] = {0x10};
    bh1750_i2c_data.sendBuf = send_data;
    bh1750_i2c_data.sendLen = 1;
    I2cWrite(WIFI_IOT_I2C_IDX_1, (BH1750_Addr << 1) | 0x00, &bh1750_i2c_data);
}

/***************************************************************
* 函数名称: SHT30_reset
* 说    明: SHT30复位
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void SHT30_reset(void)
{
    WifiIotI2cData sht30_i2c_data = {0};
    uint8_t send_data[2] = {0x30, 0xA2};
    sht30_i2c_data.sendBuf = send_data;
    sht30_i2c_data.sendLen = 2;
    I2cWrite(WIFI_IOT_I2C_IDX_1, (SHT30_Addr << 1) | 0x00, &sht30_i2c_data);
}

/***************************************************************
* 函数名称: Init_SHT30
* 说    明: 初始化SHT30，设置测量周期
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void Init_SHT30(void)
{
    WifiIotI2cData sht30_i2c_data = {0};
    uint8_t send_data[2] = {0x22, 0x36};
    sht30_i2c_data.sendBuf = send_data;
    sht30_i2c_data.sendLen = 2;
    I2cWrite(WIFI_IOT_I2C_IDX_1, (SHT30_Addr << 1) | 0x00, &sht30_i2c_data);
}

/***************************************************************
* 函数名称: SHT3x_CheckCrc
* 说    明: 检查数据正确性
* 参    数: data：读取到的数据
						nbrOfBytes：需要校验的数量
						checksum：读取到的校对比验值
* 返 回 值: 校验结果，0-成功		1-失败
***************************************************************/
static uint8_t SHT3x_CheckCrc(uint8_t data[], uint8_t nbrOfBytes, uint8_t checksum)
{

    uint8_t crc = 0xFF;
    uint8_t bit = 0;
    uint8_t byteCtr;
    const int16_t POLYNOMIAL = 0x131;
    //calculates 8-Bit checksum with given polynomial
    for (byteCtr = 0; byteCtr < nbrOfBytes; ++byteCtr)
    {
        crc ^= (data[byteCtr]);
        for (bit = 8; bit > 0; --bit)
        {
            if (crc & 0x80)
                crc = (crc << 1) ^ POLYNOMIAL;
            else
                crc = (crc << 1);
        }
    }

    if (crc != checksum)
        return 1;
    else
        return 0;
}

/***************************************************************
* 函数名称: SHT3x_CalcTemperatureC
* 说    明: 温度计算
* 参    数: u16sT：读取到的温度原始数据
* 返 回 值: 计算后的温度数据
***************************************************************/
static float SHT3x_CalcTemperatureC(uint16_t u16sT)
{

    float temperatureC = 0;

    u16sT &= ~0x0003;

    temperatureC = (175 * (float)u16sT / 65535 - 45);

    return temperatureC;
}

/***************************************************************
* 函数名称: SHT3x_CalcRH
* 说    明: 湿度计算
* 参    数: u16sRH：读取到的湿度原始数据
* 返 回 值: 计算后的湿度数据
***************************************************************/
static float SHT3x_CalcRH(uint16_t u16sRH)
{

    float humidityRH = 0;

    u16sRH &= ~0x0003;

    humidityRH = (100 * (float)u16sRH / 65535);

    return humidityRH;
}

// 新增MPU6050相关函数
/***************************************************************
* 函数功能: 通过I2C0写入一个值到指定寄存器内
***************************************************************/
void I2C_MPU6050_WriteData(uint8_t Reg, uint8_t Value)
{
    WifiIotI2cData mpu6050_i2c_data = { 0 };
    uint8_t send_data[2] = { Reg, Value };
    mpu6050_i2c_data.sendBuf = send_data;
    mpu6050_i2c_data.sendLen = 2;
    I2cWrite(WIFI_IOT_I2C_IDX_0, (MPU6050_SLAVE_ADDRESS<<1)|0x00, &mpu6050_i2c_data);
}

/***************************************************************
* 函数功能: 通过I2C0读取一个指定寄存器内容
***************************************************************/
uint8_t I2C_MPU6050_ReadData(uint8_t Reg)
{
    uint8_t value = 0;
    uint32_t status = 0;
    WifiIotI2cData mpu6050_i2c_data = {0};
    uint8_t buffer[1] = {Reg};
    mpu6050_i2c_data.sendBuf = buffer;
    mpu6050_i2c_data.sendLen = 1;
    mpu6050_i2c_data.receiveBuf = &value;
    mpu6050_i2c_data.receiveLen = 1;
    status = I2cWriteread(WIFI_IOT_I2C_IDX_0, (MPU6050_SLAVE_ADDRESS<<1)|0x00, &mpu6050_i2c_data);
    if (status != 0) {
        printf("===== Error: I2C write status = 0x%x! =====\r\n", status);
        return status;
    }
    return value;
}

/***************************************************************
* 函数功能: 通过I2C0读取一段寄存器内容存放到指定的缓冲区内
***************************************************************/
uint8_t I2C_MPU6050_ReadBuffer(uint8_t Reg, uint8_t *pBuffer, uint16_t Length)
{
    uint32_t status = 0;
    WifiIotI2cData mpu6050_i2c_data = {0};
    uint8_t buffer[1] = {Reg};
    mpu6050_i2c_data.sendBuf = buffer;
    mpu6050_i2c_data.sendLen = 1;
    mpu6050_i2c_data.receiveBuf = pBuffer;
    mpu6050_i2c_data.receiveLen = Length;
    status = I2cWriteread(WIFI_IOT_I2C_IDX_0, (MPU6050_SLAVE_ADDRESS<<1)|0x00, &mpu6050_i2c_data);
    if (status != 0) {
        printf("===== Error: I2C write status = 0x%x! =====\r\n", status);
        return status;
    }
    return 0;
}

void MPU6050_WriteReg(uint8_t reg_add, uint8_t reg_dat)
{
    I2C_MPU6050_WriteData(reg_add, reg_dat);
}

void MPU6050_ReadData(uint8_t reg_add, unsigned char *Read, uint8_t num)
{
    I2C_MPU6050_ReadBuffer(reg_add, Read, num);
}

void MPU6050ReadAcc(short *accData)
{
    uint8_t buf[6];
    MPU6050_ReadData(MPU6050_ACC_OUT, buf, 6);
    accData[0] = (buf[0] << 8) | buf[1];
    accData[1] = (buf[2] << 8) | buf[3];
    accData[2] = (buf[4] << 8) | buf[5];
}

void MPU6050ReadGyro(short *gyroData)
{
    uint8_t buf[6];
    MPU6050_ReadData(MPU6050_GYRO_OUT, buf, 6);
    gyroData[0] = (buf[0] << 8) | buf[1];
    gyroData[1] = (buf[2] << 8) | buf[3];
    gyroData[2] = (buf[4] << 8) | buf[5];
}

void MPU6050ReadTemp(short *tempData)
{
    uint8_t buf[2];
    MPU6050_ReadData(MPU6050_RA_TEMP_OUT_H, buf, 2);
    *tempData = (buf[0] << 8) | buf[1];
}

void MPU6050_ReturnTemp(short *Temperature)
{
    short temp3;
    uint8_t buf[2];
    
    MPU6050_ReadData(MPU6050_RA_TEMP_OUT_H, buf, 2);
    temp3 = (buf[0] << 8) | buf[1];
    *Temperature = (((double)(temp3 + 13200)) / 280) - 13;
}

void MPU6050_Init(void)
{
    int i = 0, j = 0;
    // 延时
    for(i = 0; i < 1000; i++) {
        for(j = 0; j < 1000; j++) {
            ;
        }
    }
    
    MPU6050_WriteReg(MPU6050_RA_PWR_MGMT_1, 0X80);       // 复位MPU6050
    usleep(20000);
    MPU6050_WriteReg(MPU6050_RA_PWR_MGMT_1, 0X00);       // 唤醒MPU6050
    MPU6050_WriteReg(MPU6050_RA_INT_ENABLE, 0X00);       // 关闭所有中断
    MPU6050_WriteReg(MPU6050_RA_USER_CTRL, 0X00);        // I2C主模式关闭
    MPU6050_WriteReg(MPU6050_RA_FIFO_EN, 0X00);          // 关闭FIFO
    MPU6050_WriteReg(MPU6050_RA_INT_PIN_CFG, 0X80);      // 中断的逻辑电平模式
    MPU6050_WriteReg(MPU6050_RA_MOT_THR, 0x03);          // 运动阈值
    MPU6050_WriteReg(MPU6050_RA_MOT_DUR, 0x14);          // 检测时间20ms
    MPU6050_WriteReg(MPU6050_RA_CONFIG, 0x04);           // 配置外部引脚采样和DLPF数字低通滤波器
    MPU6050_WriteReg(MPU6050_RA_ACCEL_CONFIG, 0x1C);     // 加速度传感器量程和高通滤波器配置
    MPU6050_WriteReg(MPU6050_RA_INT_PIN_CFG, 0X1C);      // INT引脚低电平平时
    MPU6050_WriteReg(MPU6050_RA_INT_ENABLE, 0x40);       // 中断使能寄存器
}

uint8_t MPU6050ReadID(void)
{
    unsigned char Re = 0;
    MPU6050_ReadData(MPU6050_RA_WHO_AM_I, &Re, 1);
    if(Re != 0x68) {
        printf("MPU6050 dectected error!\r\n");
        return 0;
    } else {
        return 1;
    }
}

/***************************************************************
* 函数名称: Cover_LED_StatusSet
* 说    明: 睡觉状态LED控制（GPIO_3）
* 参    数: status,ENUM枚举的数据
*           OFF,关
*           ON,开
* 返 回 值: 无
***************************************************************/
void Cover_LED_StatusSet(E53_IA1_Status_ENUM status)
{
    if(status == ON)
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_3, 1);  // 设置GPIO_3输出高电平点亮LED
    if(status == OFF)
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_3, 0);  // 设置GPIO_3输出低电平关闭LED
}

/***************************************************************
* 函数名称: E53_IA1_Init
* 说    明: 初始化E53_IA1
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void E53_IA1_Init(void)
{
    E53_IA1_IO_Init();
    Init_BH1750();
    MPU6050_Init();  // 新增MPU6050初始化
    osDelay(100);
}

/***************************************************************
* 函数名称: E53_IA1_Read_Data
* 说    明: 读取数据
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void E53_IA1_Read_Data(void)
{
    short Accel[3];
    short Temp;
    
    // 读取原有传感器数据（使用I2C1）
    SHT30_Start_Measure();
    osDelay(100);
    SHT30_read_result();
    Start_BH1750();
    osDelay(180);
    Convert_BH1750();
    
    // 读取MPU6050数据（使用I2C0）
    if (MPU6050ReadID() == 1) {
        MPU6050ReadAcc(Accel);
        MPU6050_ReturnTemp(&Temp);
        E53_IA1_Data.Accel[0] = Accel[0];
        E53_IA1_Data.Accel[1] = Accel[1];
        E53_IA1_Data.Accel[2] = Accel[2];
    }
    
    usleep(50000);
}

/***************************************************************
* 函数名称: Light_StatusSet
* 说    明: 灯状态设置
* 参    数: status,ENUM枚举的数据
*									OFF,关
*									ON,开
* 返 回 值: 无
***************************************************************/
void Light_StatusSet(E53_IA1_Status_ENUM status)
{
    if (status == ON)

        //设置GPIO_2输出高电平点亮灯
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);
    if (status == OFF)

        //设置GPIO_2输出低电平关闭灯
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 0);
}

/***************************************************************
* 函数名称: Motor_StatusSet
* 说    明: 电机状态设置
* 参    数: status,ENUM枚举的数据
*									OFF,关
*									ON,开
* 返 回 值: 无
***************************************************************/
void Motor_StatusSet(E53_IA1_Status_ENUM status)
{
    if (status == ON)

        //设置GPIO_8输出高电平打开电机
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 1);

    if (status == OFF)

        //设置GPIO_8输出低电平关闭电机
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);
}

/***************************************************************
* 函数名称: SHT30_Start_Measure
* 说    明: 启动SHT30测量
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void SHT30_Start_Measure(void)
{
    WifiIotI2cData sht30_i2c_data = {0};
    uint8_t send_data[2] = {0x2C, 0x06};
    sht30_i2c_data.sendBuf = send_data;
    sht30_i2c_data.sendLen = 2;
    I2cWrite(WIFI_IOT_I2C_IDX_1, (SHT30_Addr << 1) | 0x00, &sht30_i2c_data);
}

/***************************************************************
* 函数名称: SHT30_read_result
* 说    明: 读取SHT30测量结果
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void SHT30_read_result(void)
{
    uint32_t ret, i;
    WifiIotI2cData sht30_i2c_data = {0};
    uint8_t recv_data[6] = {0};
    sht30_i2c_data.receiveBuf = recv_data;
    sht30_i2c_data.receiveLen = 6;
    ret = I2cRead(WIFI_IOT_I2C_IDX_1, (SHT30_Addr << 1) | 0x01, &sht30_i2c_data);
    if (ret == 0) {
        if ((SHT3x_CheckCrc(recv_data, 2, recv_data[2]) == 0) && (SHT3x_CheckCrc(&recv_data[3], 2, recv_data[5]) == 0)) {
            E53_IA1_Data.Temperature = SHT3x_CalcTemperatureC((recv_data[0] << 8) | recv_data[1]);
            E53_IA1_Data.Humidity = SHT3x_CalcRH((recv_data[3] << 8) | recv_data[4]);
        }
    }
}

/***************************************************************
* 函数名称: Convert_BH1750
* 说    明: 转换BH1750数据
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void Convert_BH1750(void)
{
    uint32_t ret;
    WifiIotI2cData bh1750_i2c_data = {0};
    uint8_t recv_data[2] = {0};
    bh1750_i2c_data.receiveBuf = recv_data;
    bh1750_i2c_data.receiveLen = 2;
    ret = I2cRead(WIFI_IOT_I2C_IDX_1, (BH1750_Addr << 1) | 0x01, &bh1750_i2c_data);
    if (ret == 0) {
        E53_IA1_Data.Lux = (float)(((recv_data[0] << 8) + recv_data[1]) / 1.2);
    }
}
