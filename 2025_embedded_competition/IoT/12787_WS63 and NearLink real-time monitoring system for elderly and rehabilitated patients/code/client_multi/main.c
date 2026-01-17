#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "soc_osal.h"
#include "securec.h"
#include "cmsis_os2.h"
#include "app_init.h"
#include "sle_client.h"
#include "sle_errcode.h"
#include "wifi/wifi_connect.h"
#include "mqtt/mqtt_client.h"
#include "ai_system.h"  
#include "su03t_uart.h" 

#include "key/key_driver.h" 


#include "hal_lcd/bsp_ili9341_4line.h"
#include "hal_lcd/font.h"
#include "pic/first.h"   
#include "pic/second.h"  
#include "pic/second_1.h" 
#include "pic/third.h"   


extern uint16_t POINT_COLOR;
extern uint16_t BACK_COLOR;


#define APP_FEATURE_WIFI_DEMO 1


#define TASK_STACK_SIZE 0x2000


#define MAX_DEVICE_COUNT 8  


static osThreadId_t g_client_task_id = NULL; 
static osThreadId_t g_wifi_task_id = NULL;    
static osThreadId_t g_mqtt_task_id = NULL;    
static osThreadId_t g_lcd_task_id = NULL;     


health_data_t g_display_health_data[MAX_DEVICE_COUNT] = {0};  
bool g_data_updated[MAX_DEVICE_COUNT] = {false};  
uint8_t g_connected_device_count = 0;  
uint8_t g_current_display_device = 0;  
static bool g_wifi_connected = false;  
static bool g_mqtt_connected = false;  


static bool g_lcd_initialized = false;         
static osMutexId_t g_lcd_mutex = NULL;        
static uint8_t g_current_image_index = 0;      


static bool g_key_initialized = false;         


static bool g_uwb_red_dot_visible = false;     
static uint16_t g_uwb_red_dot_x = 0;          
static uint16_t g_uwb_red_dot_y = 0;          
static uint16_t g_uwb_red_dot_radius = 3;     


extern key_driver_t g_key_driver;              





static void Health_ClientTask(void);
static void Health_WiFiTask(void);
static void Health_MqttTask(void);
static void Health_LcdTask(void);
static void Health_DrawLcdBackground(void);
static void Health_DisplayHealthData(void);
static void Health_DisplayUwbData(void);

static void Health_ForwardDataToVestServers(uint8_t src_device_id, health_data_t *data);
static uint8_t Health_GetVestServerCount(void);
static void Health_PrintDeviceTypeInfo(void);
static bool Health_IsLifeCritical(health_data_t *data);
static void Health_HandleKeyEvent(key_event_t event);
static bool Health_InitializeKey(void);
static void Health_RefreshHealthPage(void);


static void Health_DrawUwbRedDot(uint16_t x, uint16_t y);
static void Health_ClearUwbRedDot(void);
static void Health_UpdateUwbRedDot(uint16_t x, uint16_t y);
static uint16_t Health_MapUwbCoordToLcd(int16_t uwb_coord, bool is_x_coord);


static bool Health_InitializeKey(void)
{
    printf("[KEY] 按键初始化开始...\r\n");
    
    errcode_t ret = key_init();
    if (ret != ERRCODE_SUCC) {
        printf("[KEY] 按键初始化失败! 错误码: %d\r\n", ret);
        return false;
    }
    
    g_key_initialized = true;
    printf("[KEY] 按键初始化成功!\r\n");
    return true;
}


static void Health_HandleKeyEvent(key_event_t event)
{
    printf("[KEY处理] 开始处理按键事件: %d\r\n", event);
    
    switch (event) {
        case KEY_EVENT_PRESSED:
            printf("[KEY处理] 按键按下，切换图片显示\r\n");
            
            
            g_current_image_index = (g_current_image_index + 1) % 3; 
            printf("[KEY处理] 切换到图片索引: %d\r\n", g_current_image_index);
            
            
            Health_DrawLcdBackground();
            
            
            if (g_current_image_index == 2) {
                printf("[KEY处理] 切换到第三张图片，清除之前的UWB红点\r\n");
                if (osMutexAcquire(g_lcd_mutex, 100) == osOK) {
                    Health_ClearUwbRedDot();
                    osMutexRelease(g_lcd_mutex);
                } else {
                    printf("[KEY处理] 获取LCD互斥锁失败，跳过清除红点\r\n");
                }
            } else {
                
                g_uwb_red_dot_visible = false;
            }
            
            
            if (g_lcd_initialized) {
                if (osMutexAcquire(g_lcd_mutex, 100) == osOK) {
                    
                    
                    if (g_current_image_index == 1) {
                        
                        Health_DisplayHealthData();
                    } 
                    
                    osMutexRelease(g_lcd_mutex);
                } else {
                    printf("[KEY处理] 获取LCD互斥锁失败，跳过显示更新\r\n");
                }
            }
            
            printf("[KEY处理] 图片切换完成\r\n");
            break;
            
        case KEY_EVENT_RELEASED:
            printf("[KEY处理] 按键释放\r\n");
            break;
            
        default:
            printf("[KEY处理] 未知按键事件: %d\r\n", event);
            break;
    }
    
    printf("[KEY处理] 按键事件处理完成\r\n");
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
        printf("等待WiFi连接中... %d/%d秒\r\n", wait_count, MAX_WAIT_COUNT);
        osDelay(1000);
        wait_count++;
    }
    
    if (!g_wifi_connected) {
        printf("WiFi连接超时，MQTT任务退出\r\n");
        return;
    }
    
    printf("WiFi已连接，开始初始化MQTT客户端\r\n");
    
    
    errcode_t ret = mqtt_client_init();
    if (ret != ERRCODE_SUCC) {
        printf("MQTT客户端初始化失败，错误码：0x%x\r\n", ret);
        return;
    }
    
    printf("MQTT客户端初始化成功\r\n");
    
    
    while (1) {
        
        bool current_mqtt_status = mqtt_client_is_connected();
        
        
        if (current_mqtt_status != g_mqtt_connected) {
            g_mqtt_connected = current_mqtt_status;
            if (g_mqtt_connected) {
                printf("MQTT状态更新：已连接\r\n");
            } else {
                printf("MQTT状态更新：已断开\r\n");
            }
        }
        
        
        if (!g_mqtt_connected) {
            printf("MQTT断开，尝试重连\r\n");
            ret = mqtt_client_init();
            if (ret == ERRCODE_SUCC) {
                printf("MQTT重连成功!\r\n");
                g_mqtt_connected = true;
            } else {
                printf("MQTT重连失败，错误码：0x%x\r\n", ret);
            }
        } else {
            printf("MQTT连接正常\r\n");
        }
        
        
        osDelay(30000);
    }
}


