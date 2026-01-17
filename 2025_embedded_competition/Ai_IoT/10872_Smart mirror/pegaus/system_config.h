#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

#include <hi_types_base.h>
#include <hi_gpio.h>
#include "cmsis_os2.h"

// 硬件引脚定义
#define LED_STATUS_GPIO         HI_GPIO_IDX_9   // 状态指示LED
#define WS2812_DATA_GPIO        HI_GPIO_IDX_10  // WS2812数据引脚
#define DFPLAYER_TX_GPIO        HI_GPIO_IDX_3   // MP3模块控制引脚
#define ASRPRO_PA3_GPIO         HI_GPIO_IDX_1   // 语音识别PA3
#define ASRPRO_PA6_GPIO         HI_GPIO_IDX_2   // 语音识别PA6
#define HI3516_RX_GPIO          HI_GPIO_IDX_4   // Hi3516通信接收
#define HI3516_TX_GPIO          HI_GPIO_IDX_5   // Hi3516通信发送

// APDS9960 I2C配置
#define APDS9960_I2C_ID         0
#define APDS9960_I2C_ADDR       0x39
#define APDS9960_ID             0xAB

// WS2812配置
#define WS2812_LED_COUNT        12              // LED数量
#define WS2812_RESET_TIME_US    50              // 复位时间

// 串口通信配置
#define UART_BAUDRATE           9600
#define UART_BIT_TIME_US        (1000000 / UART_BAUDRATE)
#define HI3516_BAUDRATE         115200

// 华为云IoT配置
#define CONFIG_AP_SSID          "YourWiFiSSID"
#define CONFIG_AP_PWD           "YourWiFiPassword"
#define CONFIG_DEVICE_ID        "your_device_id"
#define CONFIG_DEVICE_SECRET    "your_device_secret"
#define HUAWEI_IOT_SERVER       "your_iot_server.com"
#define HUAWEI_IOT_PORT         1883

// MQTT主题定义
#define TOPIC_EMOTION_DATA      "/emotion/data"
#define TOPIC_DEVICE_CONTROL    "/device/control"
#define TOPIC_DEVICE_STATUS     "/device/status"

// 事件标志定义
#define EVENT_EMOTION_DETECTED  (1 << 0)
#define EVENT_VOICE_DETECTED    (1 << 1)
#define EVENT_GESTURE_DETECTED  (1 << 2)
#define EVENT_CLOUD_COMMAND     (1 << 3)
#define EVENT_HI3516_DATA       (1 << 4)

// 情绪类型枚举
typedef enum {
    EMOTION_HAPPY = 0,      // 开心
    EMOTION_SAD,            // 悲伤
    EMOTION_ANGRY,          // 愤怒
    EMOTION_FEAR,           // 恐惧
    EMOTION_SURPRISED,      // 惊讶
    EMOTION_NEUTRAL,        // 中性
    EMOTION_UNKNOWN         // 未知
} emotion_type_t;

// 语音命令枚举
typedef enum {
    VOICE_CMD_NONE = 0xFF,
    VOICE_CMD_PLAY = 0x00,
    VOICE_CMD_PAUSE = 0x01,
    VOICE_CMD_NEXT = 0x02,
    VOICE_CMD_PREV = 0x03,
    VOICE_CMD_VOLUME_UP = 0x04,
    VOICE_CMD_VOLUME_DOWN = 0x05
} voice_command_t;

// 手势类型枚举
typedef enum {
    GESTURE_NONE = 0,
    GESTURE_UP,
    GESTURE_DOWN,
    GESTURE_LEFT,
    GESTURE_RIGHT,
    GESTURE_NEAR,
    GESTURE_FAR
} gesture_type_t;

// 云端命令枚举
typedef enum {
    CLOUD_CMD_NONE = 0,
    CLOUD_CMD_PLAY_MUSIC,
    CLOUD_CMD_CHANGE_LIGHT,
    CLOUD_CMD_SET_VOLUME,
    CLOUD_CMD_QUERY_STATUS
} cloud_command_t;

// 情绪数据结构
typedef struct {
    emotion_type_t emotion_type;
    hi_u8 confidence;           // 置信度 0-100
    hi_u32 timestamp;           // 时间戳
    hi_s8 emotion_score;        // 情绪分数 -100到100
} emotion_data_t;

// 设备状态结构
typedef struct {
    hi_bool mp3_playing;
    hi_u8 current_track;
    hi_u8 volume;
    hi_bool ws2812_on;
    hi_u8 light_effect;
    emotion_type_t current_emotion;
} device_status_t;

// 系统状态结构
typedef struct {
    hi_bool hardware_ready;
    hi_bool cloud_connected;
    hi_bool hi3516_connected;
    hi_bool voice_module_ok;
    hi_bool gesture_sensor_ok;
    hi_bool mp3_module_ok;
    hi_bool ws2812_ok;
} system_status_t;

// 全局变量声明
extern osEventFlagsId_t g_event_flags;
extern system_status_t g_system_status;
extern emotion_data_t g_current_emotion;
extern device_status_t g_device_status;

#endif // SYSTEM_CONFIG_H