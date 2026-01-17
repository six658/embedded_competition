#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_pwm.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"

#define MOTOR_PWM_PORT     WIFI_IOT_PWM_PORT_PWM0
#define MOTOR_PWM_IO       WIFI_IOT_IO_NAME_GPIO_7
#define MOTOR_PWM_FUNC     WIFI_IOT_IO_FUNC_GPIO_7_PWM0_OUT

#define DIR_IO1            WIFI_IOT_IO_NAME_GPIO_8   // IN1
#define DIR_IO2            WIFI_IOT_IO_NAME_GPIO_9   // IN2

#define PWM_FREQ           40000  // 40kHz
#define TASK_STACK_SIZE    1024
#define TASK_PRIORITY      25

void MotorInit(void)
{
    GpioInit();

    // 配置 PWM 引脚
    IoSetFunc(MOTOR_PWM_IO, MOTOR_PWM_FUNC);
    GpioSetDir(MOTOR_PWM_IO, WIFI_IOT_GPIO_DIR_OUT);
    PwmInit(MOTOR_PWM_PORT);

    // 配置方向引脚
    IoSetFunc(DIR_IO1, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    GpioSetDir(DIR_IO1, WIFI_IOT_GPIO_DIR_OUT);

    IoSetFunc(DIR_IO2, WIFI_IOT_IO_FUNC_GPIO_9_GPIO);
    GpioSetDir(DIR_IO2, WIFI_IOT_GPIO_DIR_OUT);
}

// 设置速度 -100 ~ 100，负数反转
void MotorSetSpeed(int speedPercent)
{
    if (speedPercent > 100) speedPercent = 100;
    if (speedPercent < -100) speedPercent = -100;

    // 设置方向
    if (speedPercent > 0) {
        GpioSetOutputVal(DIR_IO1, WIFI_IOT_GPIO_VALUE0);
        GpioSetOutputVal(DIR_IO2, WIFI_IOT_GPIO_VALUE1);
    } else if (speedPercent < 0) {
        GpioSetOutputVal(DIR_IO1, WIFI_IOT_GPIO_VALUE1);
        GpioSetOutputVal(DIR_IO2, WIFI_IOT_GPIO_VALUE0);
        speedPercent = -speedPercent;
    } else {
        // 停止
        GpioSetOutputVal(DIR_IO1, WIFI_IOT_GPIO_VALUE0);
        GpioSetOutputVal(DIR_IO2, WIFI_IOT_GPIO_VALUE0);
    }

    unsigned short duty = speedPercent * PWM_FREQ / 100;
    PwmStart(MOTOR_PWM_PORT, duty, PWM_FREQ);
}

static void MotorControlTask(void)
{
    MotorInit();

    while (1) {
        printf("Motor 正转...\n");
        MotorSetSpeed(80);
        sleep(1);

        printf("Motor 停止...\n");
        MotorSetSpeed(0);
        sleep(1);

        printf("Motor 反转...\n");
        MotorSetSpeed(-60);
        sleep(6);

        printf("Motor 停止...\n");
        MotorSetSpeed(0);
        sleep(1);
    }
}

static void MotorAppEntry(void)
{
    osThreadAttr_t attr = {
        .name = "MotorControlTask",
        .stack_size = TASK_STACK_SIZE,
        .priority = TASK_PRIORITY,
    };

    if (osThreadNew((osThreadFunc_t)MotorControlTask, NULL, &attr) == NULL) {
        printf("Failed to create MotorControlTask!\n");
    }
}

APP_FEATURE_INIT(MotorAppEntry);
