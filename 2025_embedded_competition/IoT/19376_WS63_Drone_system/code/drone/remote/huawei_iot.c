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

#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "MQTTClientPersistence.h"
#include "MQTTClient.h"
#include "errcode.h"
#include "wifi/wifi_connect.h"
#include "user_remote.h"
#include "common_def.h"
#include "bsp/bsp.h"
osThreadId_t mqtt_init_task_id;

#define SERVER_IP_ADDR "0b9dd05036.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define SERVER_IP_PORT 443
#define CLIENT_ID "683d9ad2d582f200182d4c69_ws63_dorne_0_0_2025070410"


int mode_user = -1;

uint8_t wx_control;

extern int MQTTClient_init(void);

// 修改订阅主题为设备级命令（接收所有命令）
#define MQTT_CMDTOPIC_SUB "$oc/devices/" CLIENT_ID "/sys/commands/#"

// 修改发布主题
#define MQTT_DATATOPIC_PUB "$oc/devices/" CLIENT_ID "/sys/properties/report"
#define MQTT_CLIENT_RESPONSE "$oc/devices/" CLIENT_ID "/sys/commands/response/request_id=%s"

// 新的数据格式
#define MQTT_DATA_SEND "{\"services\": [" \
    "{\"service_id\": \"drone1\",\"properties\": {\"gx\": %.2f,\"gy\": %.2f,\"gz\": %.2f,\"height\": %.2f,\"distance\": %.2f}}," \
    "{\"service_id\": \"drone2\",\"properties\": {\"gx\": %.2f,\"gy\": %.2f,\"gz\": %.2f,\"height\": %.2f,\"distance\": %.2f}}," \
    "{\"service_id\": \"drone3\",\"properties\": {\"gx\": %.2f,\"gy\": %.2f,\"gz\": %.2f,\"height\": %.2f,\"distance\": %.2f}}" \
    "]}"

#define KEEP_ALIVE_INTERVAL 120
#define DELAY_TIME_MS 200
#define IOT

#ifdef IOT
char *g_username = "683d9ad2d582f200182d4c69_ws63_dorne";
char *g_password = "2f7e669d1d5cb206123ee0d10279d089f06003839ad982293eec230272d65541";
#endif


// 无人机数据
DroneData drones[3];

char g_send_buffer[1024]; // 增大缓冲区
char g_response_id[100];
char g_response_buf[] = 
    "{\"result_code\": 0,\"response_name\": \"drone_control\",\"paras\": {\"result\": \"success\"}}";
uint8_t g_cmdFlag;
MQTTClient client;
volatile MQTTClient_deliveryToken deliveredToken;

/* 回调函数，处理连接丢失 */
void connlost(void *context, char *cause)
{
    unused(context);
    printf("Connection lost: %s\n", cause);
}
int mqtt_subscribe(const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, 1);
    return 0;
}

int mqtt_publish(const char *topic, char *msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int ret = 0;
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = 1;
    pubmsg.retained = 0;
   // printf("[payload]:  %s, [topic]: %s\r\n", msg, topic);
    ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("mqtt publish failed\r\n");
        return ret;
    }

    return ret;
}

/* 回调函数，处理消息到达 */
void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\n", dt);

    deliveredToken = dt;
}

void update_sensor_data(void) {
    for (int i = 0; i < 3; i++) {
       /* drones[i].gx = (rand() % 1000) / 100.0f - 5.0f;
        drones[i].gy = (rand() % 1000) / 100.0f - 5.0f;
        drones[i].gz = (rand() % 1000) / 100.0f - 5.0f;
        drones[i].height = (rand() % 500) / 10.0f;       // 0-50米范围
        drones[i].distance = (rand() % 1000) / 10.0f;    // 0-100米范围*/
    }
}

// 解析字符串并保存到数组中
void parse_after_equal(const char *input, char *output)
{
    const char *equalsign = strchr(input, '=');
    if (equalsign != NULL) {
        // 计算等于号后面的字符串长度
        strcpy(output, equalsign + 1);
    }
}

