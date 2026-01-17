#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "osal_debug.h"
#include "MQTTClient.h"
#include "los_memory.h"
#include "los_task.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "wifi/wifi_connect.h"
#include "watchdog.h"

#include "cjson/cjson_demo.h"

#include "mqtt_demo.h"
#include "cJSON.h"

#define ADDRESS "tcp://d94db39552.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define CLIENTID "6845768532771f177b400a12_147852368_0_0_2025070819"
#define TOPIC "MQTT Examples"
#define PAYLOAD "Hello World!"
#define QOS 1

#define CONFIG_WIFI_SSID "goodluck" // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD "88888888"  // 要连接的WiFi 热点密码
#define MQTT_STA_TASK_PRIO 24
#define MQTT_STA_TASK_STACK_SIZE 0x5000
#define TIMEOUT 10000L
#define MSG_MAX_LEN 28
#define MSG_QUEUE_SIZE 64

extern unsigned long g_msg_queue;
volatile MQTTClient_deliveryToken deliveredtoken;
char *g_username = "6845768532771f177b400a12_147852368"; // deviceId or nodeId
char *g_password = "c496237ca3898f34378557d136fb99208893408bf130d9f0305422fe7cdc3a40";
MQTTClient client;
extern int MQTTClient_init(void);


// 全局变量存储 request_id
char g_request_id[64] = {0};

int led_enable=0;

void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\r\n", dt);
    deliveredtoken = dt;
}

// 修改后的 msgArrved 函数
int msgArrved(void *context, char *topic_name, int topic_len, MQTTClient_message *message)
{
    unused(context);
    unused(topic_len);
    MQTT_msg *receive_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    printf("################# mqtt_message_arrive() success, the topic is %s, the payload is %s \r\n", topic_name, message->payload);
    receive_msg->msg_type = EN_MSG_PARS;
    receive_msg->receive_payload = message->payload;
    if(led_enable==0)
        led_enable=1;
    else if(led_enable==1)
        led_enable=0;
    
    // 解析并存储 request_id
    char *req_id_start = strstr(topic_name, "request_id=");
    if (req_id_start) {
        req_id_start += strlen("request_id=");
        char *req_id_end = strchr(req_id_start, ',');
        if (!req_id_end) req_id_end = strchr(req_id_start, '\0');
        size_t id_len = (size_t)(req_id_end - req_id_start);
        id_len = (id_len < (sizeof(g_request_id) - 1)) ? id_len : (sizeof(g_request_id) - 1);
        strncpy(g_request_id, req_id_start, id_len);
        g_request_id[id_len] = '\0';
    } else {
        g_request_id[0] = '\0';
    }
    
    uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, receive_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
    if (ret != 0) {
        printf("ret = %#x\r\n", ret);
        osal_kfree(receive_msg);
        return -1;
    }
    return 1;
}

void connlost(void *context, char *cause)
{
    unused(context);
    printf("mqtt_connection_lost() error, cause: %s\n", cause);
}

int mqtt_subscribe(const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, QOS);
    return 0;
}

int mqtt_publish(const char *topic, MQTT_msg *report_msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;
    char *msg = make_json("environment", report_msg->temp, report_msg->humi);
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;
    rc = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish failed\r\n");
    }
    printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);
    osal_kfree(msg);
    msg = NULL;
    return rc;
}


// 添加发送响应消息的函数
int mqtt_publish_response(const char *command_name)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;
    
    // 构建响应主题
    char *resp_topic = combine_strings(4, "$oc/devices/", g_username, "/sys/commands/response/request_id=", g_request_id);
    
    // 构建响应 JSON
    cJSON *root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "result_code", 0);
    cJSON_AddStringToObject(root, "response_name", command_name);
    
    cJSON *paras = cJSON_CreateObject();
    cJSON_AddStringToObject(paras, "led_ok", "success");
    cJSON_AddItemToObject(root, "paras", paras);
    
    char *msg = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;
    
    printf("Publishing response to: %s\n", resp_topic);
    printf("Payload: %s\n", msg);
    
    rc = MQTTClient_publishMessage(client, resp_topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish_response failed: %d\r\n", rc);
    }
    
    osal_kfree(msg);
    osal_kfree(resp_topic);
    return rc;
}


