/**
 * @file menu_app.c
 * @version 6.0 (Added SLE RGB Support)
 * @brief Defines the application-specific menus and their actions.
 */
#include "menu_app.h"
#include "oled_driver.h"
#include "key_test.h"
#include "cmsis_os2.h"
#include <string.h> 
#include "ble_rgb_display.h"
#include "sle_rgb_receiver.h"
#include "sle_common.h"
#include "sle_ssap_client.h"
#include "tb6612.h"

// --- 函数前向声明 ---
void Menu_RunSampleMenu(void);
void Menu_RunBluetoothMenu(void);
void Draw_MainMenu_Cursor(uint8_t y);

/**
 * @brief 主菜单函数 (支持2个选项：采样模式、蓝牙模式)
 */
void Menu_RunMainMenu(void) {
    uint8_t selected_index = 0; // 0: 采样模式, 1: 蓝牙模式
    uint8_t last_selected_index = 0xFF; // 用于检测选择变化
    uint8_t key_event = 0;

    // 初始化时清除所有按键事件
    key_clear_events();

    while (1) {
        // 1. 读取按键输入
        key_event = 0;
        for (int i = 0; i < KT_ID_MAX; i++) {
            if (key_get_event((KT_ID_t)i) == KT_EVENT_CLICK) {
                const char* key_name = key_get_name((KT_ID_t)i);
                if (strcmp(key_name, "UP") == 0)      key_event = 1;
                if (strcmp(key_name, "DOWN") == 0)    key_event = 2;
                if (strcmp(key_name, "OK") == 0)      key_event = 3;
            }
        }

        // 2. 处理状态更新
        if (key_event == 1) { // UP
            if (selected_index > 0) {
                selected_index--;
                // 只清除当前按键的事件，不清除其他按键
                key_clear_single_event(KT_ID_UP);
                // 等待按键完全释放
                while (key_is_pressed(KT_ID_UP)) {
                    osDelay(1);
                }
                osDelay(5); // 减少按键防抖延迟
            }
        } else if (key_event == 2) { // DOWN
            if (selected_index < 1) { // 修改：现在只有2个选项(0,1)
                selected_index++;
                // 只清除当前按键的事件，不清除其他按键
                key_clear_single_event(KT_ID_DOWN);
                // 等待按键完全释放
                while (key_is_pressed(KT_ID_DOWN)) {
                    osDelay(1);
                }
                osDelay(5); // 减少按键防抖延迟
            }
        } else if (key_event == 3) { // OK
            // 只清除当前按键的事件，不清除其他按键
            key_clear_single_event(KT_ID_OK);
            // 等待按键完全释放
            while (key_is_pressed(KT_ID_OK)) {
                osDelay(1);
            }
            osDelay(10); // 减少按键防抖延迟
            
            if (selected_index == 0) {
                Menu_RunSampleMenu();
            } else if (selected_index == 1) {
                Menu_RunBluetoothMenu();
            }
            
            // 子菜单返回后，重新初始化
            key_clear_events();
            last_selected_index = 0xFF; // 强制重新绘制
        }

        // 3. 绘制界面 (只在选择变化时重绘)
        if (selected_index != last_selected_index) {
            OLED_Clear();

            // 绘制中文选项
            OLED_ShowChinese(32, 4, 0, 1); // 采 (第一行：y=4)
            OLED_ShowChinese(48, 4, 1, 1); // 样
            OLED_ShowChinese(64, 4, 2, 1); // 模
            OLED_ShowChinese(80, 4, 3, 1); // 式

            OLED_ShowChinese(32, 26, 4, 1); // 蓝 (第二行：y=26)
            OLED_ShowChinese(48, 26, 5, 1); // 牙
            OLED_ShowChinese(64, 26, 2, 1); // 模
            OLED_ShowChinese(80, 26, 3, 1); // 式

            // 绘制光标
            if (selected_index == 0) {
                Draw_MainMenu_Cursor(0); // 第一行光标
            } else if (selected_index == 1) {
                Draw_MainMenu_Cursor(22); // 第二行光标
            }

            OLED_Refresh();
            last_selected_index = selected_index;
        }

        osDelay(10); // 减少刷新延迟，提高响应速度
    }
}

/**
 * @brief 为中文主菜单绘制一个简单的边框光标
 * @param y 光标矩形的顶部 Y 坐标
 */
