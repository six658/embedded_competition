/*
 * mpu6050_yaw.c
 * MPU6050 偏航角(Yaw)专用驱动
 * 功能：初始化传感器、读取陀螺仪数据、计算偏航角
 * 使用卡尔曼滤波器优化Yaw角计算
 */

#include <math.h>
#include "mpu6050.h"

// 弧度到角度转换系数
#define RAD_TO_DEG 57.295779513082320876798154814105

#define   CONFIG_I2C_MASTER_BUS_ID      1

// MPU6050寄存器定义
#define WHO_AM_I_REG       0x75    // 设备ID寄存器
#define PWR_MGMT_1_REG     0x6B    // 电源管理寄存器
#define SMPLRT_DIV_REG     0x19    // 采样率分频寄存器
#define GYRO_CONFIG_REG    0x1B    // 陀螺仪配置寄存器
#define GYRO_ZOUT_H_REG    0x47    // 陀螺仪Z轴高字节寄存器 (注意地址变化)

// MPU6050配置参数
#define MPU6050_ADDR       0x68    // I2C设备地址(7位格式)
#define i2c_timeout        100     // I2C通信超时时间(ms)

extern uint64_t timer;  // 外部定义的计时器变量，用于计算时间间隔

// 陀螺仪Z轴零偏校准值
static float Gyro_Z_Offset = 0.0f;

static float yaw = 0.0f;

// Yaw角卡尔曼滤波器
Kalman_t KalmanZ = {
    .Q_angle = 0.01f,     // 过程噪声协方差(角度)
    .Q_bias = 0.003f,      // 过程噪声协方差(零偏)
    .R_measure = 0.1f      // 测量噪声协方差(较大的测量噪声)
};

//data结构体
 i2c_data_t data = {
        .send_buf=0,
        .send_len=0,
        .receive_buf = NULL,
        .receive_len = 0

    };

/**
  * @brief  初始化MPU6050传感器（Yaw专用）
  * @param  I2Cx: I2C外设句柄指针
  * @retval 状态值: 0=成功, 1=失败
  */
errcode_t MPU6050_Yaw_Init(void) {
    uapi_systick_init();
    errcode_t ret;
    uint8_t reg_data[2];  // [寄存器地址, 寄存器值]
    
    // 1. 唤醒MPU6050（清除PWR_MGMT_1的睡眠位）
    reg_data[0] = PWR_MGMT_1_REG;
    reg_data[1] = 0x00;  // 清除睡眠位，唤醒设备
    
    data.send_buf=reg_data;
    data.send_len=2;

    ret = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, MPU6050_ADDR, &data);
    if (ret != ERRCODE_SUCC) {
        printf("1Failed to wake up MPU6050: %X\n", ret);
        return ret;
    }
    
    // 2. 设置采样率分频器：1KHz/(1+7)=125Hz
    reg_data[0] = SMPLRT_DIV_REG;
    reg_data[1] = 0x07;
    
    ret = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, MPU6050_ADDR, &data);
    if (ret != ERRCODE_SUCC) {
        printf("2Failed to set sample rate: %X\n", ret);
        return ret;
    }
    
    // 3. 配置陀螺仪量程：±250°/s(0x00)
    reg_data[0] = GYRO_CONFIG_REG;
    reg_data[1] = 0x00;
    
    ret = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, MPU6050_ADDR, &data);
    if (ret != ERRCODE_SUCC) {
        printf("3Failed to configure gyroscope: %X\n", ret);
        return ret;
    }
    return ERRCODE_SUCC;  // 初始化成功
}

/**
  * @brief  读取陀螺仪Z轴数据
  * @param  I2Cx: I2C外设句柄指针
  * @param  DataStruct: 数据存储结构体指针
  */

void MPU6050_Read_Gyro_Z(MPU6050_Yaw_t *DataStruct) {
    uint8_t reg_addr = GYRO_ZOUT_H_REG;  // 寄存器地址
    uint8_t rec_data[2];                  // 存储读取的2字节数据
    
    data.send_buf=&reg_addr;
    data.send_len=1;
    data.receive_buf=rec_data;
    data.receive_len=2;


    // 执行写-读操作（先发送寄存器地址，再读取数据）
    errcode_t ret = uapi_i2c_master_writeread(CONFIG_I2C_MASTER_BUS_ID,MPU6050_ADDR,&data);
    
    if (ret != ERRCODE_SUCC) {
        printf("Failed to read gyro Z data: %X\n", ret);
        return ;
    }
    
    // 组合高/低字节并转换为有符号16位整型
    DataStruct->Gyro_Z_RAW = (int16_t)(rec_data[0] << 8 | rec_data[1]);
    
    // 转换为°/s单位: ±250°/s量程对应131 LSB/(°/s)
    // 并减去校准的零偏值
    DataStruct->Gz = DataStruct->Gyro_Z_RAW / 131.0f - Gyro_Z_Offset;
    
}

