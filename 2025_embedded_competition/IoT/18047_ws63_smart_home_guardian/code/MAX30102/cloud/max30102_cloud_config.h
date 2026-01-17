#ifndef MAX30102_CLOUD_CONFIG_H
#define MAX30102_CLOUD_CONFIG_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// WiFi配置 - 请根据您的网络环境修改
#define CONFIG_WIFI_SSID "201小窝"       // 修改为您的WiFi名称
#define CONFIG_WIFI_PWD "DCOaaa201"       // 修改为您的WiFi密码

// MQTT服务器配置 - 华为云IoT平台（基于官方Demo格式）
#define MQTT_BROKER_HOST "346adceab9.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define MQTT_BROKER_PORT 8883
#define MQTT_CLIENT_ID "68689ec132771f177b48f6ab_MAX30102_0_0_2025070506"
#define MQTT_USERNAME "68689ec132771f177b48f6ab_MAX30102"
#define MQTT_PASSWORD "33e1f2136e33b688c57bf0cca96cdd498eb426fc5a06d6a33c5d89932ffd58fa"

// MQTT主题配置
#define MQTT_TOPIC "max30102/data"
#define MQTT_TOPIC_PREFIX "$oc/devices/"
#define MQTT_PROPERTIES_TOPIC "/sys/properties/report"
#define MQTT_COMMANDS_TOPIC "/sys/commands/#"

// 数据上传配置
#define UPLOAD_INTERVAL_MS 5000    // 数据上传间隔(毫秒)
#define MAX30102_SERVICE_ID "max30102"  // 服务ID

// 任务配置
#define MAX30102_CLOUD_TASK_PRIO 24
#define MAX30102_CLOUD_TASK_STACK_SIZE 0x2000

// 消息队列配置
#define MSG_QUEUE_SIZE 32

// 数据格式定义（基于官方Demo的MQTT_msg结构）
typedef struct {
    int msg_type;
    char heart_rate[16];
    char spo2[16];
    char temperature[16];
    char red_led[16];
    char ir_led[16];
    char timestamp[32];
    char *receive_payload;
} MAX30102_cloud_msg_t;

// 消息类型定义
#define MAX30102_MSG_REPORT    1
#define MAX30102_MSG_COMMAND   2

#endif // MAX30102_CLOUD_CONFIG_H 