/*
 * Copyright (c) 2020 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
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
#include "wifiiot_pwm.h"
#include "wifiiot_adc.h"

#define CAL_PPM 20  //校准环境中PPM值
#define RL 1        //RL阻值

static float R0;    //元件在洁净空气中的阻值

/***************************************************************
* 函数名称: E53_IA1_IO_Init
* 说    明: E53_IA1_GPIO初始化
* 参    数: 无
* 返 回 值: 无
***************************************************************/
static void E53_IA1_IO_Init(void)
{
    GpioInit();

    //设置GPIO_2的复用功能为普通GPIO  风扇
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_3, WIFI_IOT_IO_FUNC_GPIO_3_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_3, WIFI_IOT_GPIO_DIR_OUT);

    //设置GPIO_2的复用功能为普通GPIO   LED灯
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_12, WIFI_IOT_IO_FUNC_GPIO_12_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_12, WIFI_IOT_GPIO_DIR_OUT);

    // //土壤湿度
    // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_IO_FUNC_GPIO_7_GPIO);//设置GPIO_8的复用功能为普通GPIO
    // GpioSetDir(WIFI_IOT_IO_NAME_GPIO_7, WIFI_IOT_GPIO_DIR_OUT);//设置GPIO_8为输出模式

    /*****初始化人体红外，类似于按键，设置为下降沿触发中断*****/
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_IO_FUNC_GPIO_4_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_GPIO_DIR_IN);
    IoSetPull(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_IO_PULL_UP);

    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_FUNC_GPIO_10_I2C0_SDA);   // GPIO_10复用为I2C1_SDA
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_9, WIFI_IOT_IO_FUNC_GPIO_9_I2C0_SCL);   // GPIO_9复用为I2C1_SCL
    I2cInit(WIFI_IOT_I2C_IDX_0, 400000); /* baudrate: 400kbps */
    I2cSetBaudrate(WIFI_IOT_I2C_IDX_0, 400000);  
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_IO_FUNC_GPIO_0_I2C1_SDA);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_1, WIFI_IOT_IO_FUNC_GPIO_1_I2C1_SCL);
    I2cInit(WIFI_IOT_I2C_IDX_1, 400000);
    I2cSetBaudrate(WIFI_IOT_I2C_IDX_1, 400000);

    //设置GPIO_2的复用功能为普通GPIO    蜂鸣器
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_IO_FUNC_GPIO_2_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_2, WIFI_IOT_GPIO_DIR_OUT);
                                        
     //门舵机
    // IoSetFunc(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_IO_FUNC_GPIO_4_PWM1_OUT);//设置GPIO_8引脚复用功能为PWM
    // GpioSetDir(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_GPIO_DIR_OUT);//设置GPIO_8引脚为输出模式
    // PwmInit(WIFI_IOT_PWM_PORT_PWM1);//初始化PWM5端口    


    //水泵
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    GpioSetDir(WIFI_IOT_GPIO_IDX_8, WIFI_IOT_GPIO_DIR_OUT);
    //  IoSetPull(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_PULL_DOWN);

     //设置GPIO_11的复用功能为普通GPIO    充电检测
    // IoSetPull(WIFI_IOT_IO_NAME_GPIO_11, WIFI_IOT_IO_PULL_DOWN);
    // WifiIotGpioValue OutputVal = {0};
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
    I2cWrite(WIFI_IOT_I2C_IDX_0, (BH1750_Addr << 1) | 0x00, &bh1750_i2c_data);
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
    I2cWrite(WIFI_IOT_I2C_IDX_0, (BH1750_Addr << 1) | 0x00, &bh1750_i2c_data);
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
    I2cWrite(WIFI_IOT_I2C_IDX_0, (SHT30_Addr << 1) | 0x00, &sht30_i2c_data);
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
    I2cWrite(WIFI_IOT_I2C_IDX_0, (SHT30_Addr << 1) | 0x00, &sht30_i2c_data);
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
    Init_SHT30();
}

/***************************************************************
* 函数名称: E53_IA1_Read_Data
* 说    明: 测量光照强度、温度、湿度
* 参    数: 无
* 返 回 值: 无
***************************************************************/
void E53_IA1_Read_Data(E53_IA1_Data_TypeDef *ReadData)
{

    // unsigned int ret;
    // unsigned short adc;
    // ret = AdcRead(WIFI_IOT_ADC_CHANNEL_3, &adc, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff); //读取土壤湿度
    // if (ret != WIFI_IOT_SUCCESS)
    // {
    //     printf("ADC Read Fail\n");
    // }
    // // Flower_Data.Smo = (float)adc/1500*100;
//////////////////////////////////////////////////缺一个输出值

    //启动传感器采集数据
    Start_BH1750();
    usleep(180000);
    WifiIotI2cData bh1750_i2c_data = {0};
    uint8_t recv_data[2] = {0};
    bh1750_i2c_data.receiveBuf = recv_data;
    bh1750_i2c_data.receiveLen = 2;

    //读取传感器数据
    I2cRead(WIFI_IOT_I2C_IDX_0, (BH1750_Addr << 1) | 0x01, &bh1750_i2c_data);
    ReadData->Lux = (float)(((recv_data[0] << 8) + recv_data[1]) / 1.2);

    uint8_t data[3];
    uint16_t dat, tmp;
    uint8_t SHT3X_Data_Buffer[6];

    WifiIotI2cData sht30_i2c_data = {0};
    uint8_t send_data[2] = {0xE0, 0x00};
    sht30_i2c_data.sendBuf = send_data;
    sht30_i2c_data.sendLen = 2;
    sht30_i2c_data.receiveBuf = SHT3X_Data_Buffer;
    sht30_i2c_data.receiveLen = 6;
    I2cWriteread(WIFI_IOT_I2C_IDX_0, (SHT30_Addr << 1) | 0x00, &sht30_i2c_data);

    data[0] = SHT3X_Data_Buffer[0];
    data[1] = SHT3X_Data_Buffer[1];
    data[2] = SHT3X_Data_Buffer[2];

    tmp = SHT3x_CheckCrc(data, 2, data[2]);
    if (!tmp)
    {
        dat = ((uint16_t)data[0] << 8) | data[1];
        ReadData->Temperature = SHT3x_CalcTemperatureC(dat);
    }

    data[0] = SHT3X_Data_Buffer[3];
    data[1] = SHT3X_Data_Buffer[4];
    data[2] = SHT3X_Data_Buffer[5];

    tmp = SHT3x_CheckCrc(data, 2, data[2]);
    if (!tmp)
    {
        dat = ((uint16_t)data[0] << 8) | data[1];
        ReadData->Humidity = SHT3x_CalcRH(dat);
    }
}

