#include <stdio.h>
#include <string.h>
#include "soc_osal.h"
#include "securec.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "../health_monitor/hal_bsp_oled/hal_bsp_ssd1306.h"
#include "sle_client.h"
#include "sle_errcode.h"
#include "wifi/wifi_connect.h"
#include "mqtt/mqtt_client.h"
#include "ai_system.h"  
#include "su03t_uart.h" 


#define APP_FEATURE_WIFI_DEMO 1


#define TASK_STACK_SIZE 0x2000
#define DISPLAY_UPDATE_INTERVAL 1000 


static osThreadId_t g_client_task_id = NULL; 
static osThreadId_t g_display_task_id = NULL; 
static osThreadId_t g_wifi_task_id = NULL;    
static osThreadId_t g_mqtt_task_id = NULL;    


health_data_t g_display_health_data = {0};  
bool g_data_updated = false;  
static bool g_wifi_connected = false;  
static bool g_mqtt_connected = false;  
static health_assessment_t g_health_assessment = {0}; 


static void Health_ClientTask(void);
static void Health_DisplayTask(void);
static void Health_UpdateDisplay(void);
static void Health_WiFiTask(void);
static void Health_MqttTask(void);


static void Health_UpdateDisplay(void)
{
    char display_buffer[64] = {0};
    static bool first_display = true;
    
    
    if (first_display) {
        
        ssd1306_cls();
        
        
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_0, "Health Client", TEXT_SIZE_16);
        first_display = false;
    }
    
    
    if (g_wifi_connected) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 88, OLED_TEXT16_LINE_0, "W", TEXT_SIZE_16);
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 88, OLED_TEXT16_LINE_0, " ", TEXT_SIZE_16);
    }
    
    if (g_mqtt_connected) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 96, OLED_TEXT16_LINE_0, "M", TEXT_SIZE_16);
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 96, OLED_TEXT16_LINE_0, " ", TEXT_SIZE_16);
    }
    
    if (sle_client_is_connected()) {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 104, OLED_TEXT16_LINE_0, "*", TEXT_SIZE_16);
        
        
        if (g_data_updated) {
            
            memset_s(display_buffer, sizeof(display_buffer), 0, sizeof(display_buffer));
            if (sprintf_s(display_buffer, sizeof(display_buffer), "HR: %3d     bpm", g_display_health_data.heart_rate) > 0) {
                ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, display_buffer, TEXT_SIZE_16);
            }
            
            
            memset_s(display_buffer, sizeof(display_buffer), 0, sizeof(display_buffer));
            if (sprintf_s(display_buffer, sizeof(display_buffer), "BP:%3d/%3d mmHg", 
                         g_display_health_data.systolic, g_display_health_data.diastolic) > 0) {
                ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, display_buffer, TEXT_SIZE_16);
            }
            
            
            memset_s(display_buffer, sizeof(display_buffer), 0, sizeof(display_buffer));
            if (sprintf_s(display_buffer, sizeof(display_buffer), "SpO2:%3d%%      ", g_display_health_data.spo2) > 0) {
                ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, display_buffer, TEXT_SIZE_16);
            }
            
            
            ai_system_get_assessment(&g_health_assessment);
            
            
            char status_icon = ' ';
            switch (g_health_assessment.overall_status) {
                case HEALTH_STATUS_NORMAL:
                    status_icon = 'N'; 
                    break;
                case HEALTH_STATUS_ATTENTION:
                    status_icon = 'A'; 
                    break;
                case HEALTH_STATUS_WARNING:
                    status_icon = 'W'; 
                    break;
                case HEALTH_STATUS_CRITICAL:
                    status_icon = '!'; 
                    break;
                default:
                    status_icon = ' ';
                    break;
            }
            
            
            char status_str[2] = {status_icon, '\0'};
            ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 80, OLED_TEXT16_LINE_3, status_str, TEXT_SIZE_16);
            
            
            if (g_health_assessment.overall_status == HEALTH_STATUS_CRITICAL) {
                
                ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 112, OLED_TEXT16_LINE_3, "!", TEXT_SIZE_16);
            } else {
                ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 112, OLED_TEXT16_LINE_3, " ", TEXT_SIZE_16);
            }
            
            g_data_updated = false;
        }
    } else {
        ssd1306_show_str(OLED_TEXT16_COLUMN_0 + 104, OLED_TEXT16_LINE_0, " ", TEXT_SIZE_16);
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, "Searching...    ", TEXT_SIZE_16);
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, "                ", TEXT_SIZE_16);
        ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, "                ", TEXT_SIZE_16);
    }
}