static void Health_ClientTask(void)
{
    static uint32_t last_status_check_time = 0;
    
    printf("星闪客户端任务开始...\r\n");
    
    
    osDelay(1000);
    
    
    errcode_t ret = sle_client_init();
    if (ret != ERRCODE_SUCC) {
        printf("星闪客户端初始化失败: 0x%x\r\n", ret);
        return;
    }
    
    printf("星闪客户端初始化成功，开始扫描设备\r\n");
    
    
    printf("步骤4: 开始扫描多设备...\n");
    ret = sle_client_start_scanning();
    if (ret != ERRCODE_SLE_SUCCESS) {
        printf("开始扫描失败: 0x%x\n", ret);
        return;
    }
    
    
    while (1) {
        uint32_t current_time = osKernelGetTickCount();
        
        
        g_connected_device_count = sle_client_get_connected_count();
        
        
        if ((current_time - last_status_check_time) > 30000) {
            uint8_t vest_count = Health_GetVestServerCount();
            
            printf("\r\n[状态检查] 连接设备: %d, 背心服务器: %d\r\n", g_connected_device_count, vest_count);
            
            if (g_connected_device_count > 1) {
                printf("[数据转发] 危急数据转发功能已激活 (危急健康数据 -> 背心服务器)\r\n");
            }
            

            
            last_status_check_time = current_time;
        } else {
            
            if (g_connected_device_count > 0) {
                printf("当前已连接 %d 个健康监测设备\r\n", g_connected_device_count);
            } else {
                printf("正在搜索健康监测设备...\r\n");
            }
        }
        
        osDelay(5000);
    }
}


