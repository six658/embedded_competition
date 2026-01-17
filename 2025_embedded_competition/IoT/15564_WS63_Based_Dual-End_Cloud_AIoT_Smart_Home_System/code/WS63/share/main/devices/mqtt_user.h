#ifndef MQTT_USER_H
#define MQTT_USER_H

#include <stdio.h>
#include "MQTTClient.h"
#include "bsp.h"
#include "cJson.h"
#include "soc_osal.h"

#include "step_motor.h"
#include "hal_bsp_aw2013.h"
#include "DC_motor.h"

#include "uart_yuy.h"
#include "sle_init.h"

#define MQTT_SERVER_1_URL "192.168.43.226:1883" //本地mqtt的URL，具体情况具体修改
#define MQTT_CLIENT_1_ID "ADMIN"                    //本地mqtt，client_ID
#define MQTT_CLIENT_USER_NAME "zks"                 //本地mqtt，用户名
#define MQTT_CLIENT_USER_PASSWORD "zkszks1234"      //本地mqtt，密码
//#define MQTT_TOPIC_SUB "pub_topic"//本地mqtt，客户端订阅服务器的主题
#define MQTT_TOPIC_PUB "sensor1"//本地mqtt，服务器订阅客户端的主题


#define MQTT_SERVER_2_IP_ADDR "1716231400.st1.iotda-device.cn-north-4.myhuaweicloud.com" // 服务器，云端mqtt                                                      // 连接
#define MQTT_CLIENT_2_ID "67f881aa5367f573f781c0c3_ws63_dev_0_0_2025041103"              // 客户端，云端mqtt
#define MQTT_CMDTOPIC_SUB "$oc/devices/67f881aa5367f573f781c0c3_ws63_dev/sys/commands/#"          //主题，云端mqtt
#define MQTT_DATATOPIC_PUB "$oc/devices/67f881aa5367f573f781c0c3_ws63_dev/sys/properties/report"  //主题，云端mqtt
#define DATA_SEVER_NAME "Switch"  //服务id,云端mqtt

#define DATA_ATTR_NAME_beep "beep_state"  //属性，云端mqtt
#define DATA_ATTR_NAME_LED "LED"  //属性，云端mqtt
#define DATA_ATTR_NAME_temperature "temperature"  //属性，云端mqtt
#define DATA_ATTR_NAME_humidity "humidity"  //属性，云端mqtt
#define DATA_ATTR_NAME_window_openRate "window_openRate"  //属性，云端mqtt
#define DATA_ATTR_NAME_light_value "light_value"  //属性，云端mqtt

#define MQTT_DATA_SEND "{\"services\": [{\"service_id\": \"%s\",\"properties\": {\"%s\": %s }}]}" // 发送的数据\json格式，云端mqtt
#define MQTT_DATA_INT_SEND "{\"services\": [{\"service_id\": \"%s\",\"properties\": {\"%s\": %d }}]}" // 发送的数据\json格式，云端mqtt

#define MQTT_CLIENT_RESPONSE "$oc/devices/67f881aa5367f573f781c0c3_ws63_dev/sys/commands/response/request_id=%s" //接收数据后需上报的东西，云端mqtt


extern int angle;

extern int time_value;
extern int clockwise_value;
extern int speed_value;
extern uint8_t count_start;
extern char g_send_buffer[512];
extern char g_response_id[100]; // 保存命令id缓冲区
//extern uint8_t g_cmdFlag;

void delivered(void *context, MQTTClient_deliveryToken dt);
void connlost(void *context, char *cause);
int messageArrived_local(void *context, char *topic_name, int topic_len, MQTTClient_message *message);
int messageArrived_cloud(void *context, char *topic_name, int topic_len, MQTTClient_message *message); 
int mqtt_subscribe(MQTTClient client,const char *topic);
int mqtt_publish(MQTTClient client,const char *topic, char *msg);
MQTTClient mqtt_local_init(void);
MQTTClient mqtt_cloud_init(void);

void response_mqtt_cloud(MQTTClient client);
void publish_mqtt_bool_attribute(MQTTClient client, const char* attrName, const char* attrValue);
void publish_mqtt_int_attribute(MQTTClient client, const char* attrName, int attrValue);

#endif