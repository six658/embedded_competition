



#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "soc_osal.h"
#include "cmsis_os2.h"
#include "securec.h"
#include "mqtt_client.h"


#define unused(x) ((void)(x))


static MQTTClient client = NULL;
static volatile MQTTClient_deliveryToken g_delivered_token;
static bool g_mqtt_connected = false;
static osThreadId_t g_mqtt_task_id = NULL;
static char g_send_buffer[512] = {0};   
static char g_response_id[100] = {0};   
static uint8_t g_cmdFlag;


char *g_username = "67f91a7e0e587e22930c96ed_dev1";
char *g_password = "de78d687065b75dcf207c5f0fbb095aab41b72f4cfff8f80cfd1e77c05b2d518";



#define JSON_HEALTH_DATA_FORMAT "{\"services\":[{\"service_id\":\"%s\",\"properties\":{\"%s\":%d,\"%s\":%d,\"%s\":%d,\"%s\":%d}}]}"


static void mqtt_task(void *argument);
static errcode_t mqtt_connect(void);
static int mqtt_subscribe(const char *topic);
static int mqtt_publish(const char *topic, char *msg);
static void parse_after_equal(const char *input, char *output);
extern int MQTTClient_init(void);


void connlost(void *context, char *cause)
{
    unused(context);
    printf("\n==== Connection lost: %s ====\n", cause);
    g_mqtt_connected = false;
}


void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\n", dt);
    g_delivered_token = dt;
}


int messageArrived(void *context, char *topic_name, int topic_len, MQTTClient_message *message)
{
    unused(context);
    unused(topic_len);
    printf("[Message recv topic]: %s\n", topic_name);
    printf("[Message]: %s\n", (char *)message->payload);
    
    
    parse_after_equal(topic_name, g_response_id);
    g_cmdFlag = 1;
    memset((char *)message->payload, 0, message->payloadlen);
    
    return 1; 
}


static void parse_after_equal(const char *input, char *output)
{
    const char *equalsign = strchr(input, '=');
    if (equalsign != NULL) {
        
        strcpy(output, equalsign + 1);
    }
}


static int mqtt_subscribe(const char *topic)
{
    printf("subscribe start: %s\r\n", topic);
    MQTTClient_subscribe(client, topic, 1);
    return 0;
}


static int mqtt_publish(const char *topic, char *msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int ret = 0;
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = 1;
    pubmsg.retained = 0;
    printf("[payload]: %s, [topic]: %s\r\n", msg, topic);
    ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("mqtt publish failed\r\n");
        return ret;
    }

    return ret;
}


static errcode_t mqtt_connect(void)
{
    int ret;
    
    
    extern bool wifi_is_connected(void);
    if (!wifi_is_connected()) {
        printf("\n==== 警告: WiFi未连接，MQTT连接可能会失败 ====\n");
    }
    
    
    if (client != NULL) {
        printf("发现现有MQTT客户端实例，先销毁\n");
        MQTTClient_destroy(&client);
    }
    
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    
    
    printf("\n==== 调用MQTTClient_init ====\n");
    MQTTClient_init();
    
    printf("\n==== MQTT连接参数 ====\n");
    printf("服务器: %s:%d\n", SERVER_IP_ADDR, SERVER_IP_PORT);
    printf("客户端ID: %s\n", CLIENT_ID);
    printf("用户名: %s\n", g_username);
    printf("密码长度: %lu\n", strlen(g_password));
    
    
    printf("\n==== 创建MQTT客户端 ====\n");
    ret = MQTTClient_create(&client, SERVER_IP_ADDR, CLIENT_ID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("创建MQTT客户端失败，错误码: %d\n", ret);
        return ERRCODE_FAIL;
    }
    printf("MQTT客户端创建成功\n");
    
    
    conn_opts.keepAliveInterval = KEEP_ALIVE_INTERVAL;
    conn_opts.cleansession = 1;
    conn_opts.connectTimeout = 30; 
    conn_opts.retryInterval = 10;  
    
    conn_opts.username = g_username;
    conn_opts.password = g_password;

    
    printf("\n==== 设置MQTT回调函数 ====\n");
    MQTTClient_setCallbacks(client, NULL, connlost, messageArrived, delivered);
    printf("MQTT回调函数设置成功\n");

    
    printf("\n==== 正在尝试MQTT连接 ====\n");
    ret = MQTTClient_connect(client, &conn_opts);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("连接失败，错误码: %d\n", ret);
        printf("错误码4表示: 连接被拒绝：用户名或密码错误\n");
        printf("错误码5表示: 连接被拒绝：未授权\n");
        printf("错误码130表示: 网络问题\n");
        MQTTClient_destroy(&client); 
        client = NULL;
        return ERRCODE_FAIL;
    }
    printf("已成功连接到MQTT服务器!\n");
    
    
    printf("\n==== 订阅主题: %s ====\n", MQTT_CMDTOPIC_SUB);
    ret = mqtt_subscribe(MQTT_CMDTOPIC_SUB);
    if (ret != 0) {
        printf("订阅主题失败，错误码: %d\n", ret);
        MQTTClient_disconnect(client, 10000);
        MQTTClient_destroy(&client);
        client = NULL;
        return ERRCODE_FAIL;
    }
    
    printf("主题订阅成功\n");
    g_mqtt_connected = true;
    
    
    printf("\n==== 发送测试消息 ====\n");
    char test_msg[128] = {0};
    sprintf(test_msg, "{\"services\":[{\"service_id\":\"%s\",\"properties\":{\"test\":1}}]}", DATA_SEVER_NAME);
    ret = mqtt_publish(MQTT_DATATOPIC_PUB, test_msg);
    if (ret == MQTTCLIENT_SUCCESS) {
        printf("测试消息发送成功\n");
    } else {
        printf("测试消息发送失败，错误码: %d\n", ret);
        
    }
    
    return ERRCODE_SUCC;
}