void health_data_update_callback_multi(uint8_t device_id, health_data_t *data)
{
    if (data == NULL || device_id >= MAX_DEVICE_COUNT) {
        printf("[回调] 无效的设备ID或数据: device_id=%d\r\n", device_id);
        return;
    }
    
    static uint8_t previous_connected_count = 0;
    static bool device_first_connection[MAX_DEVICE_COUNT] = {false};
    static uint32_t last_device_report_time[MAX_DEVICE_COUNT] = {0};
    uint32_t current_time = osKernelGetTickCount();
    
    printf("[回调] 收到设备 %d 的健康数据: 心率=%d, 血氧=%d%%, 血压=%d/%d\r\n",
           device_id, data->heart_rate, data->spo2, data->systolic, data->diastolic);
    
    
    connection_info_t *src_device_info = sle_client_get_connection_info(device_id);
    if (src_device_info != NULL) {
        printf("[数据转发] 数据来源设备 %d，类型: %d\r\n", device_id, src_device_info->device_type);
        
        
        if (src_device_info->device_type == DEVICE_TYPE_HEALTH_SERVER) {
            
            bool is_life_critical = Health_IsLifeCritical(data);
            
            if (is_life_critical) {
                printf("[数据转发] 检测到生命危急状态！开始转发数据给背心服务器...\r\n");
                
                
                Health_ForwardDataToVestServers(device_id, data);
            } else {
                printf("[数据转发] 健康状态正常，不转发数据到背心服务器\r\n");
            }
        } else if (src_device_info->device_type == DEVICE_TYPE_VEST_SERVER) {
            printf("[数据转发] 收到背心服务器 %d 的数据，不进行转发\r\n", device_id);
        }
    }
    
    
    memcpy_s(&g_display_health_data[device_id], sizeof(health_data_t), data, sizeof(health_data_t));
    g_data_updated[device_id] = true;
    
    
    if (g_lcd_initialized) {
        if (osMutexAcquire(g_lcd_mutex, 100) == osOK) {
            
            if (g_current_image_index == 1) {
                
                Health_DisplayHealthData();
            } 
            osMutexRelease(g_lcd_mutex);
        }
    }
    
    
    if (!device_first_connection[device_id]) {
        device_first_connection[device_id] = true;
        printf("[回调] 设备 %d 首次连接\r\n", device_id);
    }
    
    
    uint8_t current_connected_count = sle_client_get_connected_count();
    if (current_connected_count != previous_connected_count) {
        printf("[回调] 连接设备数量变化: %d -> %d\r\n", previous_connected_count, current_connected_count);
        g_connected_device_count = current_connected_count;
        
        
        Health_PrintDeviceTypeInfo();
        
        
        printf("[回调] 设备数量变化: %d\r\n", current_connected_count);
        
        previous_connected_count = current_connected_count;
    }
    
    
    if (data->fall_status != FALL_STATE_NORMAL) {
        printf("[回调] 检测到设备 %d 跌倒（状态=%d）\r\n", device_id, data->fall_status);
        
        
        if (data->fall_status == 1 || data->fall_status == 2) {
            su03t_send_fall_alert_with_data(data->heart_rate, data->systolic, data->diastolic, data->spo2);
            printf("[SU-03T] 已通知设备 %d 的跌倒报警和健康数据播报\r\n", device_id, data->fall_status);
        }
    }
    
    
    static uint32_t last_health_alert_time = 0;
    static uint32_t last_bp_alert_time = 0;
    static uint32_t last_hr_alert_time = 0;
    static uint32_t last_spo2_alert_time = 0;
    
    
    if ((current_time - last_health_alert_time) > 10000) {
        bool need_health_alert = false;
        bool bp_abnormal = false;
        bool hr_abnormal = false;
        bool spo2_abnormal = false;
        
        
        if (data->heart_rate < 40 || data->heart_rate > 140) {
            hr_abnormal = true;
            need_health_alert = true;
            printf("[语音播报] 检测到设备 %d 心率异常: %d bpm\r\n", device_id, data->heart_rate);
        }
        
        
        if (data->systolic < 60 || data->systolic > 180 || data->diastolic < 40 || data->diastolic > 110) {
            bp_abnormal = true;
            need_health_alert = true;
            printf("[语音播报] 检测到设备 %d 血压异常: %d/%d mmHg\r\n", device_id, data->systolic, data->diastolic);
        }
        
        
        if (data->spo2 < 85) {
            spo2_abnormal = true;
            need_health_alert = true;
            printf("[语音播报] 检测到设备 %d 血氧异常: %d%%\r\n", device_id, data->spo2);
        }
        
        
        if (need_health_alert) {
            printf("[回调] 检测到设备 %d 健康异常，开始发送SU-03T播报指令\r\n", device_id);
            last_health_alert_time = current_time;
            
            
            if (bp_abnormal && (current_time - last_bp_alert_time) > 10000) {
                su03t_send_blood_pressure_alert();
                last_bp_alert_time = current_time;
                printf("[SU-03T] 已发送血压异常播报指令\r\n");
                
                
                osDelay(800);
            }
            
            if (hr_abnormal && (current_time - last_hr_alert_time) > 10000) {
                su03t_send_heart_rate_alert();
                last_hr_alert_time = current_time;
                printf("[SU-03T] 已发送心率异常播报指令\r\n");
                
                
                osDelay(800);
            }
            
            if (spo2_abnormal && (current_time - last_spo2_alert_time) > 10000) {
                su03t_send_spo2_alert();
                last_spo2_alert_time = current_time;
                printf("[SU-03T] 已发送血氧异常播报指令\r\n");
            }
        }
    }
    
    
    if (current_connected_count > 1 && (current_time - last_device_report_time[device_id]) > 60000) {
        printf("[回调] 设备 %d 定期健康数据记录\r\n", device_id);
        last_device_report_time[device_id] = current_time;
    }
    
    
    static uint32_t data_packet_count = 0;
    data_packet_count++;
    if (data_packet_count % 10 == 0) {
        printf("[回调] 调试：已处理第 %u 个数据包\r\n", data_packet_count);
    }
    
    
    if (device_id == 0) {
        
        if (data->fall_status != FALL_STATE_NORMAL) {
            
            extended_health_data_t ext_data = {0};
            ext_data.header = data->header;
            ext_data.data_type = data->data_type;
            ext_data.heart_rate = data->heart_rate;
            ext_data.spo2 = data->spo2;
            ext_data.systolic = data->systolic;
            ext_data.diastolic = data->diastolic;
            ext_data.footer = data->footer;
            ext_data.has_imu_data = true;
            ext_data.imu_data.fall_state = (uint8_t)data->fall_status;
            
            ai_system_process_extended_data(&ext_data);
        } else {
            
            ai_system_process_health_data(data);
        }
        
        
        health_assessment_t assessment = {0};
        errcode_t ai_ret = ai_system_get_assessment(&assessment);
        if (ai_ret == ERRCODE_SUCC) {
            printf("[AI诊断] 获取到诊断结果: 整体=%d, 心脏=%d, 血液=%d, 跌倒=%d, 置信度=%d%%\r\n",
                   assessment.overall_status, assessment.heart_status, 
                   assessment.blood_status, assessment.fall_status, assessment.confidence);
            
            
            if (g_mqtt_connected) {
                
                uint8_t fall_state = 0; 
                if (assessment.fall_status == HEALTH_STATUS_ATTENTION) {
                    fall_state = 1; 
                } else if (assessment.fall_status == HEALTH_STATUS_WARNING || 
                          assessment.fall_status == HEALTH_STATUS_CRITICAL) {
                    fall_state = 2; 
                }
                
                errcode_t mqtt_ret = mqtt_publish_health_data(data->heart_rate, 
                                                             data->spo2,
                                                             data->systolic, 
                                                             data->diastolic,
                                                             fall_state);
                if (mqtt_ret == ERRCODE_SUCC) {
                    printf("[MQTT上报] ✓ AI诊断结果已上报到华为云 - 设备 %d (跌倒状态=%d)\r\n", device_id, fall_state);
                } else {
                    printf("[MQTT上报] ✗ AI诊断结果上报失败，错误码：0x%x\r\n", mqtt_ret);
                }
            } else {
                printf("[MQTT上报] MQTT未连接，跳过诊断结果上报\r\n");
            }
        } else {
            printf("[AI诊断] 获取诊断结果失败，错误码：0x%x\r\n", ai_ret);
        }
    }
    
    printf("[回调] 设备 %d 数据更新完成\r\n", device_id);
}


