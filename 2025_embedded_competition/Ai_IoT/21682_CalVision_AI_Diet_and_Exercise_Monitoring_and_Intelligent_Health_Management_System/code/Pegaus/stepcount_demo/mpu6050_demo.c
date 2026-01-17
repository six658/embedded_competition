#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "mpu6050.h"
#include "ohos_init.h"
#include "cmsis_os2.h"

#define MPU6050_I2C_IDX 0       // 使用I2C0控制器
#define MPU6050_BAUDRATE 400000 // I2C速率400kHz

/* MPU6050数据读取任务 */
static void MPU6050_Task(const char *arg)
{
    (void)arg;
    MPU6050_Data sensor_data;
    uint8_t dev_id = 0;

    // 1. 初始化MPU6050
    if (MPU6050_Init(MPU6050_I2C_IDX, MPU6050_BAUDRATE) != IOT_SUCCESS)
    {
        printf("[MPU6050] Init failed!\n");
        return;
    }

    // 2. 验证设备ID（应为0x68）
    if (MPU6050_ReadID(&dev_id) == IOT_SUCCESS)
    {
        printf("MPU6050 ID: 0x%02X\n", dev_id);
    }

    while (1)
    {
        // 3. 读取传感器数据
        if (MPU6050_ReadData(&sensor_data) == IOT_SUCCESS)
        {
            // 打印数据到串口
            printf("Accel: X=%-6d Y=%-6d Z=%-6d | ",
                   sensor_data.accel_x, sensor_data.accel_y, sensor_data.accel_z);
            printf("Gyro: X=%-6d Y=%-6d Z=%-6d | Temp: %.1f℃\n",
                   sensor_data.gyro_x, sensor_data.gyro_y, sensor_data.gyro_z,
                   sensor_data.temp);
        }
        usleep(200000); // 200ms间隔
    }
}

/* 创建MPU6050任务 */
static void MPU6050_Demo(void)
{
    osThreadAttr_t attr = {
        .name = "MPU6050_Task",
        .stack_size = 4096,
        .priority = osPriorityNormal,
    };

    if (osThreadNew(MPU6050_Task, NULL, &attr) == NULL)
    {
        printf("[MPU6050] Task create failed!\n");
    }
}

APP_FEATURE_INIT(MPU6050_Demo); // 系统启动时自动初始化