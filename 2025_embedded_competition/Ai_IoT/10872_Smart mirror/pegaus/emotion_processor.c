#include <stdio.h>
#include <string.h>
#include "emotion_processor.h"
#include "hardware_manager.h"
#include "cloud_connector.h"
#include "hi_time.h"

// 情绪字符串映射表
static const char* emotion_strings[] = {
    "开心", "悲伤", "愤怒", "恐惧", "惊讶", "中性", "未知"
};

// 全局变量
static voice_command_t g_voice_command = VOICE_CMD_NONE;
static gesture_type_t g_gesture_command = GESTURE_NONE;
static cloud_command_t g_cloud_cmd = CLOUD_CMD_NONE;

/*
 * 从Hi3516接收情绪数据
 */
hi_u32 receive_emotion_from_hi3516(emotion_data_t *emotion_data)
{
    // 模拟从Hi3516接收情绪数据的逻辑
    // 实际实现需要通过串口通信接收JSON数据并解析
    
    static hi_u32 last_emotion_time = 0;
    static emotion_type_t last_emotion = EMOTION_NEUTRAL;
    hi_u32 current_time = hi_get_milli_seconds();
    
    // 模拟每5秒变化一次情绪（实际应该从Hi3516接收）
    if (current_time - last_emotion_time > 5000) {
        last_emotion_time = current_time;
        
        // 模拟情绪变化
        last_emotion = (last_emotion + 1) % 6;
        
        emotion_data->emotion_type = last_emotion;
        emotion_data->confidence = 85;
        emotion_data->timestamp = current_time;
        emotion_data->emotion_score = (last_emotion == EMOTION_HAPPY) ? 80 : 
                                     (last_emotion == EMOTION_SAD) ? -60 : 0;
        
        printf("[Hi3516] 接收到情绪数据: %s (置信度:%d%%)\n", 
               get_emotion_string(last_emotion), emotion_data->confidence);
        
        return HI_ERR_SUCCESS;
    }
    
    return HI_ERR_FAILURE;
}

/*
 * 处理情绪数据
 */
void process_emotion_data(emotion_data_t *emotion_data)
{
    if (emotion_data == NULL) {
        return;
    }
    
    // 更新全局情绪状态
    g_current_emotion = *emotion_data;
    
    printf("[情绪处理] 处理情绪: %s, 分数: %d\n", 
           get_emotion_string(emotion_data->emotion_type), 
           emotion_data->emotion_score);
    
    // 更新设备状态
    g_device_status.current_emotion = emotion_data->emotion_type;
}

/*
 * 获取情绪字符串
 */
const char* get_emotion_string(emotion_type_t emotion)
{
    if (emotion >= sizeof(emotion_strings) / sizeof(emotion_strings[0])) {
        return emotion_strings[EMOTION_UNKNOWN];
    }
    return emotion_strings[emotion];
}

/*
 * 处理语音命令
 */
void process_voice_command(void)
{
    g_voice_command = read_voice_command();
    
    if (g_voice_command != VOICE_CMD_NONE) {
        printf("[语音控制] 执行命令: 0x%02X\n", g_voice_command);
        
        switch (g_voice_command) {
            case VOICE_CMD_PLAY:
                music_control(0x03); // 播放/暂停
                break;
            case VOICE_CMD_PAUSE:
                music_control(0x03); // 播放/暂停
                break;
            case VOICE_CMD_NEXT:
                music_control(0x01); // 下一首
                break;
            case VOICE_CMD_PREV:
                music_control(0x02); // 上一首
                break;
            case VOICE_CMD_VOLUME_UP:
                music_control(0x04); // 音量增加
                break;
            case VOICE_CMD_VOLUME_DOWN:
                music_control(0x05); // 音量减小
                break;
            default:
                break;
        }
        
        g_voice_command = VOICE_CMD_NONE;
    }
}

/*
 * 处理手势命令
 */
