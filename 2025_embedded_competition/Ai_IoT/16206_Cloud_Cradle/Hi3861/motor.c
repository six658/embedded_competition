#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_watchdog.h"
#include "iot_pwm.h"
#include "motor.h"
osMutexId_t MotorMutex = NULL;
typedef enum
{
    MOTOR_STATE_IDLE,
    MOTOR_STATE_OPENING,
    MOTOR_STATE_CLOSING
} MotorState;
MotorState motorstate = MOTOR_STATE_IDLE;
uint16_t timer = 0;
MotorState get_MotorState()
{
    osMutexAcquire(MotorMutex, osWaitForever);
    MotorState ret = motorstate;
    osMutexRelease(MotorMutex);
    return ret;
}
void Set_MotorState(MotorState value)
{
    osMutexAcquire(MotorMutex, osWaitForever);
    motorstate = value;
    osMutexRelease(MotorMutex);
}
void MotorSetSpeed(int speed)
{
    IoSetFunc(MOTOR_GPIO_A, 5);
    IoSetFunc(MOTOR_GPIO_B, 5);
    if (speed > 0)
    {
        IoTPwmStart(MOTOR_PWM_PORT_A, speed, MOTOR_PWM_FREQUENCY);
        IoTPwmStop(MOTOR_PWM_PORT_B);
    }
    else if (speed < 0)
    { // 反转
        IoTPwmStart(MOTOR_PWM_PORT_B, -speed, MOTOR_PWM_FREQUENCY);
        IoTPwmStop(MOTOR_PWM_PORT_A);
    }
    else
    { // 停止
        IoTPwmStop(MOTOR_PWM_PORT_A);
        IoTPwmStop(MOTOR_PWM_PORT_B);
    }
}

void MotorInit(void)
{
    osMutexAttr_t mutexAttr = {0};
    MotorMutex = osMutexNew(&mutexAttr);
    IoTGpioInit(MOTOR_GPIO_A);
    IoSetFunc(MOTOR_GPIO_A, 5); // PWM3_OUT
    IoTGpioSetDir(MOTOR_GPIO_A, IOT_GPIO_DIR_OUT);

    IoTGpioInit(MOTOR_GPIO_B);
    IoSetFunc(MOTOR_GPIO_B, 5); // PWM4_OUT
    IoTGpioSetDir(MOTOR_GPIO_B, IOT_GPIO_DIR_OUT);

    IoTPwmInit(MOTOR_PWM_PORT_A);
    IoTPwmInit(MOTOR_PWM_PORT_B);
    IoTPwmStop(MOTOR_PWM_PORT_A);
    IoTPwmStop(MOTOR_PWM_PORT_B);
}
static int isWindowOpen = 0;
void OpenWindow()
{
    MotorState cache = get_MotorState();
    if (cache == MOTOR_STATE_IDLE)
    {
        if (isWindowOpen)
            return;
        Set_MotorState(MOTOR_STATE_OPENING);
        MotorSetSpeed(95);
        timer = 20;
    }
    else if (cache == MOTOR_STATE_CLOSING)
    {
        Set_MotorState(MOTOR_STATE_OPENING);
        MotorSetSpeed(95);
        timer = 20 - (timer * 2) / 3;
    }
}
void CloseWindow()
{
    MotorState cache = get_MotorState();
    if (cache == MOTOR_STATE_IDLE)
    {
        if (!isWindowOpen)
            return;
        Set_MotorState(MOTOR_STATE_CLOSING);
        MotorSetSpeed(-95);
        timer = 30;
    }
    else if (cache == MOTOR_STATE_OPENING)
    {
        Set_MotorState(MOTOR_STATE_CLOSING);
        MotorSetSpeed(-95);
        timer = 30 - (timer * 3) / 2;
    }
}
void updateMotorState()
{
    if (timer > 0)
    {
        timer--;
        if (timer == 0)
        {
            MotorState cache = get_MotorState();
            if (cache == MOTOR_STATE_CLOSING)
                isWindowOpen = 0;
            else if (cache == MOTOR_STATE_OPENING)
                isWindowOpen = 1;
            Set_MotorState(MOTOR_STATE_IDLE);
            MotorSetSpeed(0);
        }
    }
    printf("timer:%d", timer);
}