//灯
void Light_StatusSet(E53_IA1_Status_ENUM status)
{
    if (status == ON)

        //设置GPIO_12输出高电平点亮灯
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_12, 1);
    if (status == OFF)

        //设置GPIO_12输出低电平关闭灯
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_12, 0);
}
//电机
void Motor_StatusSet(E53_IA1_Status_ENUM status)
{
    if (status == ON)
        //设置GPIO_3输出高电平打开电机
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_3, 1);
    if (status == OFF)
        //设置GPIO_3输出低电平关闭电机
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_3, 0);
}
//蜂鸣器
void BEEP_StatusSet(E53_IA1_Status_ENUM status)
{
    if (status == ON)
        //设置GPIO_2输出高电平打开beep
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 1);
    if (status == OFF)
        //设置GPIO_2输出低电平关闭beep
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 0);
}
void pump_StatusSet(E53_IA1_Status_ENUM status)
{
    if (status == ON)
        //设置GPIO_2输出高电平打开beep
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 1);
    if (status == OFF)
        //设置GPIO_2输出低电平关闭beep
        GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);
}


// static void E53_IS1_IO_Init(void)
// {
//     /*****初始化人体红外，类似于按键，设置为下降沿触发中断*****/
//     IoSetFunc(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_IO_FUNC_GPIO_4_GPIO);
//     GpioSetDir(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_GPIO_DIR_IN);
//     IoSetPull(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_IO_PULL_UP);
//  }

// void E53_IS1_Init(void)
// {
//     E53_IS1_IO_Init();

// }

//人体感应读取高低电平
void E53_IS1_Read_Data(E53_IS1_CallbackFunc func)
{
	GpioRegisterIsrFunc(WIFI_IOT_IO_NAME_GPIO_4, WIFI_IOT_INT_TYPE_EDGE, WIFI_IOT_GPIO_EDGE_RISE_LEVEL_HIGH,func, NULL);
}




//土壤湿度ADC
float Soil_moisture(void)
{
    unsigned int ret4;
    unsigned short data4;

    ret4 = AdcRead(WIFI_IOT_ADC_CHANNEL_3, &data4, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    if (ret4 != WIFI_IOT_SUCCESS)
    {
        printf("ADC Read Fail\n");
    }
    return (float)data4/1500*100;
}


//电池电量电压
float GetVoltage2(void)
{
    unsigned int ret3;
    unsigned short data3;

    ret3 = AdcRead(WIFI_IOT_ADC_CHANNEL_5, &data3, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    if (ret3 != WIFI_IOT_SUCCESS)
    {
        printf("ADC Read Fail\n");
    }
    // return (float)data * 1.8 * 4 / 4096.0;
    return (float)data3  ;

}
//电池电量ADC
float BGET_at_Value(void)
{
    unsigned int ret2;
    unsigned short data2;

    ret2 = AdcRead(WIFI_IOT_ADC_CHANNEL_5, &data2, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    if (ret2 != WIFI_IOT_SUCCESS)
    {
        printf("ADC Read Fail\n");
    }
    return (float)data2;

}



//烟感ADC/////////////////////////////////////////////////////////////////
static float GetVoltage(void)
{
    unsigned int ret;
    unsigned short data;

    ret = AdcRead(WIFI_IOT_ADC_CHANNEL_6, &data, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    if (ret != WIFI_IOT_SUCCESS)
    {
        printf("ADC Read Fail\n");
    }
    return (float)data * 1.8 * 4 / 4096.0;
}
float Get_MQ2_PPM(void)
{
    float voltage, RS, ppm;

    voltage = GetVoltage();
    RS = (5 - voltage) / voltage * RL;    //计算RS
    ppm = 613.9f * pow(RS / R0, -2.074f); //计算ppm
    return ppm;
}

void MQ2_PPM_Calibration(void)
{
    float voltage = GetVoltage();
    float RS = (5 - voltage) / voltage * RL;
    R0 = RS / pow(CAL_PPM / 613.9f, 1 / -2.074f);
}