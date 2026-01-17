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
#define SERVER_IP_ADDR "2c478f8bd0.st1.iotda-device.cn-north-4.myhuaweicloud.com" // 接入地址
#define SERVER_IP_PORT 1883                                                       // 端口号
#define CLIENT_ID "home_0_0_2025070103"                                      // 设备id

#define MQTT_CMDTOPIC_SUB "$oc/devices/home/sys/commands/#" // 平台下发命令

#define MQTT_DATATOPIC_PUB "$oc/devices/home/sys/properties/report"                 // 属性上报topic
#define MQTT_CLIENT_RESPONSE "$oc/devices/home/sys/commands/response/request_id=%s" // 命令响应topic

#define MQTT_DATA_SEND                                                                                           \
    "{\"services\": [{\"service_id\": \"control\",\"properties\": {\"humidity\" : \"%.1f\",\"temperature\" : "      \
    "\"%.1f\",\"autoMode\" : \"%s\" ,  \"alsData\" : \"%d\" ,   \"is_Body\" : \"%s\" , " \
    "\"lamp_state\" : \"%s\" ,\"temp_threshold\" : \"%d\" , \"ps_threshold\" : \"%d\" ,   \"beep\" : \"%s\" , " \
    "\"fg\" : \"%s\",\"TVOC\" : \"%d\" , \"AC_Status\" : \"%s\" }}]}" // 属性上报部分

#define KEEP_ALIVE_INTERVAL 120
#define DELAY_TIME_MS 100

#define IOT
typedef struct {
    uint16_t temp_threshold_value;
    uint16_t ps_threshold_value;
    uint16_t als_threshold_value;
    uint16_t TVOC_threshold_value;
} sensor_threshold;

typedef struct {
    int top;   // 上边距
    int left;  // 下边距
    int width; // 宽
    int hight; // 高
} margin_t;    // 边距类型
typedef struct message_data {
    uint8_t AC_Status; // 空调的状态
    uint8_t beep_status;// 蜂鸣器的状态
    float humidity;    // 湿度值
    float temperature; // 温度值
    uint8_t is_Body;   // 有人或没人
    uint8_t lamp_state;// 灯的状态
    uint8_t lamp;
    uint8_t AC;
    uint16_t irData;    // 红外数据
    uint16_t alsData;      //光照数据
    uint16_t TVOC;      //TVOC数据
    uint8_t fg;
    uint16_t CO2; //
    uint8_t touch_key;  // 按键状态
    uint16_t psData; // 接近传感器值
    uint8_t smartControl_flag;// 智能控制标志
    sensor_threshold threshold_value;   // 传感器阈值
} msg_data_t;

extern msg_data_t sys_msg_data; // 传感器的数据
extern uint8_t mqtt_conn;
extern uint8_t g_cmdFlag;
extern char g_response_id[100]; // 保存命令id缓冲区
errcode_t mqtt_connect(void);
int mqtt_publish(const char *topic, char *msg);
#endif