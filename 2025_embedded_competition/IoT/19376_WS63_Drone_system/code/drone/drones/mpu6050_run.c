#include "pinctrl.h"
#include "soc_osal.h"
#include "common_def.h"
#include "i2c.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "user_drone.h"
#include "mpu6050.h"
#include "stdio.h"
#include "math.h"  // 添加数学库用于校准计算
#include "timer.h"
#include "systick.h"
#include "tcxo.h"

#define MPU6050_TASK_STACK_SIZE      0x1000
#define MPU6050_TASK_PRIO           (osPriority_t)(17)
#define I2C_MASTER_ADDR          0x0
#define I2C_SET_BAUDRATE         400000
#define I2C_MASTER_PIN_MODE      2
#define MPU6050_SAMPLE_RATE_MS   20
#define MPU6050_TASK_DURATION_MS     500
#define MPU6050_CALIBRATION_SAMPLES 500   // 增加校准采样次数
#define I2C_SCL_MASTER_PIN       16      
#define I2C_SDA_MASTER_PIN       15   
#define I2C_BUS_ID               1 
#define MPU6050_GYRO_FS_250 0x00  // 通常对应寄存器值0x00
#define MPU6050_ACCEL_FS_2  0x00  // 通常对应寄存器值0x00



// 全局变量
SensorData gyro = {0}, accel = {0};
char buff[60];
short temp = 0;
float accel_g[3];
// 校准参数
short gyro_bias[3] = {0};
short accel_bias[3] = {0};

/* 改进的滑动平均滤波 */
#define FILTER_SAMPLES 10  // 增加滤波窗口
short gyro_buffer[3][FILTER_SAMPLES] = {0};
short accel_buffer[3][FILTER_SAMPLES] = {0};

void filter_data(SensorData *data, short buffer[3][FILTER_SAMPLES]) {
    for(int i=0; i<3; i++) {
        // 更新缓冲区
        for(int j=FILTER_SAMPLES-1; j>0; j--) {
            buffer[i][j] = buffer[i][j-1];
        }
        buffer[i][0] = data->raw[i];
        
        // 计算加权平均值（最近数据权重更高）
        long sum = 0;
        for(int j=0; j<FILTER_SAMPLES; j++) {
            sum += buffer[i][j] * (j + 1);  // 线性加权
        }
        data->filtered[i] = sum / ((FILTER_SAMPLES * (FILTER_SAMPLES + 1)) / 2);
    }
}

/* 校准陀螺仪零偏 */
void calibrate_gyro(void) {
    int32_t sum[3] = {0};
    
    osal_printk("Starting gyroscope calibration, please keep device still...\n");
    for(int i=0; i<MPU6050_CALIBRATION_SAMPLES; i++) {
        MPU_Get_Gyroscope(I2C_BUS_ID, &gyro.raw[0], &gyro.raw[1], &gyro.raw[2]);
        sum[0] += gyro.raw[0];
        sum[1] += gyro.raw[1];
        sum[2] += gyro.raw[2];
        osal_msleep(10);
    }
    
    gyro_bias[0] = sum[0] / MPU6050_CALIBRATION_SAMPLES;
    gyro_bias[1] = sum[1] / MPU6050_CALIBRATION_SAMPLES;
    gyro_bias[2] = sum[2] / MPU6050_CALIBRATION_SAMPLES;
    
    sprintf(buff, "Gyroscope bias calibration values: X=%d, Y=%d, Z=%d\n", 
            gyro_bias[0], gyro_bias[1], gyro_bias[2]);
    osal_printk(buff);
}

