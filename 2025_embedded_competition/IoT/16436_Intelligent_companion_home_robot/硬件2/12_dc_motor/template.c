/**
 ****************************************************************************************************
 * @file        template.c
 * @author      普中科技
 * @version     V1.0
 * @date        2024-06-05
 * @brief       直流电机实验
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

 *
 ****************************************************************************************************
 */

#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "hi_gpio.h"
#include "hi_pwm.h"
#include "bsp_dc_motor.h"


// 控制任务
osThreadId_t DC_MOTOR_Task_ID; // 任务ID

// 任务函数
void DC_MOTOR_Task(void)
{

    while (1)
    {
        hi_gpio_init();
        // 控制电机
        car_go_forward();
        usleep(1000000);
        // car_go_backward();
        // usleep(1000000);
        // car_turn_left();
        // usleep(1000000);
        // car_turn_right();
        // usleep(1000000);
        // car_stop();
        // usleep(1000000);
    }
}



//蓝牙接收任务
// void bt_receive_task(void) {
//     char cmd;
//     while (1) {
//         // 从蓝牙接收数据，假设存在 hi_bt_receive 函数
//         if (hi_bt_receive(&cmd, 1) == 1) {
//             switch (cmd) {
//                 case 'F':  // 前进
//                     move_forward();
//                     break;
//                 case 'B':  // 后退
//                     move_backward();
//                     break;
//                 case 'L':  // 左转
//                     turn_left();
//                     break;
//                 case 'R':  // 右转
//                     turn_right();
//                     break;
//                 case 'S':  // 停止
//                     stop_all();
//                     break;
//                 default:
//                     break;
//             }
//         }
//         usleep(10000);
//     }
// }

// 任务创建
void dc_motor_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "dc_motorTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 2048;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级
    if (DC_MOTOR_Task_ID != NULL)
    {
        printf("ID = %d, Task Create OK!\n", DC_MOTOR_Task_ID);
    }
}

/**
 * @description: 初始化并创建任务
 * @param {*}
 * @return {*}
 */
static void template_demo(void)
{
    printf("普中-Hi3861开发板--直流电机实验\r\n");
    dc_motor_init();

    dc_motor_task_create();// 任务创建
}

SYS_RUN(template_demo);
