/*
 * @Author: 
 * @Date: 2025-05-04 18:14:24
 * @brief: 距离检测任务，开关量，检测1.5m内是否有障碍物
 * @LastEditTime: 2025-07-10 09:54:03
 * @FilePath: \hi3861\src\vendor\smart_glasses_project\smart_glasses\application\Distance_Task.c
 */

#include "Distance_Task.h"

// 距离传感器引脚定义
#define Distance_Sensor_PIN HI_IO_NAME_GPIO_11
#define Distance_Sensor_GPIO_FUN HI_IO_FUNC_GPIO_11_GPIO

osThreadId_t Distance_Task_ID;

/**
 * @description: 测距任务函数
 * @param 
 * @brief 
 * @return 
 */
void Distance_Task(void)
{
    printf("enter Distance_Task \r\n");
    hi_gpio_init();                                              // GPIO初始化
    hi_io_set_pull(Distance_Sensor_PIN, HI_IO_PULL_DOWN);            // 设置GPIO拉低
    hi_io_set_func(Distance_Sensor_PIN, Distance_Sensor_GPIO_FUN);   // 设置IO为GPIO功能
    hi_gpio_set_dir(Distance_Sensor_PIN, HI_GPIO_DIR_IN);            // 设置GPIO为输入模式

    distance=0;

    while (1)
    {
        hi_gpio_get_input_val(Distance_Sensor_PIN, &distance);
        // if (distance == 0)printf("前方1.5m内有障碍物");
        //if (distance == 1)printf("前方1.5m内无障碍物");
    }
}

/**
 * @description: 启动测距任务
 * @param 
 * @brief 
 * @return 
 */
void Distance_Task_run(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "Distance_Task";              // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级:wq

    Distance_Task_ID = osThreadNew((osThreadFunc_t)Distance_Task, NULL, &taskOptions); // 创建任务1
    if (Distance_Task_ID != NULL) 
    {
        printf("ID = %d, Create Distance_Task is OK!\r\n", Distance_Task);
    }
}
