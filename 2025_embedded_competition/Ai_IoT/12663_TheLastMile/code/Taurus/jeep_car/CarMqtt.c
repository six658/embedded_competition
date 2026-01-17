#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <sys/time.h>
#include <sys/select.h>
#include <errno.h>
#include <math.h>
#include <sys/prctl.h>
#include <limits.h>
#include "sample_comm.h"
#include "hi_mipi_tx.h"
#include "CarUtil.h"
#include "autoconf.h"
#include "../rtsp_lib/rtsp_demo.h"
#include "CarLcd.h"
#include "CarButton.h"
#include "app_callbacks.h"
#include "../mp4_lib/mp4v2.h"
#include <stdint.h>
#include <sys/timerfd.h>
#include "CarTimer.h"
#include "CarMqtt.h"
#include "CarUart.h"
#include <time.h>
#include <sys/time.h>
#include <stdlib.h>
#include "../mqtt_lib/common/mqtt_log.h"
#include "../mqtt_lib/mqttclient/mqttclient.h"
// #include <cjson/cJSON.h> // 推荐使用 cJSON 库解析复杂消息

#define CLIENT_ID "car"
#define USER_NAME "car"
#define PASSWORD  "car"

// 控制命令枚举
typedef enum {
    CMD_UNKNOWN = 0,
    CMD_AUDIO_ON,
    CMD_AUDIO_OFF,
    CMD_LEFT_LIGHT_ON,
    CMD_LEFT_LIGHT_OFF,
    CMD_RIGHT_LIGHT_ON,
    CMD_RIGHT_LIGHT_OFF,
    CMD_DETECT_ON,
    CMD_DETECT_OFF,
    CMD_FORWARD,
    CMD_BACKWARD,
    CMD_LEFT,
    CMD_RIGHT,
    CMD_STOP,
    CMD_RECORD_ON,
    CMD_RECORD_OFF
} ControlCommand;

// 解析控制命令（不区分大小写）
static ControlCommand parse_control_command(const char* cmd)
{
    // 转换为小写以支持不区分大小写的匹配
    char lower_cmd[64];
    const char *p = cmd;
    char *q = lower_cmd;
    
    while (*p && q < lower_cmd + sizeof(lower_cmd) - 1) {
        *q++ = tolower((unsigned char)*p++);
    }
    *q = '\0';
    
    // 命令匹配
    if (strstr(lower_cmd, "audioon") != NULL || strstr(lower_cmd, "audio_on") != NULL) 
        return CMD_AUDIO_ON;
    
    if (strstr(lower_cmd, "audiooff") != NULL || strstr(lower_cmd, "audio_off") != NULL) 
        return CMD_AUDIO_OFF;
    
    if (strstr(lower_cmd, "llighton") != NULL || strstr(lower_cmd, "left_light_on") != NULL) 
        return CMD_LEFT_LIGHT_ON;
    
    if (strstr(lower_cmd, "llightoff") != NULL || strstr(lower_cmd, "left_light_off") != NULL) 
        return CMD_LEFT_LIGHT_OFF;
    
    if (strstr(lower_cmd, "rlighton") != NULL || strstr(lower_cmd, "right_light_on") != NULL) 
        return CMD_RIGHT_LIGHT_ON;
    
    if (strstr(lower_cmd, "rlightoff") != NULL || strstr(lower_cmd, "right_light_off") != NULL) 
        return CMD_RIGHT_LIGHT_OFF;
    
    if (strstr(lower_cmd, "yoloon") != NULL || strstr(lower_cmd, "detect_on") != NULL) 
        return CMD_DETECT_ON;
    
    if (strstr(lower_cmd, "yolooff") != NULL || strstr(lower_cmd, "detect_off") != NULL) 
        return CMD_DETECT_OFF;
    
    if (strstr(lower_cmd, "forward") != NULL) 
        return CMD_FORWARD;
    
    if (strstr(lower_cmd, "back") != NULL) 
        return CMD_BACKWARD;
    
    if (strstr(lower_cmd, "left") != NULL) 
        return CMD_LEFT;
    
    if (strstr(lower_cmd, "right") != NULL) 
        return CMD_RIGHT;
    
    if (strstr(lower_cmd, "stop") != NULL) 
        return CMD_STOP;

    if (strstr(lower_cmd, "openaudio") != NULL) 
        return CMD_RECORD_ON;

    if (strstr(lower_cmd, "closeaudio") != NULL) 
        return CMD_RECORD_OFF;

    return CMD_UNKNOWN;
}