void health_data_update_callback(health_data_t *data)
{
    
    health_data_update_callback_multi(0, data);
}


void uwb_data_update_callback_multi(uint8_t device_id, sle_uwb_data_t *data)
{
    if (data == NULL) {
        printf("[UWB回调] 设备 %d 收到空UWB数据\r\n", device_id);
        return;
    }
    
    printf("[UWB回调] 设备 %d 收到UWB数据: 距离=%dcm, 坐标=(%d,%d), 角度=%.1f°\r\n",
           device_id, data->distance, data->x_coord, data->y_coord, data->angle / 10.0);
    
    
    if (device_id < MAX_DEVICE_COUNT) {
        
        
        
        
        const char* direction = "中心";
        if (data->x_coord > 5) direction = "右";
        else if (data->x_coord < -5) direction = "左";
        else if (data->y_coord > 5) direction = "前";
        else if (data->y_coord < -5) direction = "后";
        
        printf("[UWB回调] 设备 %d UWB位置: %s (距离:%dcm, 角度:%.1f°)\r\n",
               device_id, direction, data->distance, data->angle / 10.0);
        
        
        g_data_updated[device_id] = true;
        
        
        int16_t uwb_x = (int16_t)data->x_coord;
        int16_t uwb_y = (int16_t)data->y_coord;
        uint16_t lcd_x = Health_MapUwbCoordToLcd(uwb_x, true);
        uint16_t lcd_y = Health_MapUwbCoordToLcd(uwb_y, false);
        
        printf("[UWB回调] 设备 %d UWB坐标映射: UWB(%d,%d) -> LCD(%d,%d)\r\n",
               device_id, uwb_x, uwb_y, lcd_x, lcd_y);
        
        
        Health_UpdateUwbRedDot(lcd_x, lcd_y);
    }
    
    
    
}


void uwb_data_update_callback(sle_uwb_data_t *data)
{
    
    uwb_data_update_callback_multi(0, data);
}


static void health_monitor_sle_client_demo(void)
{
    printf("\r\n========================================\r\n");
    printf("      多连接健康监测客户端启动\r\n");
    printf("========================================\r\n");
    
    
    errcode_t ret = ai_system_init();
    if (ret != ERRCODE_SUCC) {
        printf("AI系统初始化失败: 0x%x\r\n", ret);
    } else {
        printf("AI系统初始化成功\r\n");
    }
    
    
    printf("初始化SU03T UART任务...\r\n");
    if (su03t_uart_task_init() != ERRCODE_SUCC) {
        printf("SU03T UART任务初始化失败!\r\n");
    } else {
        printf("SU03T UART任务初始化成功!\r\n");
    }
    

    
    
    if (Health_InitializeKey()) {
        g_key_initialized = true;
        printf("按键驱动初始化完成!\r\n");
    } else {
        printf("按键驱动初始化失败，但继续运行其他功能!\r\n");
    }
    
    
    osThreadAttr_t client_attr = {
        .name = "HealthClient",
        .stack_size = TASK_STACK_SIZE,
        .priority = osPriorityNormal,
    };
    
    g_client_task_id = osThreadNew((osThreadFunc_t)Health_ClientTask, NULL, &client_attr);
    if (g_client_task_id == NULL) {
        printf("创建客户端任务失败!\r\n");
        return;
    }
    
    
    osThreadAttr_t wifi_attr = {
        .name = "HealthWiFi", 
        .stack_size = TASK_STACK_SIZE,
        .priority = osPriorityNormal,
    };
    
    g_wifi_task_id = osThreadNew((osThreadFunc_t)Health_WiFiTask, NULL, &wifi_attr);
    if (g_wifi_task_id == NULL) {
        printf("创建WiFi任务失败!\r\n");
        return;
    }
    
    
    osThreadAttr_t mqtt_attr = {
        .name = "HealthMQTT",
        .stack_size = TASK_STACK_SIZE,
        .priority = osPriorityNormal,
    };
    
    g_mqtt_task_id = osThreadNew((osThreadFunc_t)Health_MqttTask, NULL, &mqtt_attr);
    if (g_mqtt_task_id == NULL) {
        printf("创建MQTT任务失败!\r\n");
        return;
    }
    
    
    osThreadAttr_t lcd_attr = {
        .name = "HealthLCD",
        .stack_size = TASK_STACK_SIZE,
        .priority = osPriorityHigh,  
    };
    
    g_lcd_task_id = osThreadNew((osThreadFunc_t)Health_LcdTask, NULL, &lcd_attr);
    if (g_lcd_task_id == NULL) {
        printf("创建LCD任务失败!\r\n");
        return;
    }
    
    printf("所有任务创建成功!\r\n");
    printf("多连接健康监测客户端启动完成\r\n");
    printf("系统支持最多 %d 个设备同时连接\r\n", MAX_DEVICE_COUNT);
    printf("星闪功能: 接收健康服务器和UWB服务器数据 (通过星闪协议)\r\n");
    printf("LCD功能: 2.8寸显示屏显示健康数据和UWB位置信息\r\n");
    printf("支持设备类型: 健康监测服务器、背心服务器、UWB服务器3\r\n");
    printf("========================================\r\n");
}


void health_monitor_sle_client_start(void)
{
    health_monitor_sle_client_demo();
}


app_run(health_monitor_sle_client_start);


