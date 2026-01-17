#ifndef __MPU6050_H__
#define __MPU6050_H__

#define	MPU6050_SMPLRT_DIV		0x19
#define	MPU6050_CONFIG			0x1A
#define	MPU6050_GYRO_CONFIG		0x1B
#define	MPU6050_ACCEL_CONFIG	0x1C

#define	MPU6050_ACCEL_XOUT_H	0x3B
#define	MPU6050_ACCEL_XOUT_L	0x3C
#define	MPU6050_ACCEL_YOUT_H	0x3D
#define	MPU6050_ACCEL_YOUT_L	0x3E
#define	MPU6050_ACCEL_ZOUT_H	0x3F
#define	MPU6050_ACCEL_ZOUT_L	0x40
#define	MPU6050_TEMP_OUT_H		0x41
#define	MPU6050_TEMP_OUT_L		0x42
#define	MPU6050_GYRO_XOUT_H		0x43
#define	MPU6050_GYRO_XOUT_L		0x44
#define	MPU6050_GYRO_YOUT_H		0x45
#define	MPU6050_GYRO_YOUT_L		0x46
#define	MPU6050_GYRO_ZOUT_H		0x47
#define	MPU6050_GYRO_ZOUT_L		0x48

#define	MPU6050_PWR_MGMT_1		0x6B
#define	MPU6050_PWR_MGMT_2		0x6C
#define	MPU6050_WHO_AM_I		0x75
// ***********************************************
#define MPU6050_ADDRESS_AD0_LOW     0x68  // address pin low (GND), default for InvenSense evaluation board
#define MPU6050_RA_CONFIG           0x1A
#define MPU6050_RA_ACCEL_CONFIG     0x1C
#define MPU6050_RA_FF_THR           0x1D
#define MPU6050_RA_FF_DUR           0x1E
#define MPU6050_RA_MOT_THR          0x1F  // 运动检测阀值设置寄存器
#define MPU6050_RA_MOT_DUR          0x20  // 运动检测时间阀值
#define MPU6050_RA_ZRMOT_THR        0x21
#define MPU6050_RA_ZRMOT_DUR        0x22
#define MPU6050_RA_FIFO_EN          0x23
#define MPU6050_RA_INT_PIN_CFG      0x37   // 中断/旁路设置寄存器
#define MPU6050_RA_INT_ENABLE       0x38   // 中断使能寄存器
#define MPU6050_RA_TEMP_OUT_H       0x41
#define MPU6050_RA_USER_CTRL        0x6A
#define MPU6050_RA_PWR_MGMT_1       0x6B
#define MPU6050_RA_WHO_AM_I         0x75


// #define MPU6050_ADDRESS		    0xD0		//MPU6050的I2C从机地址
#define MPU6050_ADDRESS         0x68  // MPU6050器件读地址
#define CONFIG_I2C_MASTER_BUS_ID 1

#define I2C_MASTER_ADDR                   0x0
#define I2C_SLAVE_ADDR                    MPU6050_ADDRESS
#define I2C_SET_BAUDRATE                  400000 // I2C 波特率
#define I2C_TASK_DURATION_MS              10
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#if defined(CONFIG_I2C_SUPPORT_INT) && (CONFIG_I2C_SUPPORT_INT == 1)
#define I2C_INT_TRANSFER_DELAY_MS         800
#endif

#define BUTTON_GPIO 13 // 按键
//卡尔曼滤波算法结构体
#include <math.h>  
#include "cmsis_os2.h"
typedef struct {  
    float Q; // Process noise covariance
    float R; // Measurement noise covariance
    float P; // Error covariance estimate
    float K; // Kalman gain
    float X; // State estimate
} kalman_filter_t;


// 用于存储角度的结构体
typedef struct {
    float pitch; // 绕X轴旋转的角度
    float roll;  // 绕Y轴旋转的角度
    float yaw;   // 绕Z轴旋转的角度
} angle_t;



typedef struct
{
    float acc_x, acc_y, acc_z;
    float gyro_x, gyro_y, gyro_z;
    char yaw[20];
} SensorData;

// Function prototypes
void MPU6050_Init(void);

int Gesture_Recognition(void);

void MPU6050_GetData(SensorData *data);

void MPU6050_WriteReg(uint8_t RegAddress, uint8_t Data);

uint8_t MPU6050_ReadReg(uint8_t RegAddress);

void kalman_filter_init(kalman_filter_t *kf, float q, float r, float x_init, float p_init);

float kalman_filter_update(kalman_filter_t *kf, float measurement);

void app_i2c_init_pin(void);
// Example data points representing standard gestures (simplified for demonstration)

#define NUM_FEATURES 6             // Number of features (3 Acc + 3 Gyro)
#define NUM_SAMPLES_PER_GESTURE 40 // Number of samples to average for each gesture
#define THRESHOLD 150              // Threshold to determine if the gesture matches

#endif