// 处理控制命令
static void handle_control_command(const char* payload)
{
    // 解析命令类型
    ControlCommand cmd = parse_control_command(payload);
    
    // 执行相应操作
    switch (cmd) {
        case CMD_AUDIO_ON:
            g_audio_send = 1;
            sem_post(&g_audio_sem);
            MQTT_LOG_I("音频已开启");
            break;

        case CMD_AUDIO_OFF:
            g_audio_send = 0;
            MQTT_LOG_I("音频已关闭");
            break;
            
        case CMD_RECORD_ON:
            g_audio_recv = 1;
            sem_post(&g_audioRecv_sem);
            MQTT_LOG_I("播放远程声音已开启");
            break;

        case CMD_RECORD_OFF:
            g_audio_recv = 0;
            MQTT_LOG_I("播放远程声音已关闭");
            break;

        case CMD_LEFT_LIGHT_ON:
            // g_left_light = 1;
            MQTT_LOG_I("左转向灯已开启");
            break;
            
        case CMD_LEFT_LIGHT_OFF:
            // g_left_light = 0;
            MQTT_LOG_I("左转向灯已关闭");
            break;
            
        case CMD_RIGHT_LIGHT_ON:
            // g_right_light = 1;
            MQTT_LOG_I("右转向灯已开启");
            break;
            
        case CMD_RIGHT_LIGHT_OFF:
            // g_right_light = 0;
            MQTT_LOG_I("右转向灯已关闭");
            break;
            
        case CMD_DETECT_ON:
            // g_target_detect = 1;
            MQTT_LOG_I("目标检测已开启");
            break;
            
        case CMD_DETECT_OFF:
            // g_target_detect = 0;
            MQTT_LOG_I("目标检测已关闭");
            break;
            
        case CMD_FORWARD:
            UartSend(CarUartFd,"Forward",strlen("Forward"));
            MQTT_LOG_I("向串口发送前进命令");
            break;
            
        case CMD_BACKWARD:
            MQTT_LOG_I("后退命令");
            break;
            
        case CMD_LEFT:
            MQTT_LOG_I("左转命令");
            break;
            
        case CMD_RIGHT:
            MQTT_LOG_I("右转命令");
            break;
            
        case CMD_STOP:
            MQTT_LOG_I("停止命令");
            break;
            
        case CMD_UNKNOWN:
        default:
        {
            time_t rawtime;
            struct tm *timeinfo;
            char buffer[80];
            char tz_abbr[6] = {0}; // 存储时区缩写（如CST）
            time(&rawtime);
            timeinfo = localtime(&rawtime);

            // 生成时间戳（格式：yyyy-MM-dd HH:mm:ss）
            strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", timeinfo);
            // 获取时区缩写（兼容不同系统）
            strftime(tz_abbr, sizeof(tz_abbr), "%Z", timeinfo);  // 标准方法
            // 组合完整时间戳并打印
            printf("[%s %s]\n", buffer, tz_abbr);  // 格式示例：[2025-07-03 14:30:45 CST]
            MQTT_LOG_W("未知控制命令: %s,当前时间为[%s,%s]", payload,buffer,tz_abbr);
            break;
        }
    }
}

static void control_handler(void* client, message_data_t* msg)
{
    (void) client;
    // MQTT_LOG_I("-----------------------------------------------------------------------------------");
    // MQTT_LOG_I("%s:%d %s()...\ntopic: %s\nmessage:%s", __FILE__, __LINE__, __FUNCTION__, msg->topic_name, (char*)msg->message->payload);
    // MQTT_LOG_I("-----------------------------------------------------------------------------------");

    // 1. 解析主题和消息
    const char* topic = msg->topic_name;
    const char* payload = (char*)msg->message->payload;

    MQTT_LOG_I("收到MQTT消息 - 主题: %s, 内容: %s", topic, payload);

    // 根据主题路由处理
    if (strcmp(topic, "app/control") == 0) 
        handle_control_command(payload);
    // else if (strcmp(topic, "app/temperature") == 0) 
    //     handle_temperature_data(payload);
    else 
        MQTT_LOG_W("未知主题: %s", topic);
    
}

void MQTT_Init(void)
{
    mqtt_client_t *client = NULL;
    mqtt_log_init();
    client = mqtt_lease();

    mqtt_set_port(client, "1883");
    mqtt_set_host(client, "192.140.166.104");
    mqtt_set_client_id(client, CLIENT_ID);
    mqtt_set_user_name(client, USER_NAME);
    mqtt_set_password(client, PASSWORD);
    mqtt_set_clean_session(client, 1);

    mqtt_connect(client);

    mqtt_subscribe(client, "app/control", QOS0, control_handler);
}