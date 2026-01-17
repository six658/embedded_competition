#include "max30102_cloud.h"
#include "max30102_cloud_config.h"
#include "cmsis_os2.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <unistd.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <stdbool.h>
#include "lwip/sockets.h"
#include "lwip/netifapi.h"
#include "lwip/ip4_addr.h"
#include "../sensor/max30102.h"
#include "max30102_cloud.h"
#include "middleware/services/wifi/wifi_device.h"
#include "middleware/services/wifi/wifi_device_config.h"
#include "middleware/services/wifi/wifi_linked_info.h"
#include "errcode.h"

// 基于官方Demo的MQTT相关头文件
#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "osal_debug.h"
#include "los_memory.h"
#include "los_task.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "../../../../vendor/HiHope_NearLink_DK_WS63E_V03/demo/mqtt/wifi/wifi_connect.h"
#include "watchdog.h"

// MQTT函数外部声明
extern int MQTTClient_init(void);

// 消息队列大小定义
#define MSG_QUEUE_SIZE 32

// 全局变量
static bool cloud_connected = false;
static MQTTClient client;
static unsigned long g_msg_queue;
volatile MQTTClient_deliveryToken deliveredtoken;

// 基于官方Demo的MQTT回调函数
void delivered(void *context, MQTTClient_deliveryToken dt)
{
    (void)context;
    printf("[CLOUD] Message with token value %d delivery confirmed\r\n", dt);
    deliveredtoken = dt;
}

void connlost(void *context, char *cause)
{
    (void)context;
    printf("[CLOUD] Connection lost, cause: %s\r\n", cause);
    cloud_connected = false;
}

int msgArrved(void *context, char *topic_name, int topic_len, MQTTClient_message *message)
{
    (void)context;
    (void)topic_len;
    printf("[CLOUD] Message arrived, topic: %s, payload: %s\r\n", topic_name, (char*)message->payload);
    
    // 这里可以处理来自云端的命令
    // 例如：解析JSON命令，控制设备等
    
    MQTTClient_freeMessage(&message);
    MQTTClient_free(topic_name);
    return 1;
}

// 检查WiFi连接状态
int check_wifi_connection(void) {
    wifi_linked_info_stru wifi_info;
    errcode_t ret = wifi_sta_get_ap_info(&wifi_info);
    
    if (ret == ERRCODE_SUCC && wifi_info.conn_state == WIFI_CONNECTED) {
        printf("[CLOUD] WiFi已连接，SSID: %s\r\n", wifi_info.ssid);
        return 1;
    } else {
        printf("[CLOUD] WiFi未连接，错误码: %d\r\n", ret);
        return 0;
    }
}

// 初始化云端上传功能
int max30102_cloud_init(void)
{
    // 检查WiFi连接
    if (!check_wifi_connection()) {
        printf("[CLOUD] 错误: WiFi未连接，请先连接WiFi\r\n");
        return -1;
    }

    // 创建消息队列
    uint32_t ret = osal_msg_queue_create("max30102_cloud", MSG_QUEUE_SIZE, &g_msg_queue, 0, 128);
    if (ret != OSAL_SUCCESS) {
        printf("[CLOUD] 创建消息队列失败，错误码: %x\r\n", ret);
        return -1;
    }
    
    printf("[CLOUD] 初始化云端上传功能\r\n");
    printf("[CLOUD] MQTT服务器: %s:%d\r\n", MQTT_BROKER_HOST, MQTT_BROKER_PORT);
    printf("[CLOUD] 客户端ID: %s\r\n", MQTT_CLIENT_ID);
    
    return 0;
}

// 连接到MQTT服务器（基于官方Demo）
int max30102_cloud_connect(void)
{
    if (cloud_connected) {
        printf("[CLOUD] 已经连接到服务器\r\n");
        return 0;
    }
    
    printf("[CLOUD] 正在连接到MQTT服务器 %s:%d...\r\n", MQTT_BROKER_HOST, MQTT_BROKER_PORT);
    
    // 初始化MQTT客户端
    MQTTClient_init();
    
    // 创建MQTT客户端
    char address[256];
    snprintf(address, sizeof(address), "tcp://%s:%d", MQTT_BROKER_HOST, MQTT_BROKER_PORT);
    
    int rc = MQTTClient_create(&client, address, MQTT_CLIENT_ID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("[CLOUD] 创建MQTT客户端失败，错误码: %d\r\n", rc);
        return -1;
    }
    
    // 设置回调函数
    MQTTClient_setCallbacks(client, NULL, connlost, msgArrved, delivered);
    
    // 配置连接选项
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    conn_opts.keepAliveInterval = 120;
    conn_opts.cleansession = 1;
    conn_opts.username = MQTT_USERNAME;
    conn_opts.password = MQTT_PASSWORD;
    
    // 连接到服务器
    rc = MQTTClient_connect(client, &conn_opts);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("[CLOUD] 连接MQTT服务器失败，错误码: %d\r\n", rc);
        return -1;
    }
    
    cloud_connected = true;
    printf("[CLOUD] MQTT连接成功！\r\n");
    
    // 订阅命令主题
    char *cmd_topic = NULL;
    char temp[256];
    snprintf(temp, sizeof(temp), "$oc/devices/%s/sys/commands/#", MQTT_USERNAME);
    cmd_topic = strdup(temp);
    
    rc = MQTTClient_subscribe(client, cmd_topic, 1);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("[CLOUD] 订阅命令主题失败，错误码: %d\r\n", rc);
    } else {
        printf("[CLOUD] 订阅命令主题成功: %s\r\n", cmd_topic);
    }
    
    if (cmd_topic) {
        free(cmd_topic);
    }
    
    return 0;
}

