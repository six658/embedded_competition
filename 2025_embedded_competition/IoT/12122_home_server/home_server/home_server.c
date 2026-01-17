#include <stdio.h>
#include "string.h"
#include "soc_osal.h"
#include "i2c.h"
#include "securec.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include <stdbool.h>
#include <stdint.h>
#include "bsp/sht20.h"
#include "bsp/ap3216.h"
#include "bsp/sgp30.h"
#include "bsp/bsp_init.h"
#include "bsp/mqtt.h"
#include "bsp/wifi_connect.h"
#include "bsp/mqtt.h"
#include "bsp/ssd1306.h"
#include "bsp/bmps.h"
#include "app_init.h"
#include "watchdog.h"

#define smartTemp 1  // 启用智能温度显示功能

osThreadId_t task1_ID; // 任务1
osThreadId_t task2_ID; // 任务2
osThreadId_t task3_ID; // 任务3
osThreadId_t task4_ID; // 任务4
osThreadId_t task5_ID; // OLED显示任务

char g_response_buf[] =
    "{\"result_code\": 0,\"response_name\": \"beep\",\"paras\": {\"result\": \"success\"}}"; // 响应json
char g_buffer[1024] = {0}; // 发布数据缓冲区

#define DELAY_TIME_MS 100
// #define TASK_DELAY_TIME 2000

void sensor_collect_task(void *argument)
{
    unused(argument);
    // 等待显示任务初始化完成，若未完成则每隔 100 个时间单位检查一次

    while (1) {
        // 调用 SHT20_ReadData 函数读取温度和湿度数据
        SHT20_ReadData(&sys_msg_data.temperature, &sys_msg_data.humidity);
        // 调用 AP3216C_ReadData 函数读取红外、环境光和接近感应数据
        AP3216C_ReadData(&sys_msg_data.irData, &sys_msg_data.alsData, &sys_msg_data.psData);
        // 调用 SGP30_ReadData 函数读取TVOC和CO2数据
        //  mqtt_report_tvoc_data();
        SGP30_ReadData(&sys_msg_data.CO2, &sys_msg_data.TVOC);
        // 根据环境数据与阈值比较结果设置外设状态
        sys_msg_data.AC = (sys_msg_data.temperature > sys_msg_data.threshold_value.temp_threshold_value ? 1 : 0);
        sys_msg_data.is_Body = (sys_msg_data.psData > sys_msg_data.threshold_value.ps_threshold_value ? 1 : 0);
        sys_msg_data.lamp = (sys_msg_data.alsData < sys_msg_data.threshold_value.als_threshold_value ? 1 : 0);
        sys_msg_data.fg = (sys_msg_data.TVOC > sys_msg_data.threshold_value.TVOC_threshold_value ? 1 : 0);
        if (sys_msg_data.smartControl_flag==1) { // 自动控制模式
            if (sys_msg_data.fg) {
                BEEP_ON();
                FAN1_ON();
                sys_msg_data.beep_status = 1;
            } else {
                BEEP_OFF();
                FAN1_OFF();
                sys_msg_data.beep_status = 0;
            }
        //     // 当光照强度小于阈值，开启LED灯
            if (sys_msg_data.lamp){
                LED_ON();
                sys_msg_data.lamp_state = 1;
            }else{
                LED_OFF();
                sys_msg_data.lamp_state = 0;
            }
             if (sys_msg_data.AC){
                FAN2_ON();
                sys_msg_data.AC_Status = 1;
            }else{
                FAN2_OFF();
                sys_msg_data.AC_Status = 0;
            }
        //  else {
        //     // 开启任务锁，防止线程共用资源
        //     osKernelLock();
        //     // 按键按下后，改变按键状态，并控制风扇
        //     if (sys_msg_data.touch_key) {
        //         // LCD_DrawPicture(212, 143, 280, 211, (uint8_t *)gImage_keyon);
        //         sys_msg_data.fanStatus = 1;
        //     } else {
        //         // LCD_DrawPicture(212, 143, 280, 211, (uint8_t *)gImage_keyoff);
        //         sys_msg_data.fanStatus = 0;
        //     }
        //     osKernelUnlock();
        }

        osal_mdelay(100);
    }
}
void mqtt_report_task(void *argument)
{
    unused(argument);
    while (1) { // 响应平台命令部分
        if (g_cmdFlag) {
            sprintf(g_buffer, MQTT_CLIENT_RESPONSE, g_response_id);
            // 设备响应命令
            mqtt_publish(g_buffer, g_response_buf);
            g_cmdFlag = 0;
            memset(g_response_id, 0, sizeof(g_response_id) / sizeof(g_response_id[0]));
        }
        osDelay(20);
    }
}
void recv_task(void *argument)
{
    unused(argument);
    while (1) {
        if (uart2_recv.recv_flag) {
            recv_uart_hex();
        }
        osal_msleep(2);
    }
}

