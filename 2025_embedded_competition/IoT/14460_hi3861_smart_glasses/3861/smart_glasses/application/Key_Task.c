/*
 * @Author: 
 * @Date: 2025-05-04 16:44:49
 * @brief: 按键读取任务
 * @LastEditTime: 2025-07-10 09:54:15
 * @FilePath: \hi3861\src\vendor\smart_glasses_project\smart_glasses\application\Key_Task.c
 */

#include "Key_Task.h"

//管脚定义
//管脚定义
#define KEY1_PIN         HI_IO_NAME_GPIO_11
#define KEY1_GPIO_FUN    HI_IO_FUNC_GPIO_11_GPIO

#define KEY2_PIN         HI_IO_NAME_GPIO_12
#define KEY2_GPIO_FUN    HI_IO_FUNC_GPIO_12_GPIO

//使用宏定义独立按键按下的键值
#define KEY1_PRESS  1
#define KEY2_PRESS  2
#define KEY_UNPRESS 0 
//任务栈大小
#define TASK_STACK_SIZE 1024
//任务函数声明
osThreadId_t Key_Task_ID = 0;   //  Key任务ID 

uint8_t key_scan(uint8_t mode)
{
    static uint8_t key1=0;
    static uint8_t key2=0;

    hi_gpio_get_input_val(KEY1_PIN,&key1);
    hi_gpio_get_input_val(KEY2_PIN,&key2);

    if(key1==0 || key2==0)
    {
        usleep(10*1000);//消抖
        hi_gpio_get_input_val(KEY1_PIN,&key1);
        hi_gpio_get_input_val(KEY2_PIN,&key2);
        if(key1==0 || key2==0)
        {
            if(key1==0)return KEY1_PRESS;
            else if(key2==0)return KEY2_PRESS;
        }
    }
    return KEY_UNPRESS;   
}

/**
 * @description: 按键读取任务函数
 * @param 
 * @brief 
 * @return 
 */
void Key_Task(void)
{
    printf("enter Key_Task \r\n");
    hi_gpio_init();                                            // GPIO初始化
    hi_io_set_pull(KEY1_PIN, HI_IO_PULL_UP);                   // 设置GPIO上拉
    hi_io_set_func(KEY1_PIN, KEY1_GPIO_FUN);                   // 设置IO为GPIO功能
    hi_gpio_set_dir(KEY1_PIN, HI_GPIO_DIR_IN);                // 设置GPIO为输入模式

    hi_io_set_pull(KEY2_PIN, HI_IO_PULL_UP);                   // 设置GPIO上拉
    hi_io_set_func(KEY2_PIN, KEY2_GPIO_FUN);                   // 设置IO为GPIO功能
    hi_gpio_set_dir(KEY2_PIN, HI_GPIO_DIR_IN);                // 设置GPIO为输入模式

    int key=0;
    while (1) 
    {
        key=key_scan(0);//按键扫描
        if (key)
        {
            printf("key=%d\r\n",key);
        }
        delay_ms(100);//延时100ms
    }
}

/**
 * @description: 启动按键读取任务
 * @param 
 * @brief 
 * @return 
 */
void Key_Task_run(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "Key_Task";              // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = TASK_STACK_SIZE;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级:wq

    Key_Task_ID = osThreadNew((osThreadFunc_t)Key_Task, NULL, &taskOptions); // 创建任务1
    if (Key_Task_ID != NULL) 
    {
        printf("ID = %d, Create Key_Task is OK!\r\n", Key_Task);
    }
}