/* 校准加速度计（需水平放置） */
void calibrate_accel(void) {
    int32_t sum[3] = {0};
    
    osal_printk("Starting accelerometer calibration, please keep device level...\n");
    for(int i=0; i<MPU6050_CALIBRATION_SAMPLES; i++) {
        MPU_Get_Accelerometer(I2C_BUS_ID, &accel.raw[0], &accel.raw[1], &accel.raw[2]);
        sum[0] += accel.raw[0];
        sum[1] += accel.raw[1];
        sum[2] += accel.raw[2] - 16384;  // 减去1g重力
        osal_msleep(1);
    }
    
    accel_bias[0] = sum[0] / MPU6050_CALIBRATION_SAMPLES;
    accel_bias[1] = sum[1] / MPU6050_CALIBRATION_SAMPLES;
    accel_bias[2] = sum[2] / MPU6050_CALIBRATION_SAMPLES;
    
    sprintf(buff, "Accelerometer bias calibration values: X=%d, Y=%d, Z=%d\n", 
            accel_bias[0], accel_bias[1], accel_bias[2]);
    osal_printk(buff);
}

/* 硬件初始化 */
void app_i2c_init_pin(void) {
    uapi_pin_set_mode(I2C_SCL_MASTER_PIN, I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(I2C_SDA_MASTER_PIN, I2C_MASTER_PIN_MODE);       
    uapi_pin_set_pull(I2C_SCL_MASTER_PIN, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(I2C_SDA_MASTER_PIN, PIN_PULL_TYPE_UP);
}



#define Kp      10.0f                        // proportional gain governs rate of convergence to accelerometer/magnetometer
#define Ki      0.004f                       // integral gain governs rate of convergence of gyroscope biases
//#define halfT   0.0005f                   // half the sample period,sapmple freq=1000Hz
 
static float q0 = 1, q1 = 0, q2 = 0, q3 = 0;    // quaternion elements representing the estimated orientation
static float exInt = 0, eyInt = 0, ezInt = 0;    // scaled integral error
 
static float yaw = 0;
float pitch = 0;
float roll = 0;
 
static uint64_t last_timestamp = 0;

void IMU_Update(float gx, float gy, float gz, float ax, float ay, float az)
{
    float norm;
    float vx, vy, vz;
    float ex, ey, ez;
    float temp0, temp1, temp2, temp3; 

    uint64_t current_time = uapi_tcxo_get_ms();
    //sprintf(buff,"dt = %6.3f\r\n",(float)current_time - last_timestamp);
    float sub = (float)(current_time - last_timestamp)/1000;
   // osal_printk(buff);
    float dt = (last_timestamp > 0) ? 
              sub : 0.001f;
    float halfT = dt * 0.5f;
    last_timestamp = current_time;

    

    float q0q0 = q0 * q0;
    float q0q1 = q0 * q1;
    float q0q2 = q0 * q2;
    //float q0q3 = q0 * q3;
    float q1q1 = q1 * q1;
    //float q1q2 = q1 * q2;
    float q1q3 = q1 * q3;
    float q2q2 = q2 * q2;
    float q2q3 = q2 * q3;
    float q3q3 = q3 * q3;
 
    if (ax * ay * az == 0)
    {
        return;
    }
 
    norm = sqrt(ax * ax + ay * ay + az * az);       //
    ax = ax / norm;
    ay = ay / norm;
    az = az / norm;
 
    // estimated direction of gravity and flux (v and w)
    vx = 2 * (q1q3 - q0q2);
    vy = 2 * (q0q1 + q2q3);
    vz = q0q0 - q1q1 - q2q2 + q3q3 ;
 
    // error is sum of cross product between reference direction of fields and direction measured by sensors
    ex = (ay * vz - az * vy) ;
    ey = (az * vx - ax * vz) ;
    ez = (ax * vy - ay * vx) ;
 
    exInt = exInt + ex * Ki;
    eyInt = eyInt + ey * Ki;
    ezInt = ezInt + ez * Ki;
 
    // adjusted gyroscope measurements
    gx = gx + Kp * ex + exInt;
    gy = gy + Kp * ey + eyInt;
    gz = gz + Kp * ez + ezInt;
 
    // integrate quaternion rate and normalise
    temp0 = q0;
    temp1 = q1;
    temp2 = q2;
    temp3 = q3;
    q0 += (-temp1 * gx - temp2 * gy - temp3 * gz) * halfT;
    q1 += (temp0 * gx + temp2 * gz - temp3 * gy) * halfT;
    q2 += (temp0 * gy - temp1 * gz + temp3 * gx) * halfT;
    q3 += (temp0 * gz + temp1 * gy - temp2 * gx) * halfT;
 
    // normalise quaternion
    norm = sqrt(q0 * q0 + q1 * q1 + q2 * q2 + q3 * q3);
    q0 = q0 / norm;
    q1 = q1 / norm;
    q2 = q2 / norm;
    q3 = q3 / norm;
 
    yaw = atan2(2 * q1 * q2 + 2 * q0 * q3, -2 * q2 * q2 - 2 * q3 * q3 + 1) * 57.3; // unit:degree
    pitch = asin(-2 * q1 * q3 + 2 * q0 * q2) * 57.3; // unit:degree
    roll = atan2(2 * q2 * q3 + 2 * q0 * q1, -2 * q1 * q1 - 2 * q2 * q2 + 1) * 57.3; // unit:degree
}

/* 主任务线程 */
void *mpu6050_task(const char *arg) {
    unused(arg);
    uint32_t baudrate = I2C_SET_BAUDRATE;
    uint8_t hscode = I2C_MASTER_ADDR;
    uapi_tcxo_init();
    /* 初始化I2C总线 */
    app_i2c_init_pin();
    uapi_i2c_master_init(I2C_BUS_ID, baudrate, hscode);
    
    /* 初始化MPU6050 */
    if(MPU_Init(I2C_BUS_ID) == 0) {
        osal_printk("MPU6050 initialization successful!\n");
        
        // 设置传感器量程(关键!)
        MPU_Set_Gyro_Fsr(I2C_BUS_ID,MPU6050_GYRO_FS_250);   // ±250°/s
        MPU_Set_Accel_Fsr(I2C_BUS_ID,MPU6050_ACCEL_FS_2);   // ±2g
        
        // 执行校准
        
        calibrate_accel();
        calibrate_gyro();
    } else {
        osal_printk("MPU6050 initialization failed!\n");
    }
    const uint64_t SAMPLE_INTERVAL = 1000; // 1000us = 1ms

    /* 主循环 */
    while(1) {

               // 读取原始数据并去除零偏
        MPU_Get_Gyroscope(I2C_BUS_ID, &gyro.raw[0], &gyro.raw[1], &gyro.raw[2]);
        MPU_Get_Accelerometer(I2C_BUS_ID, &accel.raw[0], &accel.raw[1], &accel.raw[2]);
        
        // 应用校准
        for(int i=0; i<3; i++) {
            gyro.raw[i] -= gyro_bias[i];
            accel.raw[i] -= accel_bias[i];
        }
        
        // 数据滤波
        filter_data(&gyro, gyro_buffer);
        filter_data(&accel, accel_buffer);
        
        // 转换为物理单位
        accel_g[0] = accel.filtered[0] / 16384.0f;
        accel_g[1] = accel.filtered[1] / 16384.0f; 
        accel_g[2] = accel.filtered[2] / 16384.0f; 
            
        
        
        float gyro_dps[3] = {
            gyro.filtered[0] / 131.0f,
            gyro.filtered[1] / 131.0f,
            gyro.filtered[2] / 131.0f
        };
        
        IMU_Update(gyro_dps[0], gyro_dps[1], gyro_dps[2], accel_g[0], accel_g[1], accel_g[2]);
        /*
        sprintf(buff, "yaw = %6.3f|pitch = %6.3f|roll = %6.3f|\n", yaw,pitch,roll);
        osal_printk(buff);

        // 获取温度
        temp = MPU_Get_Temperature(I2C_BUS_ID);
        */
        /*
        sprintf(buff, "Accel: X=%6.3fg, Y=%6.3fg, Z=%6.3fg", 
                accel_g[0], accel_g[1], accel_g[2]);
        osal_printk(buff);
        
        sprintf(buff, "Gyro: X=%7.2f°/s, Y=%7.2f°/s, Z=%7.2f°/s | ",
                gyro_dps[0], gyro_dps[1], gyro_dps[2]);
        osal_printk(buff);
        
        sprintf(buff, "Temp: %4.2fC\n", temp/340.0f + 36.53f);
        osal_printk(buff);
        */
        osal_msleep(1);
    }
    return NULL;
}

