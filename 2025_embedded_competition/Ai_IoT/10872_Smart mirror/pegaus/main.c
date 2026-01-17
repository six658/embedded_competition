#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_gpio.h"
#include "hi_time.h"
#include "emotion_processor.h"
#include "hardware_manager.h"
#include "cloud_connector.h"
#include "system_config.h"

osEventFlagsId_t g_event_flags;
system_status_t g_system_status = {0};
emotion_data_t g_current_emotion = {0};
device_status_t g_device_status = {0};

/*
 * 情绪数据处理任务
 */
void emotion_processing_task(void *arg)
{
    (void)arg;
    emotion_data_t emotion_data;
    
    printf("🧠情绪处理任务启动\n");
    
    while (1) {
        // 等待Hi3516情绪数据
        if (receive_emotion_from_hi3516(&emotion_data) == HI_ERR_SUCCESS) {
            process_emotion_data(&emotion_data);
            
            // 触发情绪响应
            osEventFlagsSet(g_event_flags, EVENT_EMOTION_DETECTED);
            
            // 上报到华为云
            if (g_system_status.cloud_connected) {
                report_emotion_to_cloud(&emotion_data);
            }
        }
        
        osDelay(100);
    }
}

/*
 * 多模态交互控制任务
 */
void interaction_control_task(void *arg)
{
    (void)arg;
    hi_u32 flags;
    
    printf("🎮交互控制任务启动\n");
    
    while (1) {
        flags = osEventFlagsWait(g_event_flags, 
                                EVENT_EMOTION_DETECTED | EVENT_VOICE_DETECTED | 
                                EVENT_GESTURE_DETECTED | EVENT_CLOUD_COMMAND,
                                osFlagsWaitAny, osWaitForever);
        
        // 处理情绪变化
        if (flags & EVENT_EMOTION_DETECTED) {
            printf("[情绪响应] 检测到情绪变化: %s\n", get_emotion_string(g_current_emotion.emotion_type));
            
            // 播放对应情绪音乐
            play_emotion_music(g_current_emotion.emotion_type);
            
            // 设置对应灯光效果
            set_emotion_lighting(g_current_emotion.emotion_type);
        }
        
        // 处理语音识别
        if (flags & EVENT_VOICE_DETECTED) {
            process_voice_command();
        }
        
        // 处理手势识别
        if (flags & EVENT_GESTURE_DETECTED) {
            process_gesture_command();
        }
        
        // 处理云端命令
        if (flags & EVENT_CLOUD_COMMAND) {
            process_cloud_command();
        }
    }
}

/*
 * 系统监控任务
 */
void system_monitor_task(void *arg)
{
    (void)arg;
    printf("📊系统监控任务启动\n");
    
    while (1) {
        // 更新系统状态
        update_system_status();
        
        // 定期上报设备状态
        if (g_system_status.cloud_connected) {
            report_device_status_to_cloud();
        }
        
        // 输出系统状态
        print_system_status();
        
        osDelay(30000); // 30秒监控周期
    }
}

/*
 * 系统初始化函数
 */
static void system_init(void)
{
    osThreadAttr_t attr;
    
    printf("\n========================================================\n");
    printf("  🎭 Hi3861多模态情绪交互系统                          \n");
    printf("  📌 版本: V1.0 - 华为云版                            \n");
    printf("  🌟 功能: 情绪识别+音乐播放+灯光效果+多模态交互        \n");
    printf("========================================================\n\n");
    
    // 创建事件标志
    g_event_flags = osEventFlagsNew(NULL);
    if (g_event_flags == NULL) {
        printf("❌错误: 无法创建事件标志\n");
        return;
    }
    
    // 硬件初始化
    if (hardware_system_init() != HI_ERR_SUCCESS) {
        printf("❌硬件初始化失败\n");
        return;
    }
    
    // 云端连接初始化
    if (cloud_connection_init() != HI_ERR_SUCCESS) {
        printf("❌云端连接初始化失败\n");
    }
    
    // 初始化设备状态
    g_device_status.volume = 15;
    g_device_status.current_track = 1;
    g_device_status.mp3_playing = HI_FALSE;
    g_device_status.ws2812_on = HI_FALSE;
    g_device_status.current_emotion = EMOTION_NEUTRAL;
    
    // 创建任务
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    
    // 情绪处理任务
    attr.name = "emotion_task";
    attr.stack_size = 3072;
    attr.priority = osPriorityHigh;
    osThreadNew((osThreadFunc_t)emotion_processing_task, NULL, &attr);
    
    // 交互控制任务
    attr.name = "control_task";
    attr.stack_size = 2048;
    attr.priority = osPriorityNormal;
    osThreadNew((osThreadFunc_t)interaction_control_task, NULL, &attr);
    
    // 硬件管理任务
    attr.name = "hardware_task";
    attr.stack_size = 2048;
    attr.priority = osPriorityNormal;
    osThreadNew((osThreadFunc_t)hardware_management_task, NULL, &attr);
    
    // 云端连接任务
    attr.name = "cloud_task";
    attr.stack_size = 4096;
    attr.priority = osPriorityAboveNormal;
    osThreadNew((osThreadFunc_t)cloud_connection_task, NULL, &attr);
    
    // 系统监控任务
    attr.name = "monitor_task";
    attr.stack_size = 1024;
    attr.priority = osPriorityLow;
    osThreadNew((osThreadFunc_t)system_monitor_task, NULL, &attr);
    
    printf("\n=== ✅系统启动完成 ===\n");
    printf("\n📋 功能说明:\n");
    printf("🧠 Hi3516情绪识别 → Hi3861情绪响应\n");
    printf("🎤 ASRPRO语音识别 → 语音控制\n");
    printf("👋 APDS9960手势识别 → 手势控制\n");
    printf("🎵 MP3情绪音乐播放\n");
    printf("💡 WS2812情绪灯光效果\n");
    printf("🌐 华为云IoT远程控制\n");
    printf("====================================\n\n");
}

SYS_RUN(system_init);