void Draw_MainMenu_Cursor(uint8_t y) {
    uint8_t width = 128;
    uint8_t height = 24;
    
    // 绘制上边框
    for (int col = 0; col < width; col++) {
        uint8_t page = y / 8;
        uint8_t bit_pos = y % 8;
        g_oled_gram[col][page] |= (1 << bit_pos);
    }
    
    // 绘制下边框
    for (int col = 0; col < width; col++) {
        uint8_t page = (y + height - 1) / 8;
        uint8_t bit_pos = (y + height - 1) % 8;
        g_oled_gram[col][page] |= (1 << bit_pos);
    }
    
    // 绘制左边框
    for (int row = y; row < y + height; row++) {
        uint8_t page = row / 8;
        uint8_t bit_pos = row % 8;
        g_oled_gram[0][page] |= (1 << bit_pos);
    }
    
    // 绘制右边框
    for (int row = y; row < y + height; row++) {
        uint8_t page = row / 8;
        uint8_t bit_pos = row % 8;
        g_oled_gram[width - 1][page] |= (1 << bit_pos);
    }
}

// --- 子菜单实现 (已使用中文) ---

void Menu_RunSampleMenu(void) {
    // 静态变量，用于保存上一次的RGB值，防止屏幕闪烁
    static sle_rgb_data_packet_t rgb_data = {0, 0, 0, 0, 0, 0};
    static bool sle_initialized = false;
    
    // 临时变量，用于从SLE模块获取新数据
    sle_rgb_data_packet_t new_rgb_data;
    
    printf("\r\n🚀 进入RGB采样模式...\r\n");
    
    // 初始化SLE接收器(只初始化一次)
    if (!sle_initialized) {
        printf("[采样菜单] 🔧 初始化SLE RGB接收器...\r\n");
        errcode_t ret = sle_rgb_receiver_init();
        if (ret == ERRCODE_SUCC) {
            sle_initialized = true;
            printf("[采样菜单] ✅ SLE RGB接收器初始化成功\r\n");
            
            // 启动SLE接收功能
            ret = sle_rgb_receiver_start();
            if (ret != ERRCODE_SUCC) {
                printf("[采样菜单] ❌ SLE RGB接收功能启动失败\r\n");
            }
        } else {
            printf("[采样菜单] ❌ SLE RGB接收器初始化失败\r\n");
        }
    } else {
        // 如果已经初始化，重新启动接收
        printf("[采样菜单] 🔄 重新启动SLE RGB接收功能...\r\n");
        sle_rgb_receiver_start();
    }

    // 进入子菜单的循环
    while(1) {
        // --- 1. 获取动态数据 ---
        // 检查是否有新的RGB数据包，如果有，则更新静态变量
        if (sle_rgb_receiver_get_latest_rgb(&new_rgb_data)) {
            rgb_data = new_rgb_data;
            printf("[采样菜单] 📦 收到新的RGB数据: R=%d, G=%d, B=%d\r\n", 
                   rgb_data.red, rgb_data.green, rgb_data.blue);
        }
        
        // 获取当前SLE连接状态
        sle_rgb_receiver_state_t sle_state = sle_rgb_receiver_get_state();

        // --- 2. 绘制UI界面 ---
        OLED_Clear();

        // 绘制标题: "RGB采样"
        OLED_ShowString(32, 0, "RGB", Font_7x10, 1);
        OLED_ShowChinese(56, 0, 0, 1); // 采
        OLED_ShowChinese(72, 0, 1, 1); // 样

        // 绘制状态标签和数据
        OLED_ShowChinese(4, 16, 15, 1); // 状
        OLED_ShowChinese(20, 16, 16, 1); // 态
        OLED_ShowString(36,16,":",Font_7x10,1);
        
        // 根据SLE状态显示不同信息
        switch(sle_state) {
            case SLE_RGB_STATE_IDLE:
                OLED_ShowString(44, 16, "IDLE", Font_6x8, 1);
                break;
            case SLE_RGB_STATE_SCANNING:
                OLED_ShowString(44, 16, "SCAN", Font_6x8, 1);
                break;
            case SLE_RGB_STATE_CONNECTING:
                OLED_ShowString(44, 16, "CONN", Font_6x8, 1);
                break;
            case SLE_RGB_STATE_CONNECTED:
                OLED_ShowChinese(44,16,17,1);//已
                OLED_ShowChinese(60,16,18,1);//连
                OLED_ShowChinese(76,16,19,1);//接
                break;
            case SLE_RGB_STATE_RECEIVING:
                OLED_ShowString(44, 16, "RECV", Font_6x8, 1);
                break;
            default:
                OLED_ShowString(44, 16, "UNK", Font_6x8, 1);
                break;
        }
        
        // 绘制RGB数值
        OLED_ShowString(4, 28, "R:", Font_7x10, 1);
        OLED_ShowNum(20, 28, rgb_data.red, 3, Font_7x10, 1);

        OLED_ShowString(4, 38, "G:", Font_7x10, 1);
        OLED_ShowNum(20, 38, rgb_data.green, 3, Font_7x10, 1);
        
        OLED_ShowString(4, 48, "B:", Font_7x10, 1);
        OLED_ShowNum(20, 48, rgb_data.blue, 3, Font_7x10, 1);
        
        OLED_Refresh();
    
        // --- 3. 处理输入 ---
        // 处理按键事件
        for (int i = 0; i < KT_ID_MAX; i++) {
            if (key_get_event((KT_ID_t)i) == KT_EVENT_CLICK) {
                const char* key_name = key_get_name((KT_ID_t)i);
                
                if (strcmp(key_name, "BACK") == 0) {
                    key_clear_single_event(KT_ID_BACK); // 只清除BACK按键事件
                    // 等待按键完全释放
                    while (key_is_pressed(KT_ID_BACK)) {
                        osDelay(1);
                    }
                    osDelay(5); // 减少延迟
                    
                    // 停止SLE接收功能
                    printf("[采样菜单] 🛑 停止SLE RGB接收功能...\r\n");
                    sle_rgb_receiver_stop();
                    
                    return; // 退出函数，返回主菜单
                } else if (strcmp(key_name, "OK") == 0) {
                    // 确认键：手动连接功能
                    key_clear_single_event(KT_ID_OK); // 只清除OK按键事件
                    // 等待按键完全释放
                    while (key_is_pressed(KT_ID_OK)) {
                        osDelay(1);
                    }
                    osDelay(5); // 减少延迟
                    
                    printf("[采样菜单] 🔗 手动连接功能...\r\n");
                    
                    // 显示手动连接提示
                    OLED_Clear();
                    OLED_ShowString(0, 0, "Manual Connect", Font_6x8, 1);
                    OLED_ShowString(0, 16, "Press OK to connect", Font_6x8, 1);
                    OLED_ShowString(0, 32, "Press BACK to cancel", Font_6x8, 1);
                    OLED_Refresh();
                    
                    // 等待用户确认
                    bool waiting_for_confirm = true;
                    while (waiting_for_confirm) {
                        for (int j = 0; j < KT_ID_MAX; j++) {
                            if (key_get_event((KT_ID_t)j) == KT_EVENT_CLICK) {
                                const char* confirm_key = key_get_name((KT_ID_t)j);
                                
                                if (strcmp(confirm_key, "OK") == 0) {
                                    key_clear_single_event(KT_ID_OK);
                                    while (key_is_pressed(KT_ID_OK)) {
                                        osDelay(1);
                                    }
                                    osDelay(5);
                                    
                                    // 尝试连接服务器地址
                                    sle_addr_t server_addr = {0};
                                    server_addr.type = 0;
                                    // 设置正确的服务器地址：11:22:33:44:55:66
                                    server_addr.addr[0] = 0x11;
                                    server_addr.addr[1] = 0x22;
                                    server_addr.addr[2] = 0x33;
                                    server_addr.addr[3] = 0x44;
                                    server_addr.addr[4] = 0x55;
                                    server_addr.addr[5] = 0x66;
                                    
                                    printf("[采样菜单] 🔗 尝试手动连接服务器地址: 11:22:33:44:55:66\r\n");
                                    errcode_t conn_result = sle_rgb_receiver_manual_connect(&server_addr);
                                    printf("[采样菜单] 🔗 手动连接结果: %d\r\n", conn_result);
                                    
                                    waiting_for_confirm = false;
                                } else if (strcmp(confirm_key, "BACK") == 0) {
                                    key_clear_single_event(KT_ID_BACK);
                                    while (key_is_pressed(KT_ID_BACK)) {
                                        osDelay(1);
                                    }
                                    osDelay(5);
                                    printf("[采样菜单] ❌ 取消手动连接\r\n");
                                    waiting_for_confirm = false;
                                }
                            }
                        }
                        osDelay(10);
                    }
                } else if (strcmp(key_name, "UP") == 0) {
                    // UP键：重新扫描SLE设备
                    key_clear_single_event(KT_ID_UP);
                    while (key_is_pressed(KT_ID_UP)) {
                        osDelay(1);
                    }
                    osDelay(5);
                    
                    printf("[采样菜单] 🔄 手动重新扫描SLE设备...\r\n");
                    sle_rgb_receiver_rescan();
                } else if (strcmp(key_name, "DOWN") == 0) {
                    // DOWN键：重置统计信息
                    key_clear_single_event(KT_ID_DOWN);
                    while (key_is_pressed(KT_ID_DOWN)) {
                        osDelay(1);
                    }
                    osDelay(5);
                    
                    printf("[采样菜单] 📊 重置SLE统计信息...\r\n");
                    sle_rgb_receiver_reset_statistics();
                    // 清除显示的RGB数据
                    memset(&rgb_data, 0, sizeof(rgb_data));
                }
            }
        }
        
        osDelay(10); // 增加刷新延迟，减少按键重复触发
    }
}

