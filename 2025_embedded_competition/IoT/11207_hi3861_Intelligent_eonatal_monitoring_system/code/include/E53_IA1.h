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
#ifndef __E53_IA1_H__
#define __E53_IA1_H__

typedef enum
{
	OFF = 0,
	ON
} E53_IA1_Status_ENUM;

/* E53_IA1传感器数据类型定义 ------------------------------------------------------------*/
typedef struct
{
    float    Lux;               //光照强度
    float    Humidity;          //湿度
    float    Temperature;       //温度
    short    Accel[3];          // 加速度数据
} E53_IA1_Data_TypeDef;

extern E53_IA1_Data_TypeDef E53_IA1_Data;

// 原有传感器地址
#define SHT30_Addr 0x44
#define BH1750_Addr 0x23

// 新增MPU6050相关定义
#define MPU6050_GYRO_OUT            0x43
#define MPU6050_ACC_OUT             0x3B
#define MPU6050_SLAVE_ADDRESS       0x68
#define MPU6050_ADDRESS_AD0_LOW     0x68
#define MPU6050_RA_CONFIG           0x1A
#define MPU6050_RA_ACCEL_CONFIG     0x1C
#define MPU6050_RA_FF_THR           0x1D
#define MPU6050_RA_FF_DUR           0x1E
#define MPU6050_RA_MOT_THR          0x1F
#define MPU6050_RA_MOT_DUR          0x20
#define MPU6050_RA_ZRMOT_THR        0x21
#define MPU6050_RA_ZRMOT_DUR        0x22
#define MPU6050_RA_FIFO_EN          0x23
#define MPU6050_RA_INT_PIN_CFG      0x37
#define MPU6050_RA_INT_ENABLE       0x38
#define MPU6050_RA_TEMP_OUT_H       0x41
#define MPU6050_RA_USER_CTRL        0x6A
#define MPU6050_RA_PWR_MGMT_1       0x6B
#define MPU6050_RA_WHO_AM_I         0x75

void E53_IA1_Init(void);
void E53_IA1_Read_Data(void);
void Light_StatusSet(E53_IA1_Status_ENUM status);
void Motor_StatusSet(E53_IA1_Status_ENUM status);

// SHT30和BH1750相关函数声明
void SHT30_Start_Measure(void);
void SHT30_read_result(void);
void Convert_BH1750(void);
void Init_BH1750(void);
void SHT30_reset(void);
void Init_SHT30(void);

// MPU6050相关函数
void MPU6050_Init(void);
void MPU6050ReadAcc(short *accData);
void MPU6050ReadGyro(short *gyroData);
void MPU6050ReadTemp(short *tempData);
void MPU6050_ReturnTemp(short *Temperature);
uint8_t MPU6050ReadID(void);
void MPU6050_WriteReg(uint8_t reg_add, uint8_t reg_dat);
void MPU6050_ReadData(uint8_t reg_add, unsigned char *Read, uint8_t num);

// 睡觉状态LED控制
void Cover_LED_StatusSet(E53_IA1_Status_ENUM status);

#endif /* __E53_IA1_H__ */

