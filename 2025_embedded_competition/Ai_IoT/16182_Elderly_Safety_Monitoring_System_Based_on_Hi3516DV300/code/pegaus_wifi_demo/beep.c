#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "beep.h"
#include "sim900a.h"

//蜂鸣器任务
osThreadId_t BEEP_Task_ID; //任务ID

//蜂鸣器初始化
void beep_init(void)
{
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(BEEP_PIN, HI_IO_PULL_UP);                   // 设置GPIO上拉
    hi_io_set_func(BEEP_PIN, BEEP_GPIO_FUN);                   // 设置IO为GPIO功能
    hi_gpio_set_dir(BEEP_PIN, HI_GPIO_DIR_OUT);                // 设置GPIO为输出模式
}

//蜂鸣器报警
void beep_alarm(uint16_t time)
{
    
    BEEP(1); 
    usleep(time); 
    BEEP(0);
    usleep(time); 
    
}

void BEEP_Task(void)
{
    beep_init();//BEEP初始化
    while (1) 
    {
        if (posture == 1)
        {
            beep_alarm(2000);
        }
        usleep(10*1000);
    }
}
//蜂鸣器任务创建
void beep_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "BEEPTask";            // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    BEEP_Task_ID = osThreadNew((osThreadFunc_t)BEEP_Task, NULL, &taskOptions); // 创建任务1
    if (BEEP_Task_ID != NULL)
    {
        printf("ID = %d, Create BEEP_Task_ID is OK!\n", BEEP_Task_ID);
    }
}

/**
 * @description: 初始化并创建任务
 * @param {*}
 * @return {*}
 */
static void template_demo(void)
{
    printf("-Hi3861开发板--蜂鸣器实验\r\n");

    beep_task_create();//蜂鸣器任务
}
SYS_RUN(template_demo);