/**
  * @brief  更新Yaw角计算
  * @param  DataStruct: 数据存储结构体指针
  */


void MPU6050_Update_Yaw(MPU6050_Yaw_t *DataStruct) {
    // 1. 计算时间间隔（秒）
    //uint64_t current_time = uapi_systick_get_ms();  // 获取当前时间（秒）
    double dt = (double)(uapi_systick_get_ms() - timer)/1000.0 ;
    timer = uapi_systick_get_ms();  // 更新计时器
    
    /* 2. 偏航角(Z轴)处理 */
    
    // 陀螺仪积分计算原始Yaw角
    yaw += DataStruct->Gz * dt;
    
    // 使用卡尔曼滤波优化Yaw角
    DataStruct->KalmanYaw = Kalman_getAngle(&KalmanZ, yaw, DataStruct->Gz, dt);
    
    // 同时保存原始积分值
    DataStruct->RawYaw = yaw;
}

/**
  * @brief  卡尔曼滤波器计算（Yaw专用）
  * @param  Kalman: 卡尔曼滤波器结构体指针
  * @param  newAngle: 新测量角度(°)
  * @param  newRate: 新测量角速度(°/s)
  * @param  dt: 时间间隔(秒)
  * @retval 滤波后的角度值(°)
  */
double Kalman_getAngle(Kalman_t *Kalman, double newAngle, double newRate, double dt)
{
    // 预测阶段：更新角度估计
    double rate = newRate - Kalman->bias;  // 去除零偏的角速度
    Kalman->angle += dt * rate;           // 角度积分

    // 更新协方差矩阵
    Kalman->P[0][0] += dt * (dt * Kalman->P[1][1] - Kalman->P[0][1] - Kalman->P[1][0] + Kalman->Q_angle);
    Kalman->P[0][1] -= dt * Kalman->P[1][1];
    Kalman->P[1][0] -= dt * Kalman->P[1][1];
    Kalman->P[1][1] += Kalman->Q_bias * dt;

    // 计算卡尔曼增益
    double S = Kalman->P[0][0] + Kalman->R_measure;  // 创新协方差
    double K[2];  // 卡尔曼增益向量
    K[0] = Kalman->P[0][0] / S;
    K[1] = Kalman->P[1][0] / S;

    // 更新状态估计
    double y = newAngle - Kalman->angle;  // 角度残差
    Kalman->angle += K[0] * y;   // 更新角度估计
    Kalman->bias += K[1] * y;    // 更新零偏估计

    // 更新协方差矩阵
    double P00_temp = Kalman->P[0][0];
    double P01_temp = Kalman->P[0][1];
    Kalman->P[0][0] -= K[0] * P00_temp;
    Kalman->P[0][1] -= K[0] * P01_temp;
    Kalman->P[1][0] -= K[1] * P00_temp;
    Kalman->P[1][1] -= K[1] * P01_temp;

    return Kalman->angle;  // 返回最优估计角度
}

/**
  * @brief  计算陀螺仪Z轴零偏(校准)
  * @param  I2Cx: I2C外设句柄指针
  * @param  DataStruct: 数据存储结构体指针
  * @param  samples: 采样次数
  */

void MPU6050_Calibrate_Gyro_Z(MPU6050_Yaw_t *DataStruct, uint16_t samples) 
{
    float sum_z = 0.0f;
    
    // 采集指定次数的陀螺仪Z轴数据
    for (uint16_t i = 0; i < samples; i++) {
        // 读取陀螺仪Z轴数据
        MPU6050_Read_Gyro_Z(DataStruct);
        
        // 累加Z轴角速度值
        sum_z += DataStruct->Gz;
        
        // 采样间隔5ms
        osal_msleep(5);  // Hispark平台的毫秒延时函数
    }
    
    // 计算平均值作为零偏校准值
    Gyro_Z_Offset = sum_z / samples;
}

/**
  * @brief  重置Yaw角数据
  * @param  DataStruct: 数据存储结构体指针
  */
void MPU6050_Reset_Yaw(MPU6050_Yaw_t *DataStruct)
{
    // 重置陀螺仪Z轴数据
    DataStruct->Gyro_Z_RAW = 0;
    DataStruct->Gz = 0.0f;
    
    // 重置Yaw角
    DataStruct->KalmanYaw = 0.0f;
    DataStruct->RawYaw = 0.0f;
    
    // 重置卡尔曼滤波器
    KalmanZ.angle = 0.0f;
    KalmanZ.bias = 0.0f;
    KalmanZ.P[0][0] = 1.0f;
    KalmanZ.P[0][1] = 0.0f;
    KalmanZ.P[1][0] = 0.0f;
    KalmanZ.P[1][1] = 1.0f;
    yaw = 0.0f;
}