static void Health_ForwardDataToVestServers(uint8_t src_device_id, health_data_t *data)
{
    if (data == NULL) {
        printf("[数据转发] 健康数据为空，无法转发\r\n");
        return;
    }
    
    uint8_t forwarded_count = 0;
    uint8_t failed_count = 0;
    
    printf("[危急转发] 开始转发危急健康数据到所有背心服务器...\r\n");
    
    
    for (uint8_t i = 0; i < MAX_DEVICE_COUNT; i++) {
        if (i == src_device_id) {
            continue; 
        }
        
        connection_info_t *device_info = sle_client_get_connection_info(i);
        if (device_info != NULL && 
            device_info->device_type == DEVICE_TYPE_VEST_SERVER &&
            device_info->state == CONN_STATE_SUBSCRIBED) {
            
            printf("[危急转发] 向背心服务器 %d 转发危急数据...\r\n", i);
            
            
            errcode_t ret = sle_client_send_data(i, (uint8_t*)data, sizeof(health_data_t));
            if (ret == ERRCODE_SUCC) {
                forwarded_count++;
                printf("[危急转发] ✓ 成功转发危急数据到背心服务器 %d\r\n", i);
            } else {
                failed_count++;
                printf("[危急转发] ✗ 转发危急数据到背心服务器 %d 失败: 0x%x\r\n", i, ret);
            }
        }
    }
    
    printf("[危急转发] 危急数据转发完成 - 成功: %d, 失败: %d\r\n", forwarded_count, failed_count);
}


static uint8_t Health_GetVestServerCount(void)
{
    uint8_t vest_count = 0;
    
    for (uint8_t i = 0; i < MAX_DEVICE_COUNT; i++) {
        connection_info_t *device_info = sle_client_get_connection_info(i);
        if (device_info != NULL && 
            device_info->device_type == DEVICE_TYPE_VEST_SERVER &&
            device_info->state == CONN_STATE_SUBSCRIBED) {
            vest_count++;
        }
    }
    
    return vest_count;
}


static bool Health_IsLifeCritical(health_data_t *data)
{
    if (data == NULL) {
        return false;
    }
    
    
    const uint8_t CRITICAL_HEART_RATE_MIN = 40;    
    const uint8_t CRITICAL_HEART_RATE_MAX = 150;   
    const uint8_t CRITICAL_SPO2_MIN = 85;          
    const uint8_t CRITICAL_SYSTOLIC_MIN = 70;      
    const uint8_t CRITICAL_SYSTOLIC_MAX = 180;     
    const uint8_t CRITICAL_DIASTOLIC_MIN = 40;     
    const uint8_t CRITICAL_DIASTOLIC_MAX = 110;    
    
    bool is_critical = false;
    
    
    if (data->heart_rate < CRITICAL_HEART_RATE_MIN || data->heart_rate > CRITICAL_HEART_RATE_MAX) {
        printf("[危急检测] 心率危急: %d bpm (正常范围: %d-%d)\r\n", 
               data->heart_rate, CRITICAL_HEART_RATE_MIN, CRITICAL_HEART_RATE_MAX);
        is_critical = true;
    }
    
    
    if (data->spo2 < CRITICAL_SPO2_MIN) {
        printf("[危急检测] 血氧危急: %d%% (正常范围: >=%d%%)\r\n", 
               data->spo2, CRITICAL_SPO2_MIN);
        is_critical = true;
    }
    
    
    if (data->systolic < CRITICAL_SYSTOLIC_MIN || data->systolic > CRITICAL_SYSTOLIC_MAX) {
        printf("[危急检测] 收缩压危急: %d mmHg (正常范围: %d-%d)\r\n", 
               data->systolic, CRITICAL_SYSTOLIC_MIN, CRITICAL_SYSTOLIC_MAX);
        is_critical = true;
    }
    
    if (data->diastolic < CRITICAL_DIASTOLIC_MIN || data->diastolic > CRITICAL_DIASTOLIC_MAX) {
        printf("[危急检测] 舒张压危急: %d mmHg (正常范围: %d-%d)\r\n", 
               data->diastolic, CRITICAL_DIASTOLIC_MIN, CRITICAL_DIASTOLIC_MAX);
        is_critical = true;
    }
    
    
    if (data->fall_status != FALL_STATE_NORMAL) {
        printf("[危急检测] 跌倒检测危急: 状态=%d\r\n", data->fall_status);
        is_critical = true;
    }
    
    if (is_critical) {
        printf("[危急检测] 检测到生命危急状态！需要立即转发数据到马甲客户端\r\n");
    }
    
    return is_critical;
}


static void Health_PrintDeviceTypeInfo(void)
{
    printf("\r\n=== 当前连接设备类型信息 ===\r\n");
    
    uint8_t health_server_count = 0;
    uint8_t vest_server_count = 0;
    uint8_t uwb_server_count = 0;
    uint8_t unknown_count = 0;
    
    for (uint8_t i = 0; i < MAX_DEVICE_COUNT; i++) {
        connection_info_t *device_info = sle_client_get_connection_info(i);
        if (device_info != NULL && device_info->state != CONN_STATE_DISCONNECTED) {
            const char *type_str = "未知";
            switch (device_info->device_type) {
                case DEVICE_TYPE_HEALTH_SERVER:
                    type_str = "健康监测服务器";
                    health_server_count++;
                    break;
                case DEVICE_TYPE_VEST_SERVER:
                    type_str = "背心服务器";
                    vest_server_count++;
                    break;
                case DEVICE_TYPE_UWB_SERVER:
                    type_str = "UWB服务器3";
                    uwb_server_count++;
                    break;
                default:
                    type_str = "未知设备";
                    unknown_count++;
                    break;
            }
            
            printf("设备 %d: %s (连接状态: %d)\r\n", i, type_str, device_info->state);
        }
    }
    
    printf("汇总: 健康服务器=%d, 背心服务器=%d, UWB服务器=%d, 未知设备=%d\r\n", 
           health_server_count, vest_server_count, uwb_server_count, unknown_count);
    printf("数据转发路径: 危急健康数据 -> 客户端 -> 背心服务器\r\n");
    printf("================================\r\n\r\n");
}


