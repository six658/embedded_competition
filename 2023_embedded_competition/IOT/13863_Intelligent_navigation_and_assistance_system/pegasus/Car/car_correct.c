#include <stdio.h>
#include <stdlib.h>
#include <memory.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "iot_pwm.h"
#include "hi_pwm.h"

#define GPIO0 0
#define GPIO1 1
#define GPIO9 9
#define GPIO10 10
#define GPIOFUNC 0
#define TASK_STAK_SIZE    (1024*10)

void gpio_control (unsigned int gpio, IotGpioValue value)
{
    hi_io_set_func(gpio, GPIOFUNC);
    IoTGpioSetDir(gpio, IOT_GPIO_DIR_OUT);
    IoTGpioSetOutputVal(gpio, value);
}

void car_backward(void)
{
    gpio_control(GPIO0, IOT_GPIO_VALUE0);
    gpio_control(GPIO1, IOT_GPIO_VALUE1);
    gpio_control(GPIO9, IOT_GPIO_VALUE0);
    gpio_control(GPIO10, IOT_GPIO_VALUE1);
}

void car_forward(void)
{
    printf("car forward");
    gpio_control(GPIO0, IOT_GPIO_VALUE1);
    gpio_control(GPIO1, IOT_GPIO_VALUE0);
    gpio_control(GPIO9, IOT_GPIO_VALUE0);
    gpio_control(GPIO10, IOT_GPIO_VALUE1);
}

void car_left(void)
{
    printf("car turn left");
    gpio_control(GPIO0, IOT_GPIO_VALUE0);
    gpio_control(GPIO1, IOT_GPIO_VALUE0);
    gpio_control(GPIO9, IOT_GPIO_VALUE0);
    gpio_control(GPIO10, IOT_GPIO_VALUE1);
}

void car_right(void)
{
    printf("car turn right");
    gpio_control(GPIO0, IOT_GPIO_VALUE1);
    gpio_control(GPIO1, IOT_GPIO_VALUE0);
    gpio_control(GPIO9, IOT_GPIO_VALUE0);
    gpio_control(GPIO10, IOT_GPIO_VALUE0);
}

void car_stop(void)
{
    printf ("car stop");
    gpio_control(GPIO0, IOT_GPIO_VALUE1);
    gpio_control(GPIO1, IOT_GPIO_VALUE1);
    gpio_control(GPIO9, IOT_GPIO_VALUE1);
    gpio_control(GPIO10, IOT_GPIO_VALUE1);
}

void leftcorrect()
{
    //单独调用RGB直到出来
    printf ("Left correction course");
    car_stop();
    osDelay(10);
    car_left();
    osDelay(6);
    car_stop();
    osDelay(10);

    
   
}

void rightcorrect()
{
    printf ("right correction course");
    car_stop();
    osDelay(10);
    car_right();
    osDelay(6);
    car_stop();
    osDelay(10);
}
//添加了一个dir
void RobotTask(int R,int G,int B,int dir)
{
    if(dir==1||dir==2) //左蓝右绿
    {
        //这个if条件是否会有冲突
        if ((R<50&&G<50&&B<50)||(R>100&&G<100&&B<100))  //black //-----需要测试读蓝绿色块时R值-----
        { 
            printf("run forward");
            car_stop();
            osDelay(10);
            car_forward();
            osDelay(10);
            car_stop();
            osDelay(10);
        }
        else
        {   //B>160考虑是否有必要添加
            if (B>G&&B>R&&B>160) //blue
            {
                printf("run right");
                rightcorrect();
            }
            //G>120考虑是否有必要添加
            else if (G>B&&G>R&&G>120) //green
            {
                printf("run left");
                leftcorrect();
            }
        }
    }
    else if (dir==-1||dir==-2)  //左绿右蓝
    {
        //这个if条件是否会有冲突
        if ((R<50&&G<50&&B<50)||(R>100&&G<100&&B<100))  //black //-----需要测试读蓝绿色块时R值-----
        { 
            printf("run forward");
            car_stop();
            osDelay(10);
            car_forward();
            osDelay(10);
            car_stop();
            osDelay(10);
        }
        else
        {   //B>160考虑是否有必要添加
            if (B>G&&B>R&&B>160) //blue
            {
                printf("run lef");
                leftcorrect();
            }
            //G>120考虑是否有必要添加
            else if (G>B&&G>R&&G>120) //green
            {
                printf("trun right");
                rightcorrect();
                
            }
        }
    }
    
   

}

/*static void RobotDemo(void)
{
    osThreadAttr_t attr;

    attr.name = "RobotTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASK_STAK_SIZE;

    attr.priority = osPriorityNormal;

    if (osThreadNew(RobotTask, NULL, &attr) == NULL) {
        printf("[RobotDemo] Falied to create RobotTask!\n");
    }
}

APP_FEATURE_INIT(RobotDemo);
*/
