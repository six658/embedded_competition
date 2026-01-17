/**
 * @file main.c
 * @brief BLE RGB数据传输测试程序 (集成菜单系统版本 + SLE支持)
 */
#include "cmsis_os2.h"
#include "pinctrl.h"
#include "soc_osal.h"
#include "osal_debug.h"
#include "app_init.h"
#include "watchdog.h"
#include "hal_gpio.h"
#include "ble_rgb_display.h"
#include "sle_rgb_receiver.h"
#include "oled_driver.h"
#include "oledfont.h"
#include "key_test.h"
#include "menu_app.h"
#include "tb6612.h"
#include <stdio.h>
#include <string.h>

#define TEST_TASK_STACK_SIZE        0x4000
#define TEST_TASK_PRIO              17

void BleRgbTestTask(void *argument);
void bt_rgb_main(void);

void BleRgbTestTask(void *argument) {
    (void)argument;

    // --- 1. 硬件初始化 ---
    printf("\r\n🔧 初始化硬件组件...\r\n");
    
    // 初始化GPIO模块
    hal_gpio_init();
    printf("✅ GPIO模块初始化完成\r\n");
    
    // 初始化按键模块
    printf("🔘 初始化按键模块...\r\n");
    errcode_t key_ret = key_test_init();
    if (key_ret != ERRCODE_SUCC) {
        printf("❌ 按键模块初始化失败! 错误码: %d\r\n", key_ret);
        printf("🔄 程序将继续运行以便调试...\r\n");
    } else {
        printf("✅ 按键模块初始化完成\r\n");
    }
    
    // 初始化看门狗
    uapi_watchdog_init(5000);
    printf("✅ 看门狗初始化完成 (5秒超时)\r\n");
    
    // 初始化电机驱动
    printf("🔧 初始化电机驱动...\r\n");
    MotorDriverInit();
    printf("✅ 电机驱动初始化完成\r\n");
    
    // 初始化OLED屏幕
    printf("📺 初始化OLED屏幕...\r\n");
    OLED_Init();
    OLED_Clear();
    printf("✅ OLED屏幕初始化完成\r\n");
    
    // --- 2. 初始化BLE RGB显示模块 ---
    printf("🔗 初始化BLE RGB模块...\r\n");
    errcode_t ret = ble_rgb_display_init();
    if (ret != ERRCODE_SUCC) {
        printf("❌ BLE RGB模块初始化失败! 错误码: %d\r\n", ret);
        printf("🔄 程序将继续运行以便调试...\r\n");
    }
    
    // --- 3. 启动蓝牙广播 ---
    printf("📡 启动蓝牙广播...\r\n");
    ret = ble_rgb_display_start_adv();
    if (ret != ERRCODE_SUCC) {
        printf("❌ 蓝牙广播启动失败! 错误码: %d\r\n", ret);
    }
    
    printf("\r\n🎯 开始菜单系统\r\n");
    printf("📋 使用说明:\r\n");
    printf("   - 使用上下键选择菜单项\r\n");
    printf("   - 使用OK键确认选择\r\n");
    printf("   - 使用BACK键返回上级菜单\r\n");
    printf("   - 蓝牙模式：接收小程序发送的RGB数据\r\n");
    printf("   - SLE模式：接收其他板子通过SLE传输的RGB数据\r\n");
    printf("   - 在RGB模式下按OK键可控制电机\r\n\r\n");
    
    // 显示初始化完成信息
    OLED_Clear();
    OLED_ShowString(0, 0, "WS63 Menu System", Font_7x10, 1);
    OLED_ShowString(0, 12, "Initializing...", Font_6x8, 1);
    OLED_ShowString(0, 24, "Press any key", Font_6x8, 1);
    OLED_ShowString(0, 36, "to start menu", Font_6x8, 1);
    OLED_Refresh();
    
    // 等待任意按键按下
    while(1) {
        for (int i = 0; i < KT_ID_MAX; i++) {
            if (key_get_event((KT_ID_t)i) == KT_EVENT_CLICK) {
                key_clear_events(); // 清除按键事件
                osDelay(50); // 按键防抖延迟
                goto start_menu;
            }
        }
        osDelay(20);
    }
    
start_menu:
    // --- 4. 启动菜单系统 ---
    Menu_RunMainMenu();
}



void bt_rgb_main(void) {
    printf("\r\n");
    printf("🚀================================================🚀\r\n");
    printf("🎨    WS63 多协议RGB传输测试程序 启动中...     🎨\r\n");
    printf("📱    集成菜单系统 + BLE&SLE RGB显示           📱\r\n");
    printf("🔧    支持按键操作和实时RGB数据显示            🔧\r\n");
    printf("🚀================================================🚀\r\n");
    printf("\r\n");
    
    printf("📋 程序信息:\r\n");
    printf("   - 任务栈大小: %d 字节\r\n", TEST_TASK_STACK_SIZE);
    printf("   - 任务优先级: %d\r\n", TEST_TASK_PRIO);
    printf("   - 支持协议: BLE + SLE\r\n");
    printf("   - BLE数据格式: 'RGB:255,128,64'\r\n");
    printf("   - SLE数据格式: 二进制RGB数据包\r\n");
    printf("   - 蓝牙服务UUID: 0000FFE0-0000-1000-8000-00805F9B34FB\r\n");
    printf("   - SLE服务UUID: 0xABCD\r\n");
    printf("   - 实现: 真实WS63 BLE&SLE协议栈 + 菜单系统 + OLED显示\r\n");
    printf("   - OLED分辨率: 128x64\r\n");
    printf("   - 按键支持: UP/DOWN/OK/BACK\r\n");
    printf("   - 电机控制: 支持3路PWM电机控制\r\n\r\n");
    
    osThreadAttr_t attr = {
        .name = "BleRgbTestTask",
        .stack_size = TEST_TASK_STACK_SIZE,
        .priority = (osPriority_t)TEST_TASK_PRIO,
    };
    
    if (osThreadNew((osThreadFunc_t)BleRgbTestTask, NULL, &attr) == NULL) {
        printf("❌ [主程序] 创建BLE RGB测试任务失败!\r\n");
        printf("🔄 系统可能内存不足或配置错误\r\n");
    } else {
        printf("✅ [主程序] BLE RGB测试任务创建成功!\r\n");
        printf("🎯 任务开始运行，菜单系统已启动...\r\n\r\n");
    }
}

app_run(bt_rgb_main); 