static void Health_RefreshHealthPage(void)
{
    char buffer[32] = {0};
    health_data_t *current_data = &g_display_health_data[g_current_display_device];
    
    _HW_FillFrame(10, 40, 310, 220, WHITE);
    POINT_COLOR = BLACK;
    BACK_COLOR = WHITE;
    
    
    LCD_ShowStringBold(20, 50, 11, 16, (uint8_t *)"Heart Rate:");
    snprintf(buffer, sizeof(buffer), "%d bpm", current_data->heart_rate);
    LCD_ShowStringBold(120, 50, strlen(buffer), 16, (uint8_t *)buffer);
    
    LCD_ShowStringBold(20, 80, 9, 16, (uint8_t *)"Systolic:");
    snprintf(buffer, sizeof(buffer), "%d mmHg", current_data->systolic);
    LCD_ShowStringBold(120, 80, strlen(buffer), 16, (uint8_t *)buffer);
    
    LCD_ShowStringBold(20, 110, 10, 16, (uint8_t *)"Diastolic:");
    snprintf(buffer, sizeof(buffer), "%d mmHg", current_data->diastolic);
    LCD_ShowStringBold(120, 110, strlen(buffer), 16, (uint8_t *)buffer);
    
    LCD_ShowStringBold(20, 140, 5, 16, (uint8_t *)"SpO2:");
    snprintf(buffer, sizeof(buffer), "%d %%", current_data->spo2);
    LCD_ShowStringBold(120, 140, strlen(buffer), 16, (uint8_t *)buffer);
    
    LCD_ShowStringBold(20, 170, 4, 16, (uint8_t *)"SLE:");
    
    
    LCD_ShowStringBold(20, 200, 10, 16, (uint8_t *)"Connected:");
    
    _HW_FillFrame(120, 200, 220, 216, WHITE);
    snprintf(buffer, sizeof(buffer), "%s", sle_client_is_connected() ? "Connected" : "Disconn");
    LCD_ShowStringBold(120, 200, strlen(buffer), 16, (uint8_t *)buffer);
    
    snprintf(buffer, sizeof(buffer), "%d", sle_client_get_connected_count());
    LCD_ShowStringBold(220, 200, strlen(buffer), 16, (uint8_t *)buffer);
    
    connection_info_t *device_info = sle_client_get_connection_info(g_current_display_device);
    if (device_info != NULL && device_info->has_valid_uwb_data) {
        Health_DisplayUwbData();
    }
}


static void Health_DrawLcdBackground(void)
{
    
    if (osMutexAcquire(g_lcd_mutex, 200) != osOK) {
        printf("获取LCD互斥锁失败，放弃绘制背景\r\n");
        return;
    }
    
    
    const char* image_names[] = {"first", "second", "third"};
    printf("绘制背景图片: %s\r\n", image_names[g_current_image_index]);
    
    
    switch (g_current_image_index) {
        case 0: 
            
            ILI9341_Clear(BLACK);
            osDelay(30); 
            LCD_DrawPicture(0, 0, 320, 240, (uint8_t *)gImage_first);
            printf("已绘制first图片\r\n");
            break;
        case 1: 
            ILI9341_Clear(WHITE);
            osDelay(30); 
            
            
            LCD_DrawPicture(0, 0, 40, 40, (uint8_t *)gImage_second);
            printf("已绘制second图片在右上角(0,0)\r\n");
            
            
            LCD_DrawPicture(240, 40, 280, 80, (uint8_t *)gImage_second_1);
            printf("已绘制second_1图片在右下角(240,40)\r\n");
            
            
            LCD_DrawPicture(320, 240, 360, 280, (uint8_t *)gImage_second_1);
            printf("已绘制second_1图片在左下角(320,240)\r\n");
            
            
            Health_RefreshHealthPage();
            break;
        case 2: 
            
            ILI9341_Clear(BLACK);
            osDelay(30); 
            LCD_DrawPicture(0, 0, 320, 240, (uint8_t *)gImage_third);
            printf("已绘制third图片\r\n");
            
            
            g_uwb_red_dot_visible = false;
            printf("已重置UWB红点状态\r\n");
            break;
        default:
            
            ILI9341_Clear(BLACK);
            osDelay(30); 
            LCD_DrawPicture(0, 0, 320, 240, (uint8_t *)gImage_first);
            printf("已绘制默认first图片\r\n");
            break;
    }
    
    osDelay(30); 
    
    
    if (g_current_image_index == 1) {
        
        POINT_COLOR = BLACK;
        BACK_COLOR = WHITE;
    } else {
        
        POINT_COLOR = WHITE;
        BACK_COLOR = BLACK;
    }
    
    osMutexRelease(g_lcd_mutex);
}


