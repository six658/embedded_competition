#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "mpu6050.h"

static void *mpu6050Task(const char *arg)
{
    (void)arg;
    float ax, ay, az, gx, gy, gz, temp;
    MPU6050_Init();
    while (1) {
        MPU6050_GetData(&ax, &ay, &az, &gx, &gy, &gz, &temp);
        printf("ACC: X=%.2f Y=%.2f Z=%.2f | GYRO: X=%.2f Y=%.2f Z=%.2f | TEMP=%.2f\n", ax, ay, az, gx, gy, gz, temp);
        usleep(500000);
    }
    return NULL;
}

static void Mpu6050Demo(void)
{
    osThreadAttr_t attr;
    attr.name = "mpu6050Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 4096;
    attr.priority = osPriorityNormal;
    if (osThreadNew(mpu6050Task, NULL, &attr) == NULL) {
        printf("[Mpu6050Demo] Failed to create mpu6050Task!\n");
    }
    printf("[Mpu6050Demo] Succ to create mpu6050Task!\n");
}

SYS_RUN(Mpu6050Demo);