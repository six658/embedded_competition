#include "motor.h"

float MOTOR_ANGLE = 0;
unsigned int SPEED = 18000;

void move_forward()
{
    IoTGpioSetOutputVal(M1_GPIO, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(M2_GPIO, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(M3_GPIO, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(M4_GPIO, IOT_GPIO_VALUE0);
}

void move_back()
{
    IoTGpioSetOutputVal(M1_GPIO, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(M2_GPIO, IOT_GPIO_VALUE1);
    IoTGpioSetOutputVal(M3_GPIO, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(M4_GPIO, IOT_GPIO_VALUE1);
}

// 90为正，小于90位左，大于90为右
void move_angle(float angle)
{
    int i;
    unsigned int duty = (-100 * angle / 9) + 1500;
    unsigned int time = 20000;
    // if(angle>60)
    // {
    //     angle=60;
    // }
    // if(angle<-60)
    // {
    //     angle=-60;
    // }
    for (i = 0; i < COUNT; i++)
    {
        IoTGpioSetDir(CPWM_GPIO, IOT_GPIO_DIR_OUT);
        IoTGpioSetOutputVal(CPWM_GPIO, IOT_GPIO_VALUE1);
        hi_udelay(duty);
        IoTGpioSetOutputVal(CPWM_GPIO, IOT_GPIO_VALUE0);
        hi_udelay(time - duty);
    }
}

void move_stop()
{
    IoTGpioSetOutputVal(M1_GPIO, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(M2_GPIO, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(M3_GPIO, IOT_GPIO_VALUE0);
    IoTGpioSetOutputVal(M4_GPIO, IOT_GPIO_VALUE0);
}

void set_speed(unsigned int speed)
{
    int i;
    unsigned int time = 20000;
    // if(speed>20000)
    // {
    //     speed=20000;
    // }
    for (i = 0; i < COUNT; i++)
    {
        IoTGpioSetDir(MPWM_GPIO, IOT_GPIO_DIR_OUT);
        IoTGpioSetOutputVal(MPWM_GPIO, IOT_GPIO_VALUE1);
        hi_udelay(speed);
        IoTGpioSetOutputVal(MPWM_GPIO, IOT_GPIO_VALUE0);
        hi_udelay(time - speed);
    }
}

void Motor_GpioInit()
{
    IoTGpioInit(M1_GPIO);
    IoSetFunc(M1_GPIO, 0);
    IoTGpioSetDir(M1_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(M1_GPIO, IOT_GPIO_VALUE0);
    IoTGpioInit(M2_GPIO);
    IoSetFunc(M2_GPIO, 0);
    IoTGpioSetDir(M2_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(M2_GPIO, IOT_GPIO_VALUE0);
    IoTGpioInit(M3_GPIO);
    IoSetFunc(M3_GPIO, 0);
    IoTGpioSetDir(M3_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(M3_GPIO, IOT_GPIO_VALUE0);
    IoTGpioInit(M4_GPIO);
    IoSetFunc(M4_GPIO, 0);
    IoTGpioSetDir(M4_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(M4_GPIO, IOT_GPIO_VALUE0);
    IoTGpioInit(MPWM_GPIO);
    IoSetFunc(MPWM_GPIO, 0);
    IoTGpioSetDir(MPWM_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(MPWM_GPIO, IOT_GPIO_VALUE0);
    IoTGpioInit(CPWM_GPIO);
    IoSetFunc(CPWM_GPIO, 0);
    IoTGpioSetDir(CPWM_GPIO, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(CPWM_GPIO, IOT_GPIO_VALUE0);
}

osSemaphoreId_t filled_id;

static void *MotorTask(void *parame)
{
    (void)parame;
    printf("Motor task start\r\n");
    while (1)
    {
        //osSemaphoreAcquire(filled_id, osWaitForever);
        set_speed(SPEED);
        move_angle(MOTOR_ANGLE);
        //printf("MotorTask\r\n");
        osDelay(1);
    }
}

static void MotorEntry(void)
{
    osThreadAttr_t attr;

    Motor_GpioInit();
    IoTWatchDogDisable();
    move_stop();
    SPEED = 18000;

    attr.name = "MotorTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024;
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)MotorTask, NULL, &attr) == NULL)
    {
        printf("[MotorEntry] Falied to create MotorTask!\n");
    }
}

APP_FEATURE_INIT(MotorEntry);