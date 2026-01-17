/*
smart_security.c

 * Copyright (c) 2023 Beijing HuaQing YuanJian Education Technology Co., Ltd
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

#include "stdio.h"
#include "string.h"
#include "soc_osal.h"
#include "securec.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "gpio.h"
#include "bsp/hal_bsp_ssd1306.h"
#include "bsp/bsp_init.h"
#include "bsp/hal_bsp_nfc.h"
#include "bsp/hal_bsp_nfc_to_wifi.h"
#include "bsp/hal_bsp_bmps.h"
#include "bsp/wifi_connect.h"
#include "bsp/mqtt.h"
#include "bsp/hal_bsp_ap3216.h"
#include "bsp/hal_bsp_sht20.h"
#include "bsp/voice_module.h"
#include "steam/steam_sensor.h"
#include "flame/flame_sensor.h"
#include "flame/smoke_sensor.h"
#include "bsp/hal_bsp_aw2013.h"
#include "bsp/servo.h"
#include "bsp/sle_server.h"
#include "bsp/sle_server_adv.h"
#include "app_init.h"
#include "osal_task.h"
#include "watchdog.h"


osThreadId_t Task1_ID;
osThreadId_t Task2_ID;
osThreadId_t Task3_ID;

#define PS_SENSOR_MAX 100 // 接近传感器(PS)的检测值
#define DEFAULT_TEMP_THRESHOLD 30.0f  // 默认温度阈值30°C
char g_response_buf[] =
    "{\"result_code\": 0,\"response_name\": \"beep\",\"paras\": {\"result\": \"success\"}}"; // 响应json

char g_buffer[512] = {0}; // 发布数据缓冲区

adc_scan_config_t config = {
    .type = 0, 
    .freq = 1, 
};

// ADC回调函数
void test_adc_callback(uint8_t ch, uint32_t *buffer, uint32_t length, bool *next)
{
    UNUSED(next);
    for (uint32_t i = 0; i < length; i++) 
    {
        if (ch == 2) { // 火焰传感器通道
            // printf("[Flame] ADC: %dmv\r\n", buffer[i]);
            set_last_flame_adc((uint16_t)buffer[i]);
        } else if (ch == 5) { // 烟雾传感器通道
            // printf("[Smoke] ADC: %dmv\r\n", buffer[i]);
            set_last_smoke_adc((uint16_t)buffer[i]);
        } else if (ch == 4) { // 水滴传感器通道
            // printf("[Steam] ADC: %dmv\r\n", buffer[i]);
            set_last_steam_adc((uint16_t)buffer[i]);
        }
    }
}

/**
 * @brief  传感器采集任务
 * @note
 * @retval None
 */