static void Health_DisplayHealthData(void)
{
    char buffer[32] = {0};
    static int last_heart_rate = -1;
    static int last_systolic = -1;
    static int last_diastolic = -1;
    static int last_spo2 = -1;
    static bool last_connected = false;
    static uint8_t last_connected_count = 0;

    
    POINT_COLOR = BLACK;
    BACK_COLOR = WHITE;

    health_data_t *current_data = &g_display_health_data[g_current_display_device];

    
    if (current_data->heart_rate != last_heart_rate) {
        _HW_FillFrame(120, 50, 220, 66, WHITE); 
        memset(buffer, 0, sizeof(buffer));
        snprintf(buffer, sizeof(buffer), "%-8d bpm", current_data->heart_rate); 
        LCD_ShowStringBold(120, 50, strlen(buffer), 16, (uint8_t *)buffer);
        last_heart_rate = current_data->heart_rate;
    }

    
    if (current_data->systolic != last_systolic) {
        _HW_FillFrame(120, 80, 220, 96, WHITE);
        memset(buffer, 0, sizeof(buffer));
        snprintf(buffer, sizeof(buffer), "%-8d mmHg", current_data->systolic);
        LCD_ShowStringBold(120, 80, strlen(buffer), 16, (uint8_t *)buffer);
        last_systolic = current_data->systolic;
    }

    
    if (current_data->diastolic != last_diastolic) {
        _HW_FillFrame(120, 110, 220, 126, WHITE);
        memset(buffer, 0, sizeof(buffer));
        snprintf(buffer, sizeof(buffer), "%-8d mmHg", current_data->diastolic);
        LCD_ShowStringBold(120, 110, strlen(buffer), 16, (uint8_t *)buffer);
        last_diastolic = current_data->diastolic;
    }

    
    if (current_data->spo2 != last_spo2) {
        _HW_FillFrame(120, 140, 220, 156, WHITE);
        memset(buffer, 0, sizeof(buffer));
        snprintf(buffer, sizeof(buffer), "%-8d %%", current_data->spo2);
        LCD_ShowStringBold(120, 140, strlen(buffer), 16, (uint8_t *)buffer);
        last_spo2 = current_data->spo2;
    }

    
    bool current_connected = sle_client_is_connected();
    if (current_connected != last_connected) {
        _HW_FillFrame(120, 170, 220, 186, WHITE);
        memset(buffer, 0, sizeof(buffer));
        snprintf(buffer, sizeof(buffer), "%-8s", current_connected ? "Connected" : "Disconn");
        LCD_ShowStringBold(120, 170, strlen(buffer), 16, (uint8_t *)buffer);
        last_connected = current_connected;
    }

    
    uint8_t connected_count = sle_client_get_connected_count();
    if (connected_count != last_connected_count) {
        _HW_FillFrame(120, 200, 220, 216, WHITE);
        memset(buffer, 0, sizeof(buffer));
        snprintf(buffer, sizeof(buffer), "%-8d", connected_count);
        LCD_ShowStringBold(120, 200, strlen(buffer), 16, (uint8_t *)buffer);
        last_connected_count = connected_count;
    }

    
    connection_info_t *device_info = sle_client_get_connection_info(g_current_display_device);
    if (device_info != NULL && device_info->has_valid_uwb_data) {
        Health_DisplayUwbData();
    }
}


static void Health_DisplayUwbData(void)
{
    char buffer[64] = {0};
    
    
    POINT_COLOR = BLACK;
    BACK_COLOR = WHITE;
    
    
    connection_info_t *device_info = sle_client_get_connection_info(g_current_display_device);
    if (device_info == NULL || !device_info->has_valid_uwb_data) {
        return;
    }
    
    sle_uwb_data_t *uwb_data = &device_info->last_uwb_data;
    
    printf("显示设备 %d 的UWB数据: 距离=%dcm, 坐标=(%d,%d), 角度=%.1f°\r\n",
           g_current_display_device, uwb_data->distance, uwb_data->x_coord, 
           uwb_data->y_coord, uwb_data->angle / 10.0);
    
    
    const char* direction = "中心";
    if (uwb_data->x_coord > 5) direction = "右";
    else if (uwb_data->x_coord < -5) direction = "左";
    else if (uwb_data->y_coord > 5) direction = "前";
    else if (uwb_data->y_coord < -5) direction = "后";
    
    
    memset_s(buffer, sizeof(buffer), 0, sizeof(buffer));
    if (sprintf_s(buffer, sizeof(buffer), "UWB Dist: %d cm", uwb_data->distance) > 0) {
        printf("显示UWB距离: %s\r\n", buffer);
        LCD_ShowStringBold(10, 230, strlen(buffer), 16, (uint8_t *)buffer);
    }
    
    
    memset_s(buffer, sizeof(buffer), 0, sizeof(buffer));
    if (sprintf_s(buffer, sizeof(buffer), "UWB Pos: %s", direction) > 0) {
        printf("显示UWB位置: %s\r\n", buffer);
        LCD_ShowStringBold(10, 250, strlen(buffer), 16, (uint8_t *)buffer);
    }
    
    
    memset_s(buffer, sizeof(buffer), 0, sizeof(buffer));
    if (sprintf_s(buffer, sizeof(buffer), "UWB Angle: %.1f°", uwb_data->angle / 10.0) > 0) {
        printf("显示UWB角度: %s\r\n", buffer);
        LCD_ShowStringBold(10, 270, strlen(buffer), 16, (uint8_t *)buffer);
    }
}


