
/**
 ****************************************************************************************************
 * @file        template.c
 * @author      普中科技
 * @version     V1.0
 * @date        2024-06-05
 * @brief       OLED液晶显示实验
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
 * 实验现象：oled液晶显示字符信息
 *
 ****************************************************************************************************
 */

#include <stdio.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "bsp_led.h"
#include "bsp_oled.h"

#include "bsp_dht11.h"    

//LED任务
osThreadId_t LED_Task_ID; //led任务ID



void LED_Task(void)
{
   led_init();//LED初始化
    while (1) 
    {
        LED(1); 
        usleep(200*1000); //200ms
        LED(0);    
        usleep(200*1000); //200ms
    }
}
 //LED任务创建
void led_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "LEDTask";            // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    LED_Task_ID = osThreadNew((osThreadFunc_t)LED_Task, NULL, &taskOptions); // 创建任务1
    if (LED_Task_ID != NULL)
    {
        printf("ID = %d, Create LED_Task_ID is OK!\n", LED_Task_ID);
    }
}



osThreadId_t DHT11_OLED_Task_ID; // 任务 ID

//void DHT11_OLED_Task(void)
//{
    // uint8_t temperature = 0;
    // uint8_t humidity = 0;
    // char temp_str[10]; // 用于存储温度数据的字符串
    // char humi_str[10]; // 用于存储湿度数据的字符串
    // char blank_str[10]; // 声明 blank_str 变量，用于存储空白字符串

    // // 初始化空白字符串
    // for (int i = 0; i < sizeof(blank_str) - 1; i++) {
    //     blank_str[i] = ' ';
    // }
    // blank_str[sizeof(blank_str) - 1] = '\0';

    // // 初始化 OLED 屏幕
    // oled_init();
    // oled_clear();

    // // 显示固定的提示信息
    // oled_showfontHZ(0, 0, 0, 16, 1); // 空
    // oled_showfontHZ(17, 0, 1, 16, 1); // 气
    // oled_showfontHZ(34, 0, 2, 16, 1); // 温
    // oled_showfontHZ(51, 0, 3, 16, 1); // 度
    // oled_showfontHZ(0, 19, 0, 16, 1); // 空
    // oled_showfontHZ(17, 19, 1, 16, 1); // 气
    // oled_showfontHZ(34, 19, 4, 16, 1); // 湿
    // oled_showfontHZ(51, 19, 5, 16, 1); // 度
    // oled_showchar(68, 0, ':', 16, 1);
    // oled_showchar(68, 19, ':', 16, 1);

    // oled_refresh_gram();

//     while (1)
//     {
//         // 读取 DHT11 传感器数据
//         if (DHT11_Read_Data(&temperature, &humidity) == 0)
//         {
//             // 将温度和湿度数据转换为字符串
//             snprintf(temp_str, sizeof(temp_str), "%d", temperature);
//             snprintf(humi_str, sizeof(humi_str), "%d", humidity);

//             // 清除之前显示的温湿度数据区域，用空白字符串覆盖
//             oled_showstring(78, 0, 16, "blank_str" );
//             oled_showstring(78, 19, 16, "blank_str" );

//             // 显示新的温湿度数据
//             oled_showstring(78, 0, 16, "temp_str");
//             oled_showstring(78, 19, 16, "humi_str");

//             // 刷新 OLED 显示
//             oled_refresh_gram();
//         }
//         else
//         {
//             // 清除之前显示的温湿度数据区域，用空白字符串覆盖
//             oled_showstring(78, 0, 16, "blank_str");
//             oled_showstring(78, 19, 16,"blank_str");


//             oled_showstring(78, 0, 16, "Err");
//             oled_showstring(78, 19, 16, "Err");
//             oled_refresh_gram();
//         }

//         // 每 2 秒读取一次数据，DHT11 不建议读取过于频繁
//         usleep(2000 * 1000); 
//     }
// }


//控制任务
osThreadId_t OLED_Task_ID; //任务ID


void OLED_Task(void)
{
    oled_init();
    oled_clear();
    oled_showfontHZ(0, 0, 0, 16, 1); // 空
    oled_showfontHZ(17, 0, 1, 16, 1); // 气
    oled_showfontHZ(34, 0, 2, 16, 1); // 温
    oled_showfontHZ(51, 0, 3, 16, 1); // 度
    oled_showfontHZ(0, 19, 0, 16, 1); // 空
    oled_showfontHZ(17, 19, 1, 16, 1); // 气
    oled_showfontHZ(34, 19, 4, 16, 1); // 湿
    oled_showfontHZ(51, 19, 5, 16, 1); // 度
    oled_showchar(68, 0, ':', 16, 1);
    oled_showchar(68, 19, ':', 16, 1);
    //显示笑脸
     //oled_drawline(15, 10, 45,35,1);
     //oled_drawline(45, 35, 12,65,1);
     //oled_drawline(113, 10, 83,35,1);
     //oled_drawline(83, 35, 116,65,1);

    oled_refresh_gram();
    
    while (1) 
    {
        usleep(10*1000); //10ms
    }
}

//任务创建
void oled_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "oledTask";       // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    OLED_Task_ID = osThreadNew((osThreadFunc_t)OLED_Task, NULL, &taskOptions); // 创建任务
    if (OLED_Task_ID != NULL)
    {
        printf("ID = %d, Task Create OK!\n", OLED_Task_ID);
    }

}

/**
 * @description: 初始化并创建任务
 * @param {*}
 * @return {*}
 */
static void template_demo(void)
{
    printf("普中-Hi3861开发板--OLED液晶显示实验\r\n");
    led_task_create();
    oled_task_create();//任务创建
}
SYS_RUN(template_demo);