/* 回调函数，处理接收到的消息 */
int messageArrived(void *context, char *topic_name, int topic_len, MQTTClient_message *message) {
    unused(context);
    unused(topic_len);
    printf("[Message recv topic]: %s\n", topic_name);
    printf("[Message]: %s\n", (char *)message->payload);

    // 新增：解析控制命令
    const char* payload = (char *)message->payload;
    int drone_id = -1;
    char command[20] = {0};
    
    // 简化的JSON解析（实际项目建议用cJSON等库）
    // 查找类似"drone_id":1,"command":"takeoff"的结构
    if(strstr(payload, "mode")!=NULL)
    {
        if(strstr(payload, "remote")!=NULL) mode_user = 0;
        if(strstr(payload, "auto")!=NULL) mode_user = 1  ;
        if(strstr(payload, "wxapp")!=NULL) mode_user = 2 ;
    }
    if(strstr(payload, "remote_wx")!=NULL)
    {
        if(strstr(payload, "climb")!=NULL) wx_control = 1;
        if(strstr(payload, "descent")!=NULL) wx_control = 2 ;
        if(strstr(payload, "left_shift")!=NULL) wx_control = 3 ;
        if(strstr(payload, "right_shift")!=NULL) wx_control = 4 ;
        if(strstr(payload, "float")!=NULL) wx_control = 5 ;
        if(strstr(payload, "back")!=NULL) wx_control = 6 ;
        if(strstr(payload, "emergency_halt")!=NULL) wx_control = 7 ;
        if(strstr(payload, "hover")!=NULL) wx_control = 8 ;
    }

    // 保存请求ID
    parse_after_equal(topic_name, g_response_id);
    g_cmdFlag = 1;

    return 1;
}

static errcode_t mqtt_connect(void)
{
    int ret;
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    /* 初始化MQTT客户端 */
    MQTTClient_init();
    /* 创建 MQTT 客户端 */
    ret = MQTTClient_create(&client, SERVER_IP_ADDR, CLIENT_ID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("Failed to create MQTT client, return code %d\n", ret);
        return ERRCODE_FAIL;
    }
    conn_opts.keepAliveInterval = KEEP_ALIVE_INTERVAL;
    conn_opts.cleansession = 1;
#ifdef IOT
    conn_opts.username = g_username;
    conn_opts.password = g_password;
#endif
    // 绑定回调函数
    MQTTClient_setCallbacks(client, NULL, connlost, messageArrived, delivered);

    // 尝试连接
    if ((ret = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
        printf("Failed to connect, return code %d\n", ret);
        MQTTClient_destroy(&client); // 连接失败时销毁客户端
        return ERRCODE_FAIL;
    }
    printf("Connected to MQTT broker!\n");
    osal_msleep(DELAY_TIME_MS);
    // 订阅MQTT主题
    mqtt_subscribe(MQTT_CMDTOPIC_SUB);
     while (1) {
        // 更新传感器数据
        //update_sensor_data();
        
        // 构建并发送传感器数据
        memset(g_send_buffer, 0, sizeof(g_send_buffer));
        snprintf(g_send_buffer, sizeof(g_send_buffer), MQTT_DATA_SEND,
                drones[0].gx, drones[0].gy, drones[0].gz, drones[0].height, drones[0].distance,
                drones[1].gx, drones[1].gy, drones[1].gz, drones[1].height, drones[1].distance,
                drones[2].gx, drones[2].gy, drones[2].gz, drones[2].height, drones[2].distance);
                
        mqtt_publish(MQTT_DATATOPIC_PUB, g_send_buffer);
        
        // 命令响应（保持不变）
        osal_msleep(DELAY_TIME_MS);
        if (g_cmdFlag) {
            sprintf(g_send_buffer, MQTT_CLIENT_RESPONSE, g_response_id);
            mqtt_publish(g_send_buffer, g_response_buf);
            g_cmdFlag = 0;
            memset(g_response_id, 0, sizeof(g_response_id));
        }
        
        osal_msleep(1000); // 1秒上报周期
    }
    return ERRCODE_SUCC;
}

void mqtt_init_task(const char *argument)
{
    unused(argument);
    my_gpio_init(SENSOR_IO);
    wifi_connect();
    osal_msleep(DELAY_TIME_MS);
    mqtt_connect();
}

void network_wifi_mqtt_example(void)
{
    printf("Enter HUAWEI IOT example()!");

    osThreadAttr_t options;
    options.name = "mqtt_init_task";
    options.attr_bits = 0;
    options.cb_mem = NULL;
    options.cb_size = 0;
    options.stack_mem = NULL;
    options.stack_size = 0x2000;
    options.priority = osPriorityNormal;

    mqtt_init_task_id = osThreadNew((osThreadFunc_t)mqtt_init_task, NULL, &options);
    if (mqtt_init_task_id != NULL) {
        printf("ID = %d, Create mqtt_init_task_id is OK!", mqtt_init_task_id);
    }
}