int mqtt_connect(void)
{
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    int rc;
    printf("start mqtt sync subscribe...\r\n");
    MQTTClient_init();
    MQTTClient_create(&client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    conn_opts.keepAliveInterval = 120; // 保持间隔为120秒，每120秒发送一次消息
    conn_opts.cleansession = 1;
    if (g_username != NULL) {
        conn_opts.username = g_username;
        conn_opts.password = g_password;
    }
    MQTTClient_setCallbacks(client, NULL, connlost, msgArrved, delivered);
    if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
        printf("Failed to connect, return code %d\n", rc);
        return -1;
    }
    printf("connect success\r\n");
    return rc;
}

int mqtt_task(void)
{
    MQTT_msg *report_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    int ret = 0;
    uint32_t resize = 32;
    // char *led_status = NULL;
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    ret = mqtt_connect();
    if (ret != 0) {
        printf("connect failed, result %d\n", ret);
    }
    osal_msleep(1000); // 1000等待连接成功
    char *cmd_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/commands/#");
    ret = mqtt_subscribe(cmd_topic);
    if (ret < 0) {
        printf("subscribe topic error, result %d\n", ret);
    }
    char *report_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/properties/report");
    while (1) {
        osal_printk("#################### led_enable=%d!\r\n",led_enable);
        ret = osal_msg_queue_read_copy(g_msg_queue, report_msg, &resize, OSAL_WAIT_FOREVER);
        if (ret != 0) {
            printf("queue_read ret = %#x\r\n", ret);
            osal_kfree(report_msg);
            break;
        }
        if (report_msg != NULL) {
            printf("report_msg->msg_type = %d, report_msg->temp = %s\r\n", report_msg->msg_type, report_msg->temp);


            switch (report_msg->msg_type) {
                case EN_MSG_PARS:
                {
                    osal_printk("#################### ok!  #################### \r\n");
                    // 在这里添加响应消息
                    // 解析接收到的命令
                    cJSON *root = cJSON_Parse(report_msg->receive_payload);
                    if (root) {
                        cJSON *cmd_name = cJSON_GetObjectItem(root, "command_name");
                        if (cmd_name && cmd_name->valuestring) {
                            // 发送响应消息
                            mqtt_publish_response(cmd_name->valuestring);
                        }
                        cJSON_Delete(root);
                    
                    }
                    break;
                }                 
                case EN_MSG_REPORT:
                    mqtt_publish(report_topic, report_msg);
                    
                default:
                    break;
            }
            osal_kfree(report_msg);
        }
        osal_msleep(1000); // 1000等待连接成功
    }
    return ret;
}


extern float longitude, latitude;

void environment_task(void)
{
    MQTT_msg *mqtt_msg;
    // environment_msg aht_msg;
    mqtt_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    // 检查内存分配
    if (mqtt_msg == NULL) {
        printf("Memory allocation failed\r\n");
    }
    // aht20_init();
    // pwm_init();
    while (1) {
        // aht20_test_task(&aht_msg);
        if(mqtt_msg->msg_type != EN_MSG_PARS)
        {
           
            mqtt_msg->msg_type = EN_MSG_REPORT;
        }
        else
        {
            osal_printk("#################### no change!  #################### \r\n");
        }
            

        
            sprintf(mqtt_msg->temp, "%.5f", longitude);
            sprintf(mqtt_msg->humi, "%.5f", latitude);
            printf("temperature = %s, humidity= %s\r\n", mqtt_msg->temp, mqtt_msg->humi);
            uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, mqtt_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
            if (ret != 0) {
                printf("ret = %#x\r\n", ret);
                osal_kfree(mqtt_msg);
                break;
            }

        osal_msleep(3000); // 1000ms读取数据
    }
    osal_kfree(mqtt_msg);
}