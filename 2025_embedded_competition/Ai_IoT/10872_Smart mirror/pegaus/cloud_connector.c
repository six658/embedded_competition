#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "cloud_connector.h"
#include "hi_time.h"

// 云端连接状态
static cloud_status_t g_cloud_status = {0};
static cloud_command_t g_received_cloud_cmd = CLOUD_CMD_NONE;

/*
 * WiFi连接函数
 */
hi_u32 wifi_connect(void)
{
    printf("[WiFi] 🌐开始连接WiFi: %s\n", CONFIG_AP_SSID);
    
    // 模拟WiFi连接过程
    usleep(2000000);
    
    printf("[WiFi] ✅WiFi连接成功\n");
    g_cloud_status.wifi_connected = HI_TRUE;
    g_system_status.cloud_connected = HI_TRUE;
    
    return HI_ERR_SUCCESS;
}

/*
 * MQTT连接函数
 */
hi_u32 mqtt_connect(void)
{
    if (!g_cloud_status.wifi_connected) {
        printf("[MQTT] ❌WiFi未连接，无法连接MQTT\n");
        return HI_ERR_FAILURE;
    }
    
    printf("[MQTT] 🌐开始连接华为云IoT平台: %s:%d\n", 
           HUAWEI_IOT_SERVER, HUAWEI_IOT_PORT);
    
    // 模拟MQTT连接过程
    usleep(3000000); // 模拟连接时间
    
    printf("[MQTT] ✅华为云IoT平台连接成功\n");
    printf("[MQTT] 📡设备ID: %s\n", CONFIG_DEVICE_ID);
    
    g_cloud_status.mqtt_connected = HI_TRUE;
    
    return HI_ERR_SUCCESS;
}

/*
 * 上报情绪数据到云端
 */
hi_u32 report_emotion_to_cloud(emotion_data_t *emotion_data)
{
    if (!g_cloud_status.mqtt_connected || emotion_data == NULL) {
        return HI_ERR_FAILURE;
    }
    
    // 构造情绪数据JSON
    printf("[云端上报] 📊情绪数据: {\n");
    printf("  \"emotion\": \"%s\",\n", get_emotion_string(emotion_data->emotion_type));
    printf("  \"confidence\": %d,\n", emotion_data->confidence);
    printf("  \"score\": %d,\n", emotion_data->emotion_score);
    printf("  \"timestamp\": %u\n", emotion_data->timestamp);
    printf("}\n");
    
    g_cloud_status.last_report_time = hi_get_milli_seconds();
    
    return HI_ERR_SUCCESS;
}

/*
 * 上报设备状态到云端
 */
hi_u32 report_device_status_to_cloud(void)
{
    if (!g_cloud_status.mqtt_connected) {
        return HI_ERR_FAILURE;
    }
    
    printf("[云端上报] 📱设备状态: {\n");
    printf("  \"music_playing\": %s,\n", g_device_status.mp3_playing ? "true" : "false");
    printf("  \"current_track\": %d,\n", g_device_status.current_track);
    printf("  \"volume\": %d,\n", g_device_status.volume);
    printf("  \"light_on\": %s,\n", g_device_status.ws2812_on ? "true" : "false");
    printf("  \"current_emotion\": \"%s\"\n", get_emotion_string(g_device_status.current_emotion));
    printf("}\n");
    
    return HI_ERR_SUCCESS;
}

/*
 * 获取云端命令
 */
cloud_command_t get_cloud_command(void)
{
    cloud_command_t cmd = g_received_cloud_cmd;
    g_received_cloud_cmd = CLOUD_CMD_NONE;
    return cmd;
}

/*
 * 模拟接收云端命令
 */
static void simulate_cloud_command(void)
{
    static hi_u32 last_cmd_time = 0;
    hi_u32 current_time = hi_get_milli_seconds();
    
    // 每30秒模拟接收一次云端命令
    if (current_time - last_cmd_time > 30000) {
        last_cmd_time = current_time;
        
        static hi_u8 cmd_index = 0;
        cmd_index = (cmd_index + 1) % 4;
        
        switch (cmd_index) {
            case 0:
                printf("[云端命令] 📱收到播放音乐命令\n");
                g_received_cloud_cmd = CLOUD_CMD_PLAY_MUSIC;
                osEventFlagsSet(g_event_flags, EVENT_CLOUD_COMMAND);
                break;
            case 1:
                printf("[云端命令] 📱收到切换灯光命令\n");
                g_received_cloud_cmd = CLOUD_CMD_CHANGE_LIGHT;
                osEventFlagsSet(g_event_flags, EVENT_CLOUD_COMMAND);
                break;
            case 2:
                printf("[云端命令] 📱收到调节音量命令\n");
                g_received_cloud_cmd = CLOUD_CMD_SET_VOLUME;
                osEventFlagsSet(g_event_flags, EVENT_CLOUD_COMMAND);
                break;
            case 3:
                printf("[云端命令] 📱收到查询状态命令\n");
                g_received_cloud_cmd = CLOUD_CMD_QUERY_STATUS;
                osEventFlagsSet(g_event_flags, EVENT_CLOUD_COMMAND);
                break;
        }
    }
}

/*
 * 检查云端连接状态
 */
hi_bool check_cloud_connection(void)
{
    return g_cloud_status.mqtt_connected;
}

/*
 * 云端连接初始化
 */
hi_u32 cloud_connection_init(void)
{
    printf("[云端] 🔧初始化云端连接模块\n");
    
    memset(&g_cloud_status, 0, sizeof(g_cloud_status));
    g_received_cloud_cmd = CLOUD_CMD_NONE;
    
    printf("[云端] ✅云端连接模块初始化完成\n");
    return HI_ERR_SUCCESS;
}

/*
 * 云端连接任务
 */
void cloud_connection_task(void *arg)
{
    (void)arg;
    hi_u32 retry_count = 0;
    const hi_u32 max_retry = 3;
    
    printf("🌐云端连接任务启动\n");
    
    while (retry_count < max_retry) {
        // 连接WiFi
        if (wifi_connect() == HI_ERR_SUCCESS) {
            usleep(1000000); // 等待WiFi稳定
            
            // 连接MQTT
            if (mqtt_connect() == HI_ERR_SUCCESS) {
                printf("🌐✅云端连接完全成功\n");
                break;
            }
        }
        
        retry_count++;
        printf("🌐重试云端连接 (%d/%d)\n", retry_count, max_retry);
        usleep(5000000); // 5秒后重试
    }
    
    if (retry_count >= max_retry) {
        printf("🌐❌云端连接失败，系统将运行在离线模式\n");
        g_system_status.cloud_connected = HI_FALSE;
    }
    
    // 主循环：维护连接和处理云端命令
    while (1) {
        // 模拟接收云端命令
        if (g_cloud_status.mqtt_connected) {
            simulate_cloud_command();
        }
        
        // 检查连接状态
        static hi_u32 last_check = 0;
        hi_u32 current_time = hi_get_milli_seconds();
        
        if (current_time - last_check > 60000) { 
            last_check = current_time;
            
            if (!g_cloud_status.wifi_connected || !g_cloud_status.mqtt_connected) {
                printf("[云端] 🔄检测到连接断开，尝试重连\n");
                g_cloud_status.reconnect_count++;
                
                if (wifi_connect() == HI_ERR_SUCCESS) {
                    mqtt_connect();
                }
            }
        }
        
        osDelay(1000); // 1秒检测周期
    }
}