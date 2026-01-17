/**
 ****************************************************************************************************
 * @file        template.c
 * @author      普中科技
 * @version     V1.0
 * @date        2024-06-05
 * @brief       烟雾传感器模块实验
 * @license     Copyright (c) 2024-2034, 深圳市普中科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:普中-Hi3861
 * 在线视频:https://space.bilibili.com/2146492485
 * 公司网址:www.prechin.cn
 * 购买地址:
 *
 ****************************************************************************************************
 * 实验现象：烟雾传感器模块，将烟雾浓度数据输出在串口助手上显示。
 *            当烟雾浓度达到一定值时，触发蜂鸣器。
 ****************************************************************************************************
 */

#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "bsp_led.h"
#include "bsp_adc.h"
#include "bsp_beep.h"
#include "hi_io.h"
#include "hi_gpio.h"

osThreadId_t MODULE_Task_ID; // 任务ID

// 定义烟雾浓度阈值，可根据实际情况调整
#define SMOKE_SENSOR_CHANNEL HI_ADC_CHANNEL_5  // 烟雾传感器连接的ADC通道
#define BEEP_PIN           HI_GPIO_IDX_14    // 蜂鸣器连接的GPIO引脚
#define SMOKE_THRESHOLD     750            // 烟雾浓度阈值(根据实际传感器调整)



void beep_on(void)
{
    hi_gpio_set_ouput_val(BEEP_PIN, HI_GPIO_VALUE1);
}

void beep_off(void)
{
    hi_gpio_set_ouput_val(BEEP_PIN, HI_GPIO_VALUE0);
}

// 初始化蜂鸣器
void beep_init(void)
{

    hi_gpio_init();
    hi_io_set_func(BEEP_PIN, HI_IO_FUNC_GPIO_14_GPIO);
    hi_gpio_set_dir(BEEP_PIN, HI_GPIO_DIR_OUT);
    beep_off(); // 初始状态关闭蜂鸣器
}

void MODULE_Task(void)
{
    uint8_t i = 0;
    uint16_t adc_value = 0;

    led_init(); // LED初始化
    adc5_init();
    beep_init(); // 蜂鸣器初始化

    while (1) 
    {
        i++;
        if (i % 50 == 0)
        {
            adc_value = get_adc5_value();
            printf("adc_value=%d\r\n", adc_value);

            if (adc_value >= SMOKE_THRESHOLD) {
                // 烟雾浓度达到阈值，触发蜂鸣器
                beep_on();       
            } else {
                // 烟雾浓度低于阈值，关闭蜂鸣器
                beep_off();
            }
        }
        usleep(10 * 100);
    }
}


// 任务创建
void module_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "ModuleTask";            // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    MODULE_Task_ID = osThreadNew((osThreadFunc_t)MODULE_Task, NULL, &taskOptions); // 创建任务1
    if (MODULE_Task_ID != NULL)
    {
        printf("ID = %d, Create MODULE_Task_ID is OK!\n", MODULE_Task_ID);
    }
}
static void template_demo(void)
{
    printf("普中-Hi3861开发板--烟雾传感器模块实验\r\n");
    module_task_create();
    adc5_init();
    beep_init();
    led_init();
    
}
SYS_RUN(template_demo);




