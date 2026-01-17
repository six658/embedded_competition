#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <math.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_errno.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_i2c.h"
#include "iot_i2c_ex.h"
#include "PCA9685.h"
#include "manipulation.h"

#define I2C_TASK_STACK_SIZE 1024 * 8
#define I2C_TASK_PRIO 25
#define WIFI_IOT_IO_FUNC_GPIO_0_I2C1_SDA 6
#define WIFI_IOT_IO_FUNC_GPIO_1_I2C1_SCL 6

static void I2CTask(void)
{
    uint8_t ret;

    IoTGpioInit(0);
    IoTGpioSetFunc(0, WIFI_IOT_IO_FUNC_GPIO_0_I2C1_SDA);

    //GPIO_1复用为I2C1_SCL
    IoTGpioInit(1);
    IoTGpioSetFunc(1, WIFI_IOT_IO_FUNC_GPIO_1_I2C1_SCL);

    //baudrate: 400kbps
    IoTI2cInit(WIFI_IOT_I2C_IDX_1, 400000);

    PCA9685_Init(50,1);         //初始姿态全是1度

    usleep(1000000);

    grasp_manipulation(0,15,2);     //先抓苹果
    for(int i=10;i<30;i++)
    {
        setAngle(6,i);
        usleep(50000);
    }
    usleep(2000000);
    put_manipulation(15,10,3);
    usleep(1000000);
    PCA9685_Init(50,1);         //初始姿态全是1度
    usleep(5000000);

    grasp_manipulation(0,15,2);     //再抓香蕉
    for(int i=10;i<60;i++)
    {
        setAngle(6,i);
        usleep(10000);
    }
    usleep(2000000);
    put_manipulation(10,10,3);
    usleep(1000000);
    PCA9685_Init(50,1);         //初始姿态全是1度
    usleep(5000000);

    grasp_manipulation(0,15,2);     //再抓橘子
    for(int i=10;i<30;i++)
    {
        setAngle(6,i);
        usleep(50000);
    }
    usleep(2000000);
    put_manipulation(5,10,3);
    usleep(1000000);
    PCA9685_Init(50,1);         //初始姿态全是1度
}

static void I2CExampleEntry(void)
{
    osThreadAttr_t attr;

    attr.name = "I2CTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = I2C_TASK_STACK_SIZE;
    attr.priority = I2C_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)I2CTask, NULL, &attr) == NULL)
    {
        printf("Falied to create I2CTask!\n");
    }
}

APP_FEATURE_INIT(I2CExampleEntry);