// 创建MAX30102数据的JSON格式
char* make_max30102_json(const char* service_id, const char* heart_rate, const char* spo2, 
                         const char* temperature, const char* red_led, const char* ir_led, 
                         const char* timestamp)
{
    char* json = malloc(512);
    if (!json) {
        return NULL;
    }
    
    snprintf(json, 512,
        "{"
        "\"services\":[{"
            "\"service_id\":\"%s\","
            "\"properties\":{"
                "\"heart_rate\":\"%s\","
                "\"spo2\":\"%s\","
                "\"temperature\":\"%s\","
                "\"red_led\":\"%s\","
                "\"ir_led\":\"%s\","
                "\"timestamp\":\"%s\""
            "}"
        "}]"
        "}",
        service_id, heart_rate, spo2, temperature, red_led, ir_led, timestamp);
    
    return json;
}

// 上传数据到云端（基于官方Demo）
int max30102_cloud_upload_data(const max30102_data_t *data)
{
    if (!cloud_connected) {
        printf("[CLOUD] 错误: 未连接到服务器\r\n");
        return -1;
    }

    if (data == NULL) {
        printf("[CLOUD] 错误: 数据指针为空\r\n");
        return -1;
    }

    // 1. 数值转字符串
    char heart_rate_str[16];
    char spo2_str[16];
    char temperature_str[16];
    char red_led_str[16];
    char ir_led_str[16];
    char timestamp[32];

    snprintf(heart_rate_str, sizeof(heart_rate_str), "%u", data->heart_rate);
    snprintf(spo2_str, sizeof(spo2_str), "%u", data->spo2);
    snprintf(temperature_str, sizeof(temperature_str), "%d.%02d", (int)data->temperature, (int)(data->temperature * 100) % 100);
    snprintf(red_led_str, sizeof(red_led_str), "%lu", (unsigned long)data->red_led);
    snprintf(ir_led_str, sizeof(ir_led_str), "%lu", (unsigned long)data->ir_led);
    snprintf(timestamp, sizeof(timestamp), "%lu", (unsigned long)osKernelGetTickCount());

    // 2. 创建JSON数据
    char* json_data = make_max30102_json(MAX30102_SERVICE_ID, heart_rate_str, spo2_str, 
                                        temperature_str, red_led_str, ir_led_str, timestamp);
    if (!json_data) {
        printf("[CLOUD] 错误: 内存分配失败\r\n");
        return -1;
    }
    
    printf("[CLOUD] 准备上传数据: %s\r\n", json_data);
    
    // 3. 发布MQTT消息
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    
    pubmsg.payload = json_data;
    pubmsg.payloadlen = (int)strlen(json_data);
    pubmsg.qos = 1;
    pubmsg.retained = 0;
    
    // 构建发布主题
    char report_topic[256];
    snprintf(report_topic, sizeof(report_topic), "$oc/devices/%s/sys/properties/report", MQTT_USERNAME);
    
    int rc = MQTTClient_publishMessage(client, report_topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("[CLOUD] 发布消息失败，错误码: %d\r\n", rc);
        free(json_data);
        return -1;
    }
    
    printf("[CLOUD] 消息发布成功，主题: %s\r\n", report_topic);
    printf("[CLOUD] 数据上传完成\r\n");
    
    free(json_data);
    return 0;
}

// 断开云端连接
void max30102_cloud_disconnect(void)
{
    if (cloud_connected && client) {
        MQTTClient_disconnect(client, 10000);
        MQTTClient_destroy(&client);
        cloud_connected = false;
        printf("[CLOUD] 已断开MQTT连接\r\n");
    }
}

// 检查云端连接状态
bool max30102_cloud_is_connected(void)
{
    return cloud_connected;
} 