/*
 * Copyright (c) 2024 Beijing HuaQingYuanJian Education Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include"led.h"
#include "stdio.h"
#include "string.h"
#include "soc_osal.h"
#include "securec.h"
#include "cmsis_os2.h"
#include "bsp_ili9341_4line.h"
#include "app_init.h"
#include "lvgl.h"                  // LVGL头文件
#include "lv_port_disp.h"          // LVGL显示驱动
#include "timer.h"                 // 定时器头文件
#include "lv_port_indev.h"         // 输入设备支持
#include "gui_guider.h"            // UI配置
#include "events_init.h"           // 事件初始化
#include "sht30.h"                 // SHT30传感器头文件
#include "events_init.h"
// 任务和定时器句柄
osThreadId_t task1_ID;
static timer_handle_t lv_tick_timer = 0;

// 温度相关变量（double类型，匹配get_temperature返回值）
double Temperatur = 0.0;          // 存储温度值
bool Temperature_Flag = 0;        // 温度更新标志

// LVGL UI对象
lv_ui guider_ui;

// 配置参数
#define TASK_DELAY_TIME 10                // 任务延时（ms）
#define LVGL_TICK_PERIOD_US 1000          // LVGL心跳周期（1ms）
#define LVGL_TIMER_INDEX 1                // 定时器编号
#define LVGL_TIMER_IRQN 29                // 定时器中断号
#define LVGL_TIMER_PRIO 3                 // 定时器优先级
#define LV_TIMER_HANDLER_PERIOD 5         // LVGL任务处理周期（5ms）
#define TEMP_READ_INTERVAL 200            // 温度读取间隔（10ms*200=2000ms）

// LVGL心跳定时器回调（1ms触发一次）
static void lv_tick_callback(uintptr_t data)
{
    (void)data;
    lv_tick_inc(1);                     // 递增LVGL时间戳
    uapi_timer_start(lv_tick_timer, LVGL_TICK_PERIOD_US, lv_tick_callback, 0);
}

// 初始化LVGL心跳定时器
static void init_lvgl_tick_timer(void)
{
    errcode_t ret;
    
    uapi_timer_init();                   // 初始化定时器模块
    ret = uapi_timer_adapter(LVGL_TIMER_INDEX, LVGL_TIMER_IRQN, LVGL_TIMER_PRIO);
    if (ret != 0) {
        osal_printk("LVGL定时器适配器配置失败！错误码: %d\n", ret);
        return;
    }
    
    ret = uapi_timer_create(LVGL_TIMER_INDEX, &lv_tick_timer);
    if (ret != 0) {
        osal_printk("LVGL定时器创建失败！错误码: %d\n", ret);
        return;
    }
    
    ret = uapi_timer_start(lv_tick_timer, LVGL_TICK_PERIOD_US, lv_tick_callback, 0);
    if (ret != 0) {
        osal_printk("LVGL定时器启动失败！错误码: %d\n", ret);
        return;
    }
    osal_printk("LVGL心跳定时器初始化完成\n");
}

// 温度读取函数（假设已实现，返回double类型）


// 主任务（初始化+循环处理）
void Task1(void)
{
    osDelay(TASK_DELAY_TIME);
    
    // 初始化硬件
    app_spi_init_pin();                  // 初始化SPI引脚
    app_spi_master_init_config();        // 配置SPI主机
                        // 初始化SHT30传感器（关键：确保传感器就绪）
    
    // 初始化LVGL
    lv_init();
    lv_port_disp_init();                 // 初始化显示驱动
    lv_port_indev_init();                // 初始化输入设备（如触摸）
    
    // 初始化LVGL心跳定时器
    init_lvgl_tick_timer();
    
    // 初始化UI
    setup_ui(&guider_ui);                // 创建UI元素
    events_init(&guider_ui);             // 初始化UI事件
    lv_obj_invalidate(lv_scr_act());     // 强制刷新屏幕
    
    osal_printk("1111111111...\n");
    
    // 循环计数器
    uint8_t lvgl_timer_counter = 0;      // LVGL任务计数器
    uint16_t temp_read_counter = 0;      // 温度读取计数器
    
    // 主循环
    while (1) {
        // 每5ms处理一次LVGL任务
        if (lvgl_timer_counter++ >= LV_TIMER_HANDLER_PERIOD) {
            lv_timer_handler();          // 处理LVGL定时器和动画
            lvgl_timer_counter = 0;
        }
        
        // 每2秒读取一次温度（2000ms）
        if (temp_read_counter++ >= TEMP_READ_INTERVAL) {
            Temperatur = get_temperature();  // 读取温度（double类型）
            Temperature_Flag = 1;            // 标记温度已更新
            
            // 格式化温度为字符串（保留1位小数，适配double）
            char temp_str[20];
            snprintf(temp_str, sizeof(temp_str), "%.1lf°C", Temperatur);
            
            // 更新UI标签（假设标签名为screen_label_1，需与UI设计一致）
            lv_label_set_text(guider_ui.screen_label_1, temp_str);
           
            // 打印调试信息
            osal_printk("TENOMM: %.1lf°C\n", Temperatur);
            
            temp_read_counter = 0;           // 重置计数器
        }
        if (light_switch_state == 1)
         {  led_init();
                led_on();  // 打开LED
        } 
        else {
            led_init();
            led_off(); // 关闭LED
        }
        osDelay(TASK_DELAY_TIME);        // 延时10ms，降低CPU占用
    }
}

// 创建主任务
static void base_lcd_demo(void)
{
    printf("进入LCD演示程序...\n");

    osThreadAttr_t attr = {
        .name = "Task1",
        .stack_size = 0x5000,            // 任务栈大小
        .priority = osPriorityNormal     // 任务优先级
    };

    // 创建主任务
    task1_ID = osThreadNew((osThreadFunc_t)Task1, NULL, &attr);
    if (task1_ID != NULL) {
        printf("任务创建成功，ID: %d\n", task1_ID);
    } else {
        printf("任务创建失败！\n");
    }
}

// 启动应用
app_run(base_lcd_demo);