void Menu_RunBluetoothMenu(void) {
    // 静态变量，用于保存上一次的RGB值，防止屏幕闪烁
    static rgb_data_packet_t rgb_data = {0, 0, 0, 0};
    
    // 临时变量，用于从BLE模块获取新数据
    rgb_data_packet_t new_rgb_data;

    // 进入子菜单的循环
    while(1) {
        // --- 1. 获取动态数据 ---
        // 检查是否有新的RGB数据包，如果有，则更新静态变量
        if (ble_rgb_display_get_last_rgb(&new_rgb_data)) {
            rgb_data = new_rgb_data;
        }
        
        // 获取当前蓝牙连接状态
        bool is_connected = ble_rgb_display_is_connected();

        // --- 2. 绘制UI界面 ---
        OLED_Clear();

        // 绘制标题: "蓝牙模式"
        OLED_ShowChinese(32, 0, 4, 1); // 蓝
        OLED_ShowChinese(48, 0, 5, 1); // 牙
        OLED_ShowChinese(64, 0, 2, 1); // 模
        OLED_ShowChinese(80, 0, 3, 1); // 式

        // 绘制状态标签和数据
        OLED_ShowChinese(4, 16, 15, 1); // 状
        OLED_ShowChinese(20, 16, 16, 1); // 态
        OLED_ShowString(36,16,":",Font_7x10,1);
        if (is_connected) {
            OLED_ShowChinese(44,16,17,1);//已
            OLED_ShowChinese(60,16,18,1);//连
            OLED_ShowChinese(76,16,19,1);//接
        } else {
            OLED_ShowChinese(44,16,20,1);//等
            OLED_ShowChinese(60,16,21,1);//待
            OLED_ShowChinese(76,16,18,1);//连
            OLED_ShowChinese(92,16,19,1);//接
        }
        
        // 绘制RGB数值
        OLED_ShowString(4, 32, "R:", Font_7x10, 1);
        OLED_ShowNum(20, 32, rgb_data.r, 3, Font_7x10, 1);

        OLED_ShowString(4, 42, "G:", Font_7x10, 1);
        OLED_ShowNum(20, 42, rgb_data.g, 3, Font_7x10, 1);
        
        OLED_ShowString(4, 52, "B:", Font_7x10, 1);
        OLED_ShowNum(20, 52, rgb_data.b, 3, Font_7x10, 1);
        
        OLED_Refresh();
    
        // --- 3. 处理输入 ---
        // 处理按键事件
        for (int i = 0; i < KT_ID_MAX; i++) {
            if (key_get_event((KT_ID_t)i) == KT_EVENT_CLICK) {
                const char* key_name = key_get_name((KT_ID_t)i);
                
                if (strcmp(key_name, "BACK") == 0) {
                    key_clear_single_event(KT_ID_BACK); // 只清除BACK按键事件
                    // 等待按键完全释放
                    while (key_is_pressed(KT_ID_BACK)) {
                        osDelay(1);
                    }
                    osDelay(5); // 减少延迟
                    return; // 退出函数，返回主菜单
                } else if (strcmp(key_name, "OK") == 0) {
                    // 处理确定键：根据RGB值控制电机
                    key_clear_single_event(KT_ID_OK); // 只清除OK按键事件
                    // 等待按键完全释放
                    while (key_is_pressed(KT_ID_OK)) {
                        osDelay(1);
                    }
                    osDelay(5); // 减少延迟
                    
                    printf("\r\n🎯 检测到确定键按下，开始控制电机...\r\n");
                    printf("[电机控制] 当前RGB值: R=%d, G=%d, B=%d\r\n", rgb_data.r, rgb_data.g, rgb_data.b);
                    
                    // 根据RGB值控制对应电机
                    // R值控制电机1，G值控制电机2，B值控制电机3
                    if (rgb_data.r > 0) {
                        int motor1_volume = transformer(rgb_data.r);
                        printf("[电机控制] 🔴 启动电机A (红色): RGB值=%d, 转换后参数=%d\r\n", rgb_data.r, motor1_volume);
                        Choose(1, motor1_volume);
                    }
                    
                    if (rgb_data.g > 0) {
                        int motor2_volume = transformer(rgb_data.g);
                        printf("[电机控制] 🟢 启动电机B (绿色): RGB值=%d, 转换后参数=%d\r\n", rgb_data.g, motor2_volume);
                        Choose(2, motor2_volume);
                    }
                    
                    if (rgb_data.b > 0) {
                        int motor3_volume = transformer(rgb_data.b);
                        printf("[电机控制] 🔵 启动电机C (蓝色): RGB值=%d, 转换后参数=%d\r\n", rgb_data.b, motor3_volume);
                        Choose(3, motor3_volume);
                    }
                    
                    printf("[电机控制] ✅ 电机控制命令执行完成\r\n\r\n");
                }
            }
        }
        
        osDelay(10); // 增加刷新延迟，减少按键重复触发
    }
}

// SLE菜单功能已移到采样模式中，此函数已删除 