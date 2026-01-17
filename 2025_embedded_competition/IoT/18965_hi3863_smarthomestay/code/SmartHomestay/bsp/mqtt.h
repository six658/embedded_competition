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
#include "pwm.h"

#define SERVER_IP_ADDR "2b080e81a1.st1.iotda-device.cn-east-3.myhuaweicloud.com"
#define SERVER_IP_PORT 1883
#define CLIENT_ID "685d57097d33413cbac809dd_smarthome_0_0_2025070418"

// 订阅平台下发命令Topic
#define MQTT_CMDTOPIC_SUB "$oc/devices/685d57097d33413cbac809dd_smarthome/sys/commands/#"

// 属性上报Topic
#define MQTT_DATATOPIC_PUB "$oc/devices/685d57097d33413cbac809dd_smarthome/sys/properties/report"

// 命令响应Topic格式，%s是命令ID
#define MQTT_CLIENT_RESPONSE "$oc/devices/685d57097d33413cbac809dd_smarthome/sys/commands/response/request_id=%s"

#define MQTT_DATA_SEND                                                                                           \
    "{\"services\": [{\"service_id\": \"base\",\"properties\": {\"humidity\" : \"%.1f\",\"temperature\" : "   \
    "\"%.1f\",\"pressure\" : \"%.1f\",\"fan\" : \"%s\" ,   \"autoMode\" : \"%s\" ,     \"alsData\" : \"%d\" ,   \"is_Body\" : \"%s\" , " \
    "\"lamp\" : \"%s\" ,\"temp_threshold\" : \"%d\" , \"ps_threshold\" : \"%d\" ,   \"beep\" : \"%s\", \"servo\" : \"%s\", \"lfan\" : \"%s\"}}]}"

#define KEEP_ALIVE_INTERVAL 120
#define DELAY_TIME_MS 100

// 定义风扇控制引脚
#define FAN_GPIO_PIN 13  // 根据实际硬件连接修改
#define LED_GPIO_PIN 14   // LED实际引脚
#define BEEP_GPIO_PIN 10  // 蜂鸣器实际引脚
#define AUTOMODE_GPIO_PIN 8  // 自动模式实际引脚
#define LFAN_GPIO_PIN 12  // 根据实际硬件连接修改


#define IOT

typedef struct {
    uint16_t temp_threshold_value;
    uint16_t ps_threshold_value;
    uint16_t als_threshold_value;
} sensor_threshold;

typedef struct {
    int top;   // 上边距
    int left;  // 下边距
    int width; // 宽
    int hight; // 高
} margin_t;

typedef struct message_data {
    uint8_t fanStatus;
    uint8_t beep_status;
    float humidity;
    float temperature;
    uint8_t is_Body;
    uint8_t lamp_state;
    uint16_t irData;
    uint16_t alsData;
    uint16_t psData;
    uint8_t touch_key;
    uint8_t smartControl_flag;
    uint8_t autoMode_status;
    uint8_t servo_status; 
    uint8_t lfanStatus;

    float pressure;
    uint32_t pressure_raw;
    uint16_t pressure_threshold_value;

    sensor_threshold threshold_value;
    uint8_t manual_control_flag;  // 手动控制标志
} msg_data_t;

extern msg_data_t sys_msg_data;
extern uint8_t mqtt_conn;
extern uint8_t g_cmdFlag;
extern char g_response_id[100];

errcode_t mqtt_connect(void);
int mqtt_publish(const char *topic, char *msg);
int mqtt_subscribe(const char *topic);
void fan_control_init(void);  // 风扇控制初始化
void set_fan_status(uint8_t status);  // 设置风扇状态
void lamp_control_init(void);  // 灯控制初始化
void set_lamp_state(uint8_t status);  // 设置灯状态
void beep_control_init(void);  // 蜂鸣器控制初始化
void set_beep_status(uint8_t status);  // 设置蜂鸣器状态
void set_autoMode_status(uint8_t status);  // 设置自动模式状态
void autoMode_control_init(void);  // 自动模式控制初始化
void servo_control_init(void);  // 舵机控制初始化
void set_servo_status(uint8_t status);  // 设置舵机状态
void lfan_control_init(void);  // 舵机控制初始化
void set_lfan_status(uint8_t status);  // 设置舵机状态
// 舵机控制函数声明
void EngineTurnLeft(void);
void EngineTurnRight(void);
void S92RInit(void);
void SetAngle(unsigned int angle);

#endif