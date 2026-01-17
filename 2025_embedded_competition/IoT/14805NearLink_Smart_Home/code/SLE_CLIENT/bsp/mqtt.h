/*
 * Copyright (c) 2024 Beijing HuaQingYuanJian Education Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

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
#define SERVER_IP_ADDR "c8a6df1e38.st1.iotda-device.cn-north-4.myhuaweicloud.com" // 接入地址   
#define SERVER_IP_PORT 8883                                                       // 端口号
#define CLIENT_ID "FS_Hi3863_Smart_Home_0_0_2025052712"                                      // 设备id

#define MQTT_CMDTOPIC_SUB "$oc/devices/68272c9184adf27cda59559f/sys/commands/#" // 平台下发命令

//#define MQTT_DATATOPIC_PUB "$oc/devices/68272c9184adf27cda59559f/sys/properties/report"                 // 属性上报topic
#define MQTT_DATATOPIC_PUB "device/smarthome/data"                 // 属性上报topic
#define MQTT_CLIENT_RESPONSE "$oc/devices/68272c9184adf27cda59559f/sys/commands/response/request_id=%s" // 命令响应topic

// #define SERVER_IP_ADDR "c75a4f1749.st1.iotda-device.cn-north-4.myhuaweicloud.com" // 接入地址
// #define SERVER_IP_PORT 1883                                                       // 端口号
// #define CLIENT_ID "682b57f59314d118511d718d_0d000721_0_0_2025051916"                                      // 设备id

// #define MQTT_CMDTOPIC_SUB "$oc/devices/682b57f59314d118511d718d_0d000721/sys/commands/#" // 平台下发命令

// #define MQTT_DATATOPIC_PUB "$oc/devices/682b57f59314d118511d718d_0d000721/sys/properties/report"                 // 属性上报topic
// #define MQTT_CLIENT_RESPONSE "$oc/devices/682b57f59314d118511d718d_0d000721/sys/commands/response/request_id=%s" // 命令响应topic

// #define MQTT_DATA_SEND                                                                                           
//     "{\"services\": [{\"service_id\": \"base\",\"properties\": {\"humidity\" : \"%.1f\",\"temperature\" : "  
//     "\"%.1f\",\"isFanOpen\" : \"%d\" , \"AirQuality\" : \"%d\",\"DoorAlertMode\" : \"%d\", \"fan_level\" : \"%d\", \"alsData\" : \"%d\" ,   \"is_Body\" : \"%d\" , " 
//     "\"lamp_state\" : \"%d\" ,\"temp_threshold\" : \"%d\" , \"ps_threshold\" : \"%d\" ,   \"beep\" : \"%d\",\"isFire\" : \"%d\"}}]}" // 属性上报部分


#define MQTT_DATA_SEND                                                                                           \
    "{\"services\": [{\"service_id\": \"base\",\"properties\": {\"isFanOpen\":\"%d\",\"isFanAirOpen\":\"%d\",\"beep_status\" : \"%d\",\
     \"lamp_state\" : \"%d\",\"fan_level\" : \"%d\", \"DoorAlertMode\" : \"%d\",\"isPeopleAroundDoor\":\"%d\", \"isAlertOn\" : \"%d\",\
     \"isHumidifierOpen\":\"%d\",\"isDoorOpen\":\"%d\",\"isAirDamage\":\"%d\",\"isLamp_livingroomOn\":\"%d\",\"isLamp_bedroomOn\":\"%d\",\
     \"isLamp_kitchenOn\":\"%d\",\"isLamp_toiletOn\":\"%d\",\"isCurtainOpen\":\"%d\",\"humidity\":\"%.1f\",\"temperature\":\"%.1f\",\
     \"humidity2\":\"%.1f\",\"temperature2\":\"%.1f\",\"is_Body\":\"%d\",\"isFire\":\"%d\",\"selectedMode\":\"%d\",\
     \"AirQuality\":\"%d\",\"AirQuality2\":\"%d\",\"irData\":\"%d\",\"irData2\":\"%d\",\"alsData\":\"%d\",\
     \"alsData2\":\"%d\",\"touch_key\":\"%d\",\"psData\":\"%d\",\"psData2\":\"%d\",\"temperatureThresholdMax\":\"%.1f\",\
     \"ps_threshold_value\":\"%d\",\"als_threshold_value\":\"%d\",\"humidityThresholdMin\":\"%.1f\"}}]}" // 属性上报部分


#define KEEP_ALIVE_INTERVAL 120
#define DELAY_TIME_MS 100

#define IOT
typedef struct {
    float temperatureThresholdMax;
    uint16_t ps_threshold_value;
    uint16_t als_threshold_value;
    float humidityThresholdMax;//湿度上限
} sensor_threshold;

typedef struct {
    int top;   // 上边距
    int left;  // 下边距
    int width; // 宽
    int hight; // 高
} margin_t;    // 边距类型

typedef struct peripheral_statues{
    bool isFanOpen;//空调风扇状态
    bool isFanAirOpen;//排气扇
    bool beep_status;//蜂鸣器状态
    bool lamp_state;//运行指示灯状态
    uint8_t fan_level;//风扇强度
    uint8_t DoorAlertMode;//门禁报警模式
    bool isPeopleAroundDoor;//门边是否有人
    bool isAlert;//是否启用蜂鸣器报警
    bool isHumidifierOpen;//加湿器状态
    bool air_conditioning;//空调状态
    bool isDoorOpen;//门的状态
    bool isAirDamage;//空气是否危险
    bool isLamp_livingroomOn;
    bool isLamp_bedroomOn;
    bool isLamp_kitchenOn;
    bool isLamp_toiletOn;
    bool isCurtainOpen;//窗帘
}peripheral_statues_t;

typedef struct message_data {
    float humidity;    // 湿度值
    float temperature; // 温度值
    float humidity2;    // 湿度值2
    float temperature2; // 温度值2
    bool is_Body;   // 有人或没人
    bool isFire;   // 有火或没火
    uint8_t selectedMode;//模式选择
    uint32_t AirQuality;//空气质量
    uint32_t AirQuality2;//空气质量2
    uint16_t irData;
    uint16_t irData2;//红外强度2
    uint16_t alsData;
    uint16_t alsData2;//光强2
    uint8_t touch_key;
    uint16_t psData; // 接近传感器值
    uint16_t psData2; // 接近传感器值2
    sensor_threshold threshold_value;
} msg_data_t;

extern msg_data_t sys_msg_data; // 传感器的数据
extern peripheral_statues_t my_peripheral_statues;
extern uint8_t mqtt_conn;
extern uint8_t g_cmdFlag;
extern char g_response_id[100]; // 保存命令id缓冲区
extern uint8_t emergency_ventilation;
errcode_t mqtt_connect(void);
int mqtt_publish(const char *topic, char *msg);
#endif