void oled_display_task(void *argument)
{
    unused(argument);
    
    // 优化：使用更紧凑的数据结构
    typedef struct {
        uint8_t display_mode : 1;     // 0: 温度, 1: 湿度 (位域节省内存)
        uint8_t initialized : 1;      // OLED初始化状态
        uint8_t error_count : 4;      // 错误计数 (最大15)
        uint8_t low_power_mode : 1;   // 低功耗模式
        uint8_t reserved : 1;         // 保留位
    } oled_state_t;
    
    static oled_state_t state = {0};
    static float last_temp = -999.0f;    // 缓存上次显示的温度
    static float last_humi = -999.0f;    // 缓存上次显示的湿度
    static uint32_t idle_cycles = 0;     // 空闲周期计数
    
    const uint8_t MAX_ERRORS = 3;
    const float TEMP_THRESHOLD = 0.5f;   // 温度变化阈值
    const float HUMI_THRESHOLD = 1.0f;   // 湿度变化阈值
    const uint32_t LOW_POWER_THRESHOLD = 15; // 10个周期后进入低功耗
    // 等待其他任务初始化完成
    osDelay(1000);
    
    // OLED初始化（仅在需要时打印日志）
    if (!state.initialized) {
        if (SSD1306_Init() == 0) {
            SSD1306_CLS();
            state.initialized = 1;
            state.error_count = 0;
            printf("[OLED] Init OK\r\n");  // 简化日志输出
        } else {
            osDelay(1000);
            return;
        }
    }
    
    while (1) {
        // 快速错误检查和恢复
        if (!state.initialized) {
            if (SSD1306_Init() == 0) {
                SSD1306_CLS();
                state.initialized = 1;
                state.error_count = 0;
            } else {
                if (++state.error_count >= MAX_ERRORS) {
                    printf("[OLED] Max errors, suspend\r\n");
                    osThreadSuspend(osThreadGetId());
                }
                osDelay(2000);
                continue;
            }
        }
        
        // 优化：快速数据有效性检查（减少浮点比较）
        if ((sys_msg_data.temperature < -40.0f) | (sys_msg_data.temperature > 85.0f) |
            (sys_msg_data.humidity < 0.0f) | (sys_msg_data.humidity > 100.0f)) {
            osDelay(1000);
            continue;
        }
        
        // 数据变化检测：只在数据显著变化时更新显示
        bool need_update = false;
        float current_temp = sys_msg_data.temperature;
        float current_humi = sys_msg_data.humidity;
        
        if (state.display_mode == 0) {
            // 检查温度是否需要更新
            if ((last_temp == -999.0f) || 
                (current_temp - last_temp > TEMP_THRESHOLD) || 
                (last_temp - current_temp > TEMP_THRESHOLD)) {
                need_update = true;
                last_temp = current_temp;
            }
        } else {
            // 检查湿度是否需要更新
            if ((last_humi == -999.0f) || 
                (current_humi - last_humi > HUMI_THRESHOLD) || 
                (last_humi - current_humi > HUMI_THRESHOLD)) {
                need_update = true;
                last_humi = current_humi;
            }
        }
        
        // 低功耗模式管理
        if (!need_update) {
            idle_cycles++;
            if (idle_cycles > LOW_POWER_THRESHOLD && !state.low_power_mode) {
                state.low_power_mode = 1;
                // 可以在这里降低显示亮度或关闭背光
                printf("[OLED] Low power mode\r\n");
            }
        } else {
            if (state.low_power_mode) {
                state.low_power_mode = 0;
                idle_cycles = 0;
                // 恢复正常显示亮度
            }
        }
        // 只在需要时更新显示（节省I2C带宽和CPU）
        if (need_update || (idle_cycles == 0)) {
            if (state.display_mode == 0) {
                show_temp_page(current_temp);
                state.display_mode = 1;
            } else {
                show_humi_page(current_humi);
                state.display_mode = 0;
            }
            idle_cycles = 0;
        }
        
        // 动态延时：低功耗模式下延长延时
        uint32_t delay_time = state.low_power_mode ? 5000 : 3000;
        osDelay(delay_time);
    }
}
void main_task(void *argument)
{
    unused(argument);
    // OLED初始化已移至oled_display_task中，提高模块化
    printf("[MAIN] Initializing sensors...\r\n");
    
    SHT20_Init();
    osDelay(50);
    AP3216C_Init();
    SGP30_Init();
    if (wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD) == ERRCODE_SUCC) {
        printf("wifi connect success.\r\n");
    } else {
        return;
    }
     osDelay(200);
    mqtt_connect();
    printf("[MAIN] All sensors initialized successfully\r\n");
}
void my_peripheral_init(void)
{
    user_led_init();
    user_beep_init();    
    user_fan_init();      
    app_uart_init_config();  // 串口初始化
    sys_msg_data.threshold_value.als_threshold_value = 100;
    sys_msg_data.threshold_value.ps_threshold_value = 30;
    sys_msg_data.threshold_value.temp_threshold_value = 30.0;
    sys_msg_data.threshold_value.TVOC_threshold_value = 1000;
    uapi_watchdog_disable(); // 关闭看门狗 
}
static void home_server(void)
{
    printf("Enter home_server()!\r\n");    
    my_peripheral_init();
    osThreadAttr_t attr;
    // Task1: 初始化任务 - 高优先级
    attr.name = "init_task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x1000;
    attr.priority = osPriorityHigh;
    task1_ID = osThreadNew((osThreadFunc_t)main_task, NULL, &attr);
    if (task1_ID != NULL) {
        printf("ID = %d, Create task1_ID is OK!\r\n", task1_ID);
    }
    
    // Task2: MQTT通信任务 - 普通优先级，可与其他任务并发
    attr.name = "mqtt_task";
    attr.stack_size = 0x2000;
    attr.priority = osPriorityNormal;
    task2_ID = osThreadNew((osThreadFunc_t)mqtt_report_task, NULL, &attr);
    if (task2_ID != NULL) {
        printf("ID = %d, Create task2_ID is OK!\r\n", task2_ID);
    }
    
    // Task3: 串口接收任务 - 普通优先级，可与其他任务并发
    attr.name = "recv_task";
    attr.stack_size = 0x800;
    attr.priority = osPriorityNormal;
    task3_ID = osThreadNew((osThreadFunc_t)recv_task, NULL, &attr);
    if (task3_ID != NULL) {
        printf("ID = %d, Create task3_ID is OK!\r\n", task3_ID);
    }
    
    // Task4: 传感器采集任务 - 普通优先级，可与其他任务并发
    attr.name = "sensor_task";
    attr.stack_size = 0x1500;
    attr.priority = osPriorityNormal;
    task4_ID = osThreadNew((osThreadFunc_t)sensor_collect_task, NULL, &attr);
    if (task4_ID != NULL) {
        printf("ID = %d, Create task4_ID is OK!\r\n", task4_ID);
    }
    
    // Task5: OLED显示任务 - 高优先级，资源优化版本
    attr.name = "display_task";
    attr.stack_size = 0x1000;  // 优化后减少栈空间使用
    attr.priority = osPriorityHigh;  // 保持高优先级不变
    task5_ID = osThreadNew((osThreadFunc_t)oled_display_task, NULL, &attr);
    if (task5_ID != NULL) {
        printf("ID = %d, Create task5_ID is OK!\r\n", task5_ID);
    }
}
app_run(home_server);