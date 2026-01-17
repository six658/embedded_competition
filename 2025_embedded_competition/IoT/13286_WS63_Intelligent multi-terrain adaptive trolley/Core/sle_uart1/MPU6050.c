#include "pinctrl.h"
#include "i2c.h"
#include "MPU6050.h"
#include "soc_osal.h"
#include "app_init.h"
#include <stdint.h>
#include "gpio.h"
#include <stdio.h>
#include <stdlib.h> // 包含stdlib.h以使用malloc和free
#include "uart.h"


angle_t current_angle = {0.0f, 0.0f, 0.0f}; // 初始化角度为零
errcode_t ret;
uint32_t baudrate = I2C_SET_BAUDRATE;
uint8_t hscode = I2C_MASTER_ADDR;

int16_t AccX, AccY, AccZ, GyroX, GyroY, GyroZ;

void calculate_accel_angle(int16_t AccX, int16_t AccY, int16_t AccZ)
{
    // 计算角度
    current_angle.roll = atan2(AccX, sqrt(AccY * AccY + AccZ * AccZ)) * 180.0f / M_PI;
    current_angle.pitch = atan2(-AccY, AccZ) * 180.0f / M_PI;
}

// 从陀螺仪数据更新角度
void update_gyro_angle(float GyroX, float GyroY, float GyroZ, float dt)
{

    // 积分得到角度
    current_angle.pitch += GyroX * dt*100;
    current_angle.roll += GyroY * dt*100;
    current_angle.yaw += GyroZ * dt*100;
}

// 卡尔曼滤波
void kalman_filter_init(kalman_filter_t *kf, float q, float r, float x_init, float p_init)
{
    kf->Q = q;
    kf->R = r;
    kf->P = p_init;
    kf->K = 0;
    kf->X = x_init;
}

float kalman_filter_update(kalman_filter_t *kf, float measurement)
{
    float innovation = measurement - kf->X;
    kf->K = kf->P / (kf->P + kf->R);
    kf->X += kf->K * innovation;
    kf->P = (1 - kf->K) * kf->P + kf->Q;
    return kf->X;
}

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

void MPU6050_Init(void)
{
    /*MPU6050寄存器初始化，需要对照MPU6050手册的寄存器描述配置，此处仅配置了部分重要的寄存器*/
    MPU6050_WriteReg(MPU6050_RA_PWR_MGMT_1, 0X80); // 复位MPU6050
    osal_udelay(20000);
    MPU6050_WriteReg(MPU6050_RA_PWR_MGMT_1, 0X00);  // 唤醒MPU6050
    MPU6050_WriteReg(MPU6050_RA_INT_ENABLE, 0X00);  // 关闭所有中断
    MPU6050_WriteReg(MPU6050_RA_USER_CTRL, 0X00);   // I2C主模式关闭
    MPU6050_WriteReg(MPU6050_RA_FIFO_EN, 0X00);     // 关闭FIFO
    MPU6050_WriteReg(MPU6050_RA_INT_PIN_CFG, 0X80); // 中断的逻辑电平模式,设置为0，中断信号为高电；设置为1，中断信号为低电平时。
    // MotionInterrupt();                              // 运动中断
    MPU6050_WriteReg(MPU6050_RA_CONFIG, 0x04);       // 配置外部引脚采样和DLPF数字低通滤波器
    MPU6050_WriteReg(MPU6050_RA_ACCEL_CONFIG, 0x1C); // 加速度传感器量程和高通滤波器配置
    MPU6050_WriteReg(MPU6050_RA_INT_PIN_CFG, 0X1C);  // INT引脚低电平平时
    MPU6050_WriteReg(MPU6050_RA_INT_ENABLE, 0x40);   // 中断使能寄存器
}


