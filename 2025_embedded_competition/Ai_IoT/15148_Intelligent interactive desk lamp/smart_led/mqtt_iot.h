#ifndef MQTT_IOT_H
#define MQTT_IOT_H

#include <stdio.h>
#include "cmsis_os2.h"

// WIFI连接热点和密码
#define WIFI_SSID "iPhone"
#define WIFI_PAWD "qwer1234"

// 注册华为云后需要更新的信息
//  设备ID
#define DEVICE_ID "68675c5e32771f177b48a776_12121"
// MQTT客户端ID
#define MQTT_CLIENT_ID "68675c5e32771f177b48a776_12121_0_0_2025070515"
// MQTT用户名
#define MQTT_USER_NAME "68675c5e32771f177b48a776_12121"
// MQTT密码
#define MQTT_PASS_WORD "6c5e60100638ce8c46a94290e0fd13b090292b778959dd2ab1976a08ddfdbf3d"
// 华为云平台的IP地址
#define SERVER_IP_ADDR "117.78.5.125"
// 华为云平台的IP端口号
#define SERVER_IP_PORT 1883
// 订阅 接收控制命令的主题
#define MQTT_TOPIC_SUB_COMMANDS "$oc/devices/%s/sys/commands/#"
// 发布 成功接收到控制命令后的主题
#define MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices/%s/sys/commands/response"
#define MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices/%s/sys/commands/response/request_id=%s"
// 发布 设备属性数据的主题
#define MQTT_TOPIC_PUB_PROPERTIES "$oc/devices/%s/sys/properties/report"
#define MALLOC_MQTT_TOPIC_PUB_PROPERTIES "$oc/devices/sys/properties/report"

// 发布 普通数据的主题
// #define MQTT_TOPIC_PUB_DATA "$oc/devices/%s/sys/messages/up"
#define MQTT_TOPIC_PUB_DATA "learning/status"

#define TASK_STACK_SIZE (1024 * 10)
#define MsgQueueObjectNumber 16 // 定义消息队列对象的个数

#define MQTT_SEND_TASK_TIME 5
#define MQTT_RECV_TASK_TIME 1
#define TASK_INIT_TIME 2
#define DISPLAY_BUFF_MAX 64
#define MQTT_DATA_MAX 256

typedef struct message_sensorData
{
    uint8_t led;       // LED灯当前的状态
    float temperature; // 当前的温度值
} msg_sensorData_t;

// MQTT线程函数
void MQTTask(void);

#endif // MQTT_IOT_H