void process_gesture_command(void)
{
    g_gesture_command = read_gesture();
    
    if (g_gesture_command != GESTURE_NONE) {
        printf("[手势控制] 执行手势: %d\n", g_gesture_command);
        
        switch (g_gesture_command) {
            case GESTURE_RIGHT:
                music_control(0x01); // 下一首
                break;
            case GESTURE_LEFT:
                music_control(0x02); // 上一首
                break;
            case GESTURE_UP:
                music_control(0x04); // 音量增加
                break;
            case GESTURE_DOWN:
                music_control(0x05); // 音量减小
                break;
            case GESTURE_NEAR:
                music_control(0x03); // 播放/暂停
                break;
            case GESTURE_FAR:
                turn_off_all_lights(); // 关闭灯光
                break;
            default:
                break;
        }
        
        g_gesture_command = GESTURE_NONE;
    }
}

/*
 * 处理云端命令
 */
void process_cloud_command(void)
{
    g_cloud_cmd = get_cloud_command();
    
    if (g_cloud_cmd != CLOUD_CMD_NONE) {
        printf("[云端控制] 执行命令: %d\n", g_cloud_cmd);
        
        switch (g_cloud_cmd) {
            case CLOUD_CMD_PLAY_MUSIC:
                music_control(0x03); // 播放/暂停
                break;
            case CLOUD_CMD_CHANGE_LIGHT:
                // 切换灯光效果
                if (g_device_status.ws2812_on) {
                    turn_off_all_lights();
                } else {
                    set_emotion_lighting(g_current_emotion.emotion_type);
                }
                break;
            case CLOUD_CMD_SET_VOLUME:
                music_control(0x04); // 音量调节（简化处理）
                break;
            case CLOUD_CMD_QUERY_STATUS:
                report_device_status_to_cloud();
                break;
            default:
                break;
        }
        
        g_cloud_cmd = CLOUD_CMD_NONE;
    }
}

/*
 * 更新系统状态
 */
void update_system_status(void)
{
    // 检查各模块状态
    g_system_status.hardware_ready = HI_TRUE;
    
    // 检查云端连接状态
    g_system_status.cloud_connected = check_cloud_connection();
    
    // 检查各硬件模块状态
    g_system_status.voice_module_ok = check_voice_module();
    g_system_status.gesture_sensor_ok = check_gesture_sensor();
    g_system_status.mp3_module_ok = HI_TRUE;
    g_system_status.ws2812_ok = HI_TRUE;
}

/*
 * 打印系统状态
 */
void print_system_status(void)
{
    printf("\n=================== 系统状态 ===================\n");
    printf("🔗 云端连接: %s\n", g_system_status.cloud_connected ? "✅已连接" : "❌未连接");
    printf("🧠 Hi3516连接: %s\n", g_system_status.hi3516_connected ? "✅已连接" : "❌未连接");
    printf("🎤 语音模块: %s\n", g_system_status.voice_module_ok ? "✅正常" : "❌异常");
    printf("👋 手势传感器: %s\n", g_system_status.gesture_sensor_ok ? "✅正常" : "❌异常");
    printf("🎵 MP3模块: %s\n", g_system_status.mp3_module_ok ? "✅正常" : "❌异常");
    printf("💡 WS2812灯带: %s\n", g_system_status.ws2812_ok ? "✅正常" : "❌异常");
    printf("\n================== 设备状态 ====================\n");
    printf("🎭 当前情绪: %s\n", get_emotion_string(g_device_status.current_emotion));
    printf("🎵 音乐播放: %s (第%d首)\n", 
           g_device_status.mp3_playing ? "▶️播放中" : "⏸️已停止",
           g_device_status.current_track);
    printf("🔊 音量: %d/30\n", g_device_status.volume);
    printf("💡 灯光: %s\n", g_device_status.ws2812_on ? "✅开启" : "❌关闭");
    printf("================================================\n\n");
}