void sensor_collect_task(void *argument)
{
    char temp_str[20], humi_str[20];
    uint8_t last_is_Body = 2;  // 记录上次人体状态
    unused(argument);
    
    static int last_fire_status = 0;
    static int last_smoke_status = 0;
    
    // 初始化温度阈值
    sys_msg_data.temperatureThreshold = DEFAULT_TEMP_THRESHOLD;

    while (!mqtt_conn) {
        osDelay(100);
    }
    
    AP3216C_Init();
    AW2013_Init();

    while(1){
        // 1. 读取温湿度数据
        if (SHT20_ReadData(&sys_msg_data.temperature, &sys_msg_data.humidity) == ERRCODE_SUCC) {
            sprintf(temp_str, "Temp:%.1f °C", sys_msg_data.temperature);
            sprintf(humi_str, "Humi:%.1f% %", sys_msg_data.humidity);
            
            // 高温预警逻辑
            if (sys_msg_data.temperature > sys_msg_data.temperatureThreshold) {
                set_fan(1); // 开启风扇
                sys_msg_data.fanStatus = 1;
            } else {
                set_fan(0); // 关闭风扇
                sys_msg_data.fanStatus = 0;
            }
        }
        
        

        // 2. 接近传感器逻辑
        uint16_t irData, alsData;
        AP3216C_ReadData(&irData, &alsData, &sys_msg_data.psData);
         // 逻辑判断 当接近传感器检测有物体接近的时候，表示有人靠近
        sys_msg_data.is_Body = (sys_msg_data.psData > PS_SENSOR_MAX ? 1 : 0);

        // 3.水滴传感器
        sys_msg_data.steam_adc = get_last_steam_adc();
        sys_msg_data.is_Steam = (sys_msg_data.steam_adc > STEAM_DETECT_THRESHOLD) ? 1 : 0;

        if (sys_msg_data.buzzerMode == BUZZER_MODE_AUTO) {
            // 只有在自动模式下才响应传感器
            if (sys_msg_data.is_Steam) {
                // printf("[STEAM] Current ADC: %4d | Status: WET\n", sys_msg_data.steam_adc);
                AW2013_Control_RGB(0, 0, 255); // 蓝灯亮
            } else {
                // printf("[STEAM] Current ADC: %4d | Status: DRY\n", sys_msg_data.steam_adc);
                AW2013_Control_RGB(0, 0, 0); // 灯灭
            }
        }


        // 3. 火焰传感器逻辑
        sys_msg_data.flameValue = get_last_flame_adc();
        sys_msg_data.fireStatus = (sys_msg_data.flameValue > FLAME_FIRE_THRESHOLD) ? 1 : 0;

        if (sys_msg_data.buzzerMode == BUZZER_MODE_AUTO) {
            if (sys_msg_data.fireStatus) {
                set_buzzer(1);
                if (!last_fire_status) {
                    voice_report_fire(); // 播报火灾警报

                    // SLE星闪报警消息发送
                    sle_message_data_t msg;
                    msg.value = (uint8_t*)"FIRE_ALARM";
                    msg.value_len = strlen("FIRE_ALARM");
                    sle_server_send_report_by_handle(msg);
                }
            } else {
                set_buzzer(0);
            }
            last_fire_status = sys_msg_data.fireStatus;
        }


        // 4. 烟雾传感器逻辑
        sys_msg_data.smoke_adc = get_last_smoke_adc();
        sys_msg_data.smoke_alarm = (sys_msg_data.smoke_adc > SMOKE_FIRE_THRESHOLD) ? 1 : 0;
        if (sys_msg_data.buzzerMode == BUZZER_MODE_AUTO) {
            // 只有在自动模式下才响应传感器
            if (sys_msg_data.smoke_alarm) {
                // OLED显示烟雾状态（保留原有注释代码）
                // char smoke_str[32];
                // snprintf(smoke_str, sizeof(smoke_str), "Smoke: ALARM %d", sys_msg_data.smoke_adc);
                // SSD1306_ShowStr(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, smoke_str, TEXT_SIZE_16);
                
                // 检测到烟雾且上次未报警时，播报语音警报
                if (!last_smoke_status) {
                    voice_report_smoke();
                }
            } else {
                // printf("[SMOKE] Current ADC: %4d | Status: SAFE\n", sys_msg_data.smoke_adc);
            }
            last_smoke_status = sys_msg_data.smoke_alarm;  // 更新上次状态
        }


        uapi_adc_auto_scan_ch_enable(2, config, test_adc_callback); // 火焰传感器（新增）
        uapi_adc_auto_scan_ch_disable(2);

        uapi_adc_auto_scan_ch_enable(5, config, test_adc_callback); // 烟雾传感器（新增）
        uapi_adc_auto_scan_ch_disable(5);

        uapi_adc_auto_scan_ch_enable(4, config, test_adc_callback); // 水滴传感器（新增）
        uapi_adc_auto_scan_ch_disable(4);

        // 5. 智能模式下的入侵检测与响应
        if (sys_msg_data.smartControl_flag) {
            if (last_is_Body != sys_msg_data.is_Body) {
                if (sys_msg_data.is_Body) {
                    // 有人入侵：语音 + 蜂鸣器 + 关窗
                    printf("[Security] Intrusion detected!\n");
                    CloseWindow();
                    voice_report_intrusion();
                    osDelay(1000); 
                    uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_HIGH);
                } else {
                    // 恢复安全：开窗 + 关闭蜂鸣器
                    printf("[Security] Area clear.\n");
                    OpenWindow();
                    uapi_gpio_set_val(USER_BEEP, GPIO_LEVEL_LOW); // 蜂鸣器关闭
                }
                last_is_Body = sys_msg_data.is_Body; // 更新状态
            }
        }
        sys_msg_data.buzzerStatus = uapi_gpio_get_val(USER_BEEP);
        // 显示在OLED显示屏上
        show_page();
        // 是否开启自动控制
        // if (sys_msg_data.smartControl_flag != 0) {
        //     if (sys_msg_data.is_Body != 0) {
        //         // 新增：先语音播报，再延时，再开蜂鸣器
        //         voice_report_intrusion();      // 语音播报
        //         osDelay(100);                 // 延时3秒（根据实际播报时长调整）
        //         set_buzzer(1);                 // 开启蜂鸣器报警
        //     } else {
        //         set_buzzer(0);                 // 关闭蜂鸣器报警
        //     }
        // }
        // sys_msg_data.buzzerStatus = uapi_gpio_get_val(USER_BEEP);


        // 6. 响应平台命令
        if (g_cmdFlag) {
            // 对温度阈值设置的响应
            if (strstr(g_response_buf, "tempThreshold") != NULL) {
                float newThreshold;
                if (sscanf(g_response_buf, "\"tempThreshold\":%f", &newThreshold) == 1) {
                    sys_msg_data.temperatureThreshold = newThreshold;
                    // printf("[Config] Temperature threshold updated to %.1f°C\n", newThreshold);
                }
            }

            sprintf(g_buffer, MQTT_CLIENT_RESPONSE, g_response_id);
            mqtt_publish(g_buffer, g_response_buf);
            g_cmdFlag = 0;
            memset(g_response_id, 0, sizeof(g_response_id));
        }
        
        osDelay(800); // 调整为0.8秒上报一次
    }
}
void main_task(void *argument)
{
    unused(argument);
    if (nfc_connect_wifi_init() == -1) {
        return;
    }
    mqtt_connect();
}