static void mqtt_task(void *argument)
{
    unused(argument);
    errcode_t ret;
    int retry_count = 0;
    const int MAX_RETRY_COUNT = 5;
    
    printf("\n$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$\n");
    printf("$$$        MQTT客户端任务开始执行              $$$\n");
    printf("$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$$\n");
    
    printf("\n==== 等待网络就绪 ====\n");
    osDelay(10000); 
    
    printf("\n==== 开始连接MQTT服务器 ====\n");
    printf("连接参数: Server=%s, Port=%d, ClientID=%s\n", 
           SERVER_IP_ADDR, SERVER_IP_PORT, CLIENT_ID);
    
    
    while (retry_count < MAX_RETRY_COUNT) {
        printf("\n==== MQTT连接尝试 %d/%d ====\n", retry_count + 1, MAX_RETRY_COUNT);
        
        ret = mqtt_connect();
        if (ret == ERRCODE_SUCC) {
            printf("MQTT连接成功!\n");
            break;
        }
        
        printf("MQTT连接失败，错误码: %d, 将在5秒后重试\n", ret);
        retry_count++;
        osDelay(5000); 
    }
    
    if (retry_count >= MAX_RETRY_COUNT) {
        printf("\n!!!! MQTT连接达到最大重试次数，任务退出 !!!!\n");
        return;
    }
    
    printf("\n==== MQTT连接已建立，进入主循环 ====\n");
    
    
    while (1) {
        
        if (!g_mqtt_connected) {
            printf("\n!!!! MQTT连接丢失，尝试重新连接 !!!!\n");
            ret = mqtt_connect();
            if (ret != ERRCODE_SUCC) {
                printf("MQTT重连失败，等待10秒后重试\n");
                osDelay(10000); 
                continue;
            }
        }
        
        
        osDelay(DELAY_TIME_MS);
        if (g_cmdFlag) {
            sprintf(g_send_buffer, MQTT_CLIENT_RESPONSE, g_response_id);
            
            mqtt_publish(g_send_buffer, "{\"result_code\": 0,\"response_name\": \"command\",\"paras\": {\"result\": \"success\"}}");
            g_cmdFlag = 0;
            memset(g_response_id, 0, sizeof(g_response_id));
        }
        
        
        printf("\n==== 发送MQTT保活消息 ====\n");
        char alive_msg[128] = {0};
        sprintf(alive_msg, "{\"services\":[{\"service_id\":\"%s\",\"properties\":{\"alive\":1}}]}", DATA_SEVER_NAME);
        mqtt_publish(MQTT_DATATOPIC_PUB, alive_msg);
        
        
        osDelay(10000); 
    }
}


errcode_t mqtt_client_init(void)
{
    if (g_mqtt_task_id != NULL) {
        printf("MQTT client already initialized\n");
        return ERRCODE_SUCC;
    }
    
    osThreadAttr_t options;
    options.name = "mqtt_task";
    options.attr_bits = 0;
    options.cb_mem = NULL;
    options.cb_size = 0;
    options.stack_mem = NULL;
    options.stack_size = 0x2000;
    options.priority = osPriorityNormal;
    
    g_mqtt_task_id = osThreadNew((osThreadFunc_t)mqtt_task, NULL, &options);
    if (g_mqtt_task_id == NULL) {
        printf("Failed to create MQTT task\n");
        return ERRCODE_FAIL;
    }
    
    printf("MQTT client initialization successful, task ID = %d\n", g_mqtt_task_id);
    return ERRCODE_SUCC;
}


bool mqtt_client_is_connected(void)
{
    return g_mqtt_connected;
}


errcode_t mqtt_publish_health_data(uint8_t heart_rate, uint8_t spo2, uint8_t systolic, uint8_t diastolic, uint8_t fall_state)
{
    
    unused(diastolic);
    
    if (!g_mqtt_connected) {
        printf("MQTT not connected, cannot publish data\n");
        return ERRCODE_FAIL;
    }
    
    
    memset(g_send_buffer, 0, sizeof(g_send_buffer));
    
    
    sprintf(g_send_buffer, "{\"services\":[{\"service_id\":\"%s\",\"properties\":{\"Heatrate\":%d,\"Bloodoxygen\":%d,\"Bloodpressure\":%d,\"fall_state\":%d}}]}", 
            DATA_SEVER_NAME,
            heart_rate,
            spo2,
            systolic,  
            fall_state);  
    
    
    printf("发送健康数据: serviceId=%s, 数据=%s\n", DATA_SEVER_NAME, g_send_buffer);
    
    
    int rc = mqtt_publish(MQTT_DATATOPIC_PUB, g_send_buffer);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("Failed to publish health data, rc = %d\n", rc);
        return ERRCODE_FAIL;
    }
    
    return ERRCODE_SUCC;
}