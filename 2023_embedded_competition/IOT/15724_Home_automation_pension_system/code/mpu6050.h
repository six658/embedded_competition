#ifndef __MPU6050_H_
#define __MPU6050_H_

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_i2c.h"
#include "wifiiot_i2c_ex.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"

typedef struct
{
    short   Temperature;     //温度
    short   Accel[3];
} E53_SC2_Data_TypeDef;
extern E53_SC2_Data_TypeDef E53_SC2_Data;

#define MPU6050_GYRO_OUT            0x43  //MPU6050陀螺仪数据寄存器地址
#define MPU6050_ACC_OUT             0x3B  //MPU6050加速度数据寄存器地址
#define MPU6050_SLAVE_ADDRESS       0x68  //MPU6050器件读地址
#define MPU6050_ADDRESS_AD0_LOW     0x68 // address pin low (GND), default for InvenSense evaluation board
#define MPU6050_RA_CONFIG           0x1A
#define MPU_GYRO_CFG_REG			0x1B			//	陀螺仪配置寄存器
#define MPU6050_RA_ACCEL_CONFIG     0x1C
#define MPU6050_RA_FF_THR           0x1D
#define MPU6050_RA_FF_DUR           0x1E
#define MPU6050_RA_MOT_THR          0x1F  //运动检测阀值设置寄存器
#define MPU_SAMPLE_RATE_REG			0x19			//	采样频率分频器
#define MPU6050_RA_MOT_DUR          0x20  //运动检测时间阀值
#define MPU6050_RA_ZRMOT_THR        0x21
#define MPU6050_RA_ZRMOT_DUR        0x22
#define MPU6050_RA_FIFO_EN          0x23
#define MPU6050_RA_INT_PIN_CFG      0x37   //中断/旁路设置寄存器
#define MPU6050_RA_INT_ENABLE       0x38   //中断使能寄存器
#define MPU6050_RA_TEMP_OUT_H       0x41
#define MPU6050_RA_USER_CTRL        0x6A
#define MPU6050_RA_PWR_MGMT_1       0x6B
#define MPU_PWR_MGMT2_REG			0x6C			//	电源管理寄存器2 
#define MPU6050_RA_WHO_AM_I         0x75

void MPU6050_WriteReg(uint8_t reg_add,uint8_t reg_dat);
void I2C_MPU6050_WriteData( uint8_t Reg, uint8_t Value);
uint8_t MPU6050_Init(void);
void MPU6050ReadAcc(short *accData);
void MPU6050_ReturnTemp(short*Temperature);
uint8_t E53_SC2_Read_Data(void);
uint8_t MPU6050ReadID(void);
void MPU6050_ReadData(uint8_t reg_add,unsigned char *Read,uint8_t num);
uint8_t I2C_MPU6050_ReadBuffer(uint8_t Reg, uint8_t *pBuffer, uint16_t Length);
void Motion_Interrupt(void);

#endif