// 接受模组串口数据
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

/* 外设初始化 */
void my_peripheral_init(void)
{
    user_led_init();
    user_beep_init();
    user_fan_init(); // 初始化风扇
    SSD1306_Init();  // OLED 初始化
    SSD1306_CLS();   // 清屏
    
    uapi_watchdog_disable();
}

// 传感器初始化
void recv_task1(void *argument)
{
    unused(argument);
    // SHT20_Init();    // 初始化温湿度传感器
    // osDelay(10);
    S92RInit();

    // steam_sensor_init(); // 初始化水滴传感器ADC
    flame_sensor_init(); // 初始化火焰传感器ADC
    // smoke_sensor_init();
    voice_module_init(); // 初始化语音模块
}

static void smart_farm_demo(void)
{
    sle_server_entry();
    printf("Enter smart_farm_demo()!\r\n");
    my_peripheral_init();
    osThreadAttr_t attr;
    attr.name = "Task1";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x2500;
    attr.priority = osPriorityNormal;

    Task1_ID = osThreadNew((osThreadFunc_t)main_task, NULL, &attr);
    if (Task1_ID != NULL) {
        printf("ID = %d, Create Task1_ID is OK!\r\n", Task1_ID);
    } else {
        printf("Failed to create Task1_ID!\r\n");
        return;
    }
    
    Task2_ID = osThreadNew((osThreadFunc_t)sensor_collect_task, NULL, &attr);
    if (Task2_ID != NULL) {
        printf("ID = %d, Create Task2_ID is OK!\r\n", Task2_ID);
    } else {
        printf("Failed to create Task2_ID!\r\n");
        return;
    }
    
    // 传感器任务
    Task3_ID = osThreadNew((osThreadFunc_t)recv_task1, NULL, &attr);
    if (Task3_ID != NULL) {
        printf("ID = %d, Create Task3_ID Sensor is OK!\r\n", Task3_ID);
    } else {
        printf("Failed to create Task3_ID Sensor!\r\n");
        return;
    }
    
    // 添加串口接收任务
    osThreadId_t Task4_ID = osThreadNew((osThreadFunc_t)recv_task, NULL, &attr);
    if (Task4_ID != NULL) {
        printf("ID = %d, Create Task4_ID (UART Receive) is OK!\r\n", Task4_ID);
    } else {
        printf("Failed to create Task4_ID (UART Receive)!\r\n");
        return;
    }
}
app_run(smart_farm_demo);
