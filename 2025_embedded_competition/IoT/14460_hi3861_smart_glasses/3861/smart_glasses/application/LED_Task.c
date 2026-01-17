/*
 * @Author: 
 * @Date: 2025-05-04 16:43:30
 * @brief: LED闪烁任务函数 1s闪烁一次
 * @LastEditTime: 2025-07-10 09:54:18
 * @FilePath: \hi3861\src\vendor\smart_glasses_project\smart_glasses\application\LED_Task.c
 */

#include "LED_Task.h"

//管脚定义
#define LED_PIN     HI_IO_NAME_GPIO_2 

#define TASK_STACK_SIZE 1024
//任务函数声明
osThreadId_t LED_Task_ID = 0;   //  LED任务ID 

/**
 * @description: LED任务函数
 * @param 
 * @brief LED每隔1s闪烁一次 
 * @return 
 */
void LED_Task(void)
{
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(LED_PIN, HI_IO_PULL_DOWN);                  // 设置GPIO下拉
    hi_io_set_func(LED_PIN, HI_IO_FUNC_GPIO_2_GPIO);           // 设置IO2为GPIO功能
    hi_gpio_set_dir(LED_PIN, HI_GPIO_DIR_OUT);                 // 设置GPIO为输出模式

    while (1) 
    {
        hi_gpio_set_ouput_val(LED_PIN,1);
        delay_ms(200);
        hi_gpio_set_ouput_val(LED_PIN,0);
        delay_ms(800);
    }
}

/**
 * @description: 启动LED任务
 * @param 
 * @brief 
 * @return 
 */
void LED_Task_run(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "LED_Task";              // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = TASK_STACK_SIZE;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级:wq

    LED_Task_ID = osThreadNew((osThreadFunc_t)LED_Task, NULL, &taskOptions); // 创建任务1
    if (LED_Task_ID != NULL) 
    {
        printf("ID = %d, Create LED_Task is OK!\r\n", LED_Task);
    }
}

