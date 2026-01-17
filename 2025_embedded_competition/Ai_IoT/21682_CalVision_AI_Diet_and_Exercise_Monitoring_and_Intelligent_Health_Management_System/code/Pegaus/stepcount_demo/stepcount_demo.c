#include "stepcount.h"
#include "mpu6050.h"
#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"

#define MPU6050_I2C_IDX 0
#define MPU6050_BAUDRATE 400000

/* 计步演示任务 */
static void StepCount_Demo_Task(void *arg)
{
    (void)arg;
    uint8_t dev_id = 0;

    // 初始化MPU6050
    if (MPU6050_Init(MPU6050_I2C_IDX, MPU6050_BAUDRATE) != IOT_SUCCESS)
    {
        printf("MPU6050 init failed!\n");
        return;
    }

    // 验证设备ID
    if (MPU6050_ReadID(&dev_id) == IOT_SUCCESS)
    {
        printf("MPU6050 ID: 0x%02X\n", dev_id);
    }

    // 初始化计步功能
    Step_Count_Init();
    printf("Step counter initialized\n");

    // 主循环显示步数
    while (1)
    {
        printf("Total steps: %u\n", Get_Total_Steps());
        usleep(1000000); // 1秒更新一次
    }
}

/* 示例初始化 */
static void StepCount_Example_Init(void)
{
    osThreadAttr_t attr = {
        .name = "StepCountDemo",
        .stack_size = 4096,
        .priority = osPriorityNormal,
    };

    if (osThreadNew(StepCount_Demo_Task, NULL, &attr) == NULL)
    {
        printf("Step count demo task create failed!\n");
    }
}

APP_FEATURE_INIT(StepCount_Example_Init);