static void Health_DisplayTask(void)
{
    printf("初始化OLED显示...\r\n");
    
    
    if (ssd1306_init() != 0) {
        printf("OLED初始化失败!\r\n");
        return;
    }
    printf("OLED初始化成功!\r\n");
    
    
    ssd1306_cls();
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_0, "Health Client", TEXT_SIZE_16);
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_1, "  Initializing  ", TEXT_SIZE_16);
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_2, "                ", TEXT_SIZE_16);
    ssd1306_show_str(OLED_TEXT16_COLUMN_0, OLED_TEXT16_LINE_3, "  Please wait...", TEXT_SIZE_16);
    
    
    osDelay(3000);
    
    printf("显示任务开始运行!\r\n");
    
    
    while (1) {
        
        Health_UpdateDisplay();
        
        
        osDelay(DISPLAY_UPDATE_INTERVAL);
    }
}


static void Health_WiFiTask(void)
{
    printf("\r\n===== WiFi任务开始执行 =====\r\n");
    printf("WiFi连接参数: SSID=%s, PWD=%s\r\n", CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    
    
    printf("系统启动中，等待2秒...\r\n");
    osDelay(2000);
    
    
    printf("开始WiFi连接过程...\r\n");
    errcode_t ret = wifi_connect();
    if (ret == ERRCODE_SUCC) {
        printf("WiFi连接成功! 已获取IP地址\r\n");
        g_wifi_connected = true;
    } else {
        printf("WiFi连接失败，错误码：0x%x\r\n", ret);
        g_wifi_connected = false;
    }
    
    
    printf("进入WiFi维持循环\r\n");
    while (1) {
        
        bool current_status = wifi_is_connected();
        
        
        if (current_status != g_wifi_connected) {
            g_wifi_connected = current_status;
            if (g_wifi_connected) {
                printf("WiFi状态更新：已连接\r\n");
            } else {
                printf("WiFi状态更新：已断开\r\n");
            }
        }
        
        
        if (!g_wifi_connected) {
            printf("WiFi断开，尝试重连\r\n");
            ret = wifi_connect();
            if (ret == ERRCODE_SUCC) {
                printf("WiFi重连成功!\r\n");
                g_wifi_connected = true;
            } else {
                printf("WiFi重连失败，错误码：0x%x\r\n", ret);
            }
        } else {
            printf("WiFi连接正常\r\n");
        }
        
        
        printf("WiFi任务休眠10秒...\r\n");
        osDelay(10000);
    }
}


static void Health_MqttTask(void)
{
    printf("\r\n===== MQTT任务开始执行 =====\r\n");
    
    
    uint8_t wait_count = 0;
    const uint8_t MAX_WAIT_COUNT = 60; 
    
    printf("MQTT任务正在等待WiFi连接...\r\n");
    
    while (!g_wifi_connected && wait_count < MAX_WAIT_COUNT) {
        printf("等待WiFi连接...(%d/%d)\r\n", wait_count + 1, MAX_WAIT_COUNT);
        osDelay(1000);
        wait_count++;
    }
    
    
    if (!g_wifi_connected) {
        printf("WiFi未连接，但仍尝试初始化MQTT客户端...\r\n");
    } else {
        printf("WiFi已连接，等待网络稳定...\r\n");
        osDelay(5000); 
    }
    
    
    printf("\r\n开始初始化MQTT客户端...\r\n");
    printf("MQTT连接参数: Server=%s:%d, ClientID=%s\r\n", 
           SERVER_IP_ADDR, SERVER_IP_PORT, CLIENT_ID);
    
    if (mqtt_client_init() != ERRCODE_SUCC) {
        printf("MQTT客户端初始化失败!\r\n");
        
        
        printf("5秒后再次尝试初始化MQTT客户端...\r\n");
        osDelay(5000);
        
        if (mqtt_client_init() != ERRCODE_SUCC) {
            printf("MQTT客户端第二次初始化失败，退出MQTT任务!\r\n");
            return;
        }
    }
    
    printf("MQTT客户端初始化成功!\r\n");
    printf("MQTT任务开始运行!\r\n");
    
    
    while (1) {
        
        g_mqtt_connected = mqtt_client_is_connected();
        
        
        if (g_mqtt_connected) {
            printf("MQTT状态: 已连接\r\n");
        } else {
            printf("MQTT状态: 未连接\r\n");
        }
        
        
        osDelay(3000);
    }
}


static void Health_ClientTask(void)
{
    printf("初始化星闪客户端...\r\n");
    
    
    osDelay(500);
    
    
    if (sle_client_init() != ERRCODE_SUCC) {
        printf("星闪客户端初始化失败!\r\n");
        return;
    }
    
    printf("星闪客户端初始化成功!\r\n");
    printf("客户端任务开始运行!\r\n");
    
    
    while (1) {
        
        if (sle_client_is_connected()) {
            
            osDelay(5000);
        } else {
            
            osDelay(1000);
        }
    }
}


void health_data_update_callback(health_data_t *data)
{
    if (data != NULL) {
        
        memcpy_s(&g_display_health_data, sizeof(health_data_t), data, sizeof(health_data_t));
        g_data_updated = true;
        printf("健康数据已更新: HR=%d, SpO2=%d%%, BP=%d/%d\r\n", 
               data->heart_rate, data->spo2, data->systolic, data->diastolic);
               
         
        if (data->fall_status == 1 || data->fall_status == 2) {
            su03t_send_fall_alert_with_data(data->heart_rate, data->systolic, data->diastolic, data->spo2);
            printf("检测到跌倒（状态=%d），已通知su-03t语音播报健康数据！\r\n", data->fall_status);
        }
        
        ai_system_process_health_data(data);
        
        
        if (g_mqtt_connected) {
            
            ai_system_get_assessment(&g_health_assessment);
            
            
            if (mqtt_publish_health_data(data->heart_rate, data->spo2, data->systolic, data->diastolic) == ERRCODE_SUCC) {
                printf("健康数据已发送到云平台\r\n");
                
                
                
                printf("AI评估结果: 整体状态=%d, 心脏状态=%d, 血液状态=%d, 跌倒风险=%d, 置信度=%d%%\r\n",
                       g_health_assessment.overall_status, g_health_assessment.heart_status,
                       g_health_assessment.blood_status, g_health_assessment.fall_status,
                       g_health_assessment.confidence);
            } else {
                printf("发送健康数据到云平台失败\r\n");
            }
        }
    }
}


static void health_monitor_sle_client_demo(void)
{
    printf("=== 开始健康监测客户端程序 ===\r\n");
    printf("启动健康监测星闪客户端系统!\r\n");
    
    osThreadAttr_t attr;
    
    
    printf("初始化AI系统...\r\n");
    if (ai_system_init() != ERRCODE_SUCC) {
        printf("AI系统初始化失败!\r\n");
    } else {
        printf("AI系统初始化成功!\r\n");
    }
    
    
    printf("初始化SU03T UART任务...\r\n");
    if (su03t_uart_task_init() != ERRCODE_SUCC) {
        printf("SU03T UART任务初始化失败!\r\n");
    } else {
        printf("SU03T UART任务初始化成功!\r\n");
    }
    
    
    attr.name = "WiFiTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = TASK_STACK_SIZE;
    attr.priority = osPriorityHigh; 
    
    g_wifi_task_id = osThreadNew((osThreadFunc_t)Health_WiFiTask, NULL, &attr);
    if (g_wifi_task_id != NULL) {
        printf("ID = %d, 创建WiFi任务成功!\r\n", g_wifi_task_id);
    } else {
        printf("创建WiFi任务失败!\r\n");
    }
    
    
    attr.name = "MqttTask";
    attr.priority = osPriorityNormal;
    
    g_mqtt_task_id = osThreadNew((osThreadFunc_t)Health_MqttTask, NULL, &attr);
    if (g_mqtt_task_id != NULL) {
        printf("ID = %d, 创建MQTT任务成功!\r\n", g_mqtt_task_id);
    } else {
        printf("创建MQTT任务失败!\r\n");
    }
    
    
    attr.name = "ClientTask";
    attr.priority = osPriorityNormal;
    
    g_client_task_id = osThreadNew((osThreadFunc_t)Health_ClientTask, NULL, &attr);
    if (g_client_task_id != NULL) {
        printf("ID = %d, 创建客户端任务成功!\r\n", g_client_task_id);
    } else {
        printf("创建客户端任务失败!\r\n");
    }
    
    
    attr.name = "DisplayTask";
    attr.priority = osPriorityLow; 
    
    g_display_task_id = osThreadNew((osThreadFunc_t)Health_DisplayTask, NULL, &attr);
    if (g_display_task_id != NULL) {
        printf("ID = %d, 创建显示任务成功!\r\n", g_display_task_id);
    } else {
        printf("创建显示任务失败!\r\n");
    }
}


void health_monitor_sle_client_start(void)
{
    printf("\r\n");
    printf("============================================\r\n");
    printf("=== health_monitor_sle_client_start被调用 ===\r\n");
    printf("============================================\r\n");
    printf("\r\n");
    
    printf("系统版本: %s\r\n", "1.0.0");
    printf("编译时间: %s %s\r\n", __DATE__, __TIME__);
    printf("系统模式: %s\r\n", "正常模式");
    printf("\r\n");
    
    printf("系统启动中...\r\n");
    health_monitor_sle_client_demo();
} 

app_run(health_monitor_sle_client_start);