static void Health_LcdTask(void)
{
    printf("\r\n===== LCD任务开始执行 =====\r\n");
    
    
    printf("LCD任务等待系统稳定...\r\n");
    osDelay(2000);  
    
    
    printf("初始化SPI和LCD...\r\n");
    app_spi_init_pin();
    printf("SPI引脚初始化完成\r\n");
    
    app_spi_master_init_config();
    printf("SPI主机配置完成\r\n");
    
    printf("初始化ILI9341 LCD...\r\n");
    ILI9341_Init();
    osDelay(100); 
    g_lcd_initialized = true;
    printf("LCD初始化成功!\r\n");
    
    
    g_lcd_mutex = osMutexNew(NULL);
    if (g_lcd_mutex == NULL) {
        printf("创建LCD互斥锁失败!\r\n");
        return;
    }
    printf("LCD互斥锁创建成功\r\n");
    
    
    printf("开始绘制LCD背景...\r\n");
    Health_DrawLcdBackground();
    printf("LCD背景绘制完成\r\n");
    
    printf("LCD任务进入主循环\r\n");
    uint32_t loop_count = 0;
    
    while (1) {
        loop_count++;
        
        
        if (g_key_initialized && (loop_count % 5 == 0)) { 
            
            key_driver_task(&g_key_driver);
            
            
            key_event_t event = key_get_event();
            if (event != KEY_EVENT_NONE) {
                printf("[LCD任务] 检测到按键事件: %d\r\n", event);
                Health_HandleKeyEvent(event);
            }
        }
        
        
        if (loop_count % 100 == 0) {
            if (g_lcd_initialized) {
                
                if (osMutexAcquire(g_lcd_mutex, 50) == osOK) {
                    if (g_current_image_index == 1) {
                        
                        Health_RefreshHealthPage();
                    }
                    osMutexRelease(g_lcd_mutex);
                } else {
                    
                    printf("[LCD任务] 获取互斥锁超时，跳过本次显示更新\r\n");
                }
            }
        }
        
        
        if (loop_count % 6000 == 0) {
            printf("[LCD任务] 运行中... 当前图片索引: %d\r\n", g_current_image_index);
        }
        
        
        osDelay(10);
    }
}


static uint16_t Health_MapUwbCoordToLcd(int16_t uwb_coord, bool is_x_coord)
{
    
    if (is_x_coord) {
        int32_t mapped = 160 + ((int32_t)uwb_coord * 120) / 200;
        if (mapped < g_uwb_red_dot_radius) mapped = g_uwb_red_dot_radius;
        if (mapped > 320 - g_uwb_red_dot_radius) mapped = 320 - g_uwb_red_dot_radius;
        return (uint16_t)mapped;
    } else {
        int32_t mapped = 120 - ((int32_t)uwb_coord * 90) / 200;
        if (mapped < g_uwb_red_dot_radius) mapped = g_uwb_red_dot_radius;
        if (mapped > 240 - g_uwb_red_dot_radius) mapped = 240 - g_uwb_red_dot_radius;
        return (uint16_t)mapped;
    }
}


static void Health_DrawUwbRedDot(uint16_t x, uint16_t y)
{
    if (!g_lcd_initialized) {
        printf("[UWB红点] LCD未初始化，跳过绘制\r\n");
        return;
    }
    
    if (x < g_uwb_red_dot_radius || x > 320 - g_uwb_red_dot_radius ||
        y < g_uwb_red_dot_radius || y > 240 - g_uwb_red_dot_radius) {
        printf("[UWB红点] 坐标超出范围，跳过绘制: (%d, %d)\r\n", x, y);
        return;
    }
    printf("[UWB红点] 绘制实心红点 at (%d, %d)\r\n", x, y);
    LCD_DrawFillCircle(x, y, g_uwb_red_dot_radius, RED);
    g_uwb_red_dot_x = x;
    g_uwb_red_dot_y = y;
    g_uwb_red_dot_visible = true;
}


static void Health_ClearUwbRedDot(void)
{
    if (!g_uwb_red_dot_visible) {
        return;
    }
    printf("[UWB红点] 清除红点 at (%d, %d)\r\n", g_uwb_red_dot_x, g_uwb_red_dot_y);
    
    if (g_current_image_index == 2) {
        
        int16_t x0 = g_uwb_red_dot_x - g_uwb_red_dot_radius;
        int16_t y0 = g_uwb_red_dot_y - g_uwb_red_dot_radius;
        int16_t x1 = g_uwb_red_dot_x + g_uwb_red_dot_radius;
        int16_t y1 = g_uwb_red_dot_y + g_uwb_red_dot_radius;
        if (x0 < 0) x0 = 0;
        if (y0 < 0) y0 = 0;
        if (x1 > 319) x1 = 319;
        if (y1 > 239) y1 = 239;
        
        for (int16_t y = y0; y <= y1; y++) {
            for (int16_t x = x0; x <= x1; x++) {
                
                uint16_t color = ((uint16_t*)gImage_third)[y * 320 + x];
                _HW_DrawPoint(x, y, color);
            }
        }
    } else {
        
        LCD_DrawFillCircle(g_uwb_red_dot_x, g_uwb_red_dot_y, g_uwb_red_dot_radius, BACK_COLOR);
    }
    g_uwb_red_dot_visible = false;
}


static void Health_UpdateUwbRedDot(uint16_t x, uint16_t y)
{
    
    if (g_current_image_index != 2) {
        printf("[UWB红点] 不在第三张图片，跳过红点更新\r\n");
        return;
    }
    
    
    if (!g_lcd_initialized) {
        printf("[UWB红点] LCD未初始化，跳过红点更新\r\n");
        return;
    }
    
    
    if (osMutexAcquire(g_lcd_mutex, 200) != osOK) {
        printf("[UWB红点] 获取LCD互斥锁失败，跳过红点更新\r\n");
        return;
    }
    
    
    Health_ClearUwbRedDot();
    
    
    Health_DrawUwbRedDot(x, y);
    
    osMutexRelease(g_lcd_mutex);
    
    printf("[UWB红点] 红点更新完成: (%d, %d)\r\n", x, y);
}