void MPU6050_GetData(SensorData *data)
{
    uint8_t DataH, DataL; // 定义数据高8位和低8位的变量

    // 初始化Kalman滤波器
    kalman_filter_t kf_acc_x, kf_acc_y, kf_acc_z;
    kalman_filter_t kf_gyro_x, kf_gyro_y, kf_gyro_z;

    // 例如，Q = 0.001, R = 0.03, X = 初始估计值, P = 初始协方差估计值
    kalman_filter_init(&kf_acc_x, 0.001, 0.03, 0.0, 1.0);
    kalman_filter_init(&kf_acc_y, 0.001, 0.03, 0.0, 1.0);
    kalman_filter_init(&kf_acc_z, 0.001, 0.03, 0.0, 1.0);
    kalman_filter_init(&kf_gyro_x, 0.001, 0.03, 0.0, 1.0);
    kalman_filter_init(&kf_gyro_y, 0.001, 0.03, 0.0, 1.0);
    kalman_filter_init(&kf_gyro_z, 0.001, 0.03, 0.0, 1.0);

    // 读取加速度计和陀螺仪数据
    DataH = MPU6050_ReadReg(MPU6050_ACCEL_XOUT_H);                  // 读取加速度计X轴的高8位数据
    DataL = MPU6050_ReadReg(MPU6050_ACCEL_XOUT_L);                  // 读取加速度计X轴的低8位数据
    AccX = (DataH << 8) | DataL;                                    // 数据拼接
    data->acc_x = kalman_filter_update(&kf_acc_x, AccX / 16384.0f); // 应用Kalman滤波器并转换单位

    DataH = MPU6050_ReadReg(MPU6050_ACCEL_YOUT_H);                  // 读取加速度计Y轴的高8位数据
    DataL = MPU6050_ReadReg(MPU6050_ACCEL_YOUT_L);                  // 读取加速度计Y轴的低8位数据
    AccY = (DataH << 8) | DataL;                                    // 数据拼接
    data->acc_y = kalman_filter_update(&kf_acc_y, AccY / 16384.0f); // 应用Kalman滤波器并转换单位

    DataH = MPU6050_ReadReg(MPU6050_ACCEL_ZOUT_H);                  // 读取加速度计Z轴的高8位数据
    DataL = MPU6050_ReadReg(MPU6050_ACCEL_ZOUT_L);                  // 读取加速度计Z轴的低8位数据
    AccZ = (DataH << 8) | DataL;                                    // 数据拼接
    data->acc_z = kalman_filter_update(&kf_acc_z, AccZ / 16384.0f); // 应用Kalman滤波器并转换单位

    DataH = MPU6050_ReadReg(MPU6050_GYRO_XOUT_H);                    // 读取陀螺仪X轴的高8位数据
    DataL = MPU6050_ReadReg(MPU6050_GYRO_XOUT_L);                    // 读取陀螺仪X轴的低8位数据
    GyroX = (DataH << 8) | DataL;                                    // 数据拼接
    data->gyro_x = kalman_filter_update(&kf_gyro_x, GyroX / 131.0f); // 应用Kalman滤波器并转换单位

    DataH = MPU6050_ReadReg(MPU6050_GYRO_YOUT_H);                    // 读取陀螺仪Y轴的高8位数据
    DataL = MPU6050_ReadReg(MPU6050_GYRO_YOUT_L);                    // 读取陀螺仪Y轴的低8位数据
    GyroY = (DataH << 8) | DataL;                                    // 数据拼接
    data->gyro_y = kalman_filter_update(&kf_gyro_y, GyroY / 131.0f); // 应用Kalman滤波器并转换单位

    DataH = MPU6050_ReadReg(MPU6050_GYRO_ZOUT_H);                    // 读取陀螺仪Z轴的高8位数据
    DataL = MPU6050_ReadReg(MPU6050_GYRO_ZOUT_L);                    // 读取陀螺仪Z轴的低8位数据
    GyroZ = (DataH << 8) | DataL;                                    // 数据拼接
    data->gyro_z = kalman_filter_update(&kf_gyro_z, GyroZ / 131.0f)+0.24; // 应用Kalman滤波器并转换单位
    if(abs(data->gyro_z)<0.05)
    {
        data->gyro_z=0;
    }
    char kalman_strings[9][20];
    snprintf(kalman_strings[0], sizeof(kalman_strings[0]), "%.2f", data->acc_x);
    snprintf(kalman_strings[1], sizeof(kalman_strings[1]), "%.2f", data->acc_y);
    snprintf(kalman_strings[2], sizeof(kalman_strings[2]), "%.2f", data->acc_z);
    snprintf(kalman_strings[3], sizeof(kalman_strings[3]), "%.2f", data->gyro_y);
    snprintf(kalman_strings[4], sizeof(kalman_strings[4]), "%.2f", data->gyro_x);
    snprintf(kalman_strings[5], sizeof(kalman_strings[5]), "%.2f", data->gyro_z);

    // snprintf(kalman_strings[0], sizeof(kalman_strings[0]), "%d", AccX);
    // snprintf(kalman_strings[1], sizeof(kalman_strings[1]), "%d", AccY);
    // snprintf(kalman_strings[2], sizeof(kalman_strings[2]), "%d", AccZ);
    // snprintf(kalman_strings[3], sizeof(kalman_strings[3]), "%d", GyroX);
    // snprintf(kalman_strings[4], sizeof(kalman_strings[4]), "%d", GyroY);
    // snprintf(kalman_strings[5], sizeof(kalman_strings[5]), "%d", GyroZ);

    calculate_accel_angle( AccX,  AccY,  AccZ);

    // 获取时间间隔
    float dt = I2C_TASK_DURATION_MS / 74000.0f;

    // 使用陀螺仪数据更新角度
    update_gyro_angle(data->gyro_x, data->gyro_y, data->gyro_z, dt);

    // current_angmodf(current_angle.yaw, 360.0000f);;

    snprintf(kalman_strings[6], sizeof(kalman_strings[6]), "%f", current_angle.roll-1.7);
    snprintf(kalman_strings[7], sizeof(kalman_strings[7]), "%f", current_angle.pitch+2);
    snprintf(data->yaw, sizeof(data->yaw), "GYRO=%f#", current_angle.yaw);

    // osal_printk("AAAAAAAAAAAAA%s,          BBBBBBBBBBBBB%s                 CCCCCCCCCCCC%s\r\n",kalman_strings[6],kalman_strings[7],kalman_strings[8]);
    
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

    uapi_i2c_master_init(CONFIG_I2C_MASTER_BUS_ID, baudrate, hscode);

    osal_printk("i2c_init_pin succ");
}
