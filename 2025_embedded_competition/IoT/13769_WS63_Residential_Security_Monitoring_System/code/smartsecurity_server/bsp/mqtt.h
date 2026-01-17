#ifndef MQTT_H
#define MQTT_H
#include "MQTTClientPersistence.h"
#include "MQTTClient.h"
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "errcode.h"
#include "common_def.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define SERVER_IP_ADDR "ad8ebebfba.st1.iotda-device.cn-east-3.myhuaweicloud.com" // 接入地址
#define SERVER_IP_PORT 1883                                                       // 端口号
#define CLIENT_ID "SmartSecurity_ws__63_0_0_2025070706"                             // 设备id

#define MQTT_CMDTOPIC_SUB "$oc/devices/SmartSecurity_ws__63/sys/commands/set/#" // 平台下发命令

#define MQTT_DATATOPIC_PUB "$oc/devices/SmartSecurity_ws__63/sys/properties/report"                 // 属性上报topic
#define MQTT_CLIENT_RESPONSE "$oc/devices/SmartSecurity_ws__63/sys/commands/response/request_id=%s" // 命令响应topic

#define MQTT_DATA_SEND \
    "{\"services\": [" \
    "{\"service_id\": \"environment\",\"properties\": {" \
    "\"temperature\": %.1f, \"humidity\": %.1f, \"fireStatus\": \"%s\", \"flameValue\": %d, " \
    "\"smoke_alarm\": \"%s\", \"smoke_adc\": %d, \"fanStatus\": %d, \"temperatureThreshold\": %.1f}}, " \
    "{\"service_id\": \"control\",\"properties\": {" \
    "\"is_Body\": \"%s\", \"buzzer\": \"%s\", \"autoMode\": \"%s\", \"is_Steam\": \"%s\", \"steam_adc\": %d, \"windowStatus\": \"%s\"}}" \
    "]}"
    
#define KEEP_ALIVE_INTERVAL 120
#define DELAY_TIME_MS 1000

#define IOT

typedef struct {
    int top;   // 上边距
    int left;  // 下边距
    int hight; // 高
    int width; // 宽
} margin_t;    // 边距类型

// 定义蜂鸣器控制模式枚举
typedef enum {
    BUZZER_MODE_AUTO,     // 自动（由水滴传感器等自动控制）
    BUZZER_MODE_MANUAL    // 手动（由语音/用户主动控制）
} BuzzerMode;

typedef struct message_data {
    uint8_t buzzerStatus; // 状态
    uint8_t is_Body;      // 有人或没人
    uint16_t psData;      // 接近传感器值
    uint8_t smartControl_flag;
    float temperature;  // 新增，原temp
    float humidity;     // 新增，原humi
    uint16_t flameValue;  // 新增：火焰传感器ADC值
    uint8_t fireStatus;   // 新增：火灾状态(0-无火灾，1-有火灾)
    uint8_t is_Steam;      // 水滴检测状态
    uint16_t steam_adc; // [新增] 存储水滴传感器的ADC原始值
    uint16_t smoke_adc; // 新增：烟雾传感器ADC值
    uint8_t smoke_alarm; // 新增：烟雾报警状态(0-无，1-有)
    BuzzerMode buzzerMode;      // 新增：记录蜂鸣器当前控制模式（AUTO / MANUAL）
    char windowStatus[8]; // 新增：窗户状态(0-关，1-开)
    uint8_t fanStatus;       // 新增：风扇状态(0-关，1-开)
    float temperatureThreshold; // 新增：温度阈值
} msg_data_t;
extern msg_data_t sys_msg_data;
extern uint8_t mqtt_conn;
extern uint8_t g_cmdFlag;
extern char g_response_id[100]; // 保存命令id缓冲区
errcode_t mqtt_connect(void);
int mqtt_publish(const char *topic, char *msg);
#endif