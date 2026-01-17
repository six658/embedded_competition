#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "MQTTClientPersistence.h"
#include "osal_debug.h"
#include "los_memory.h"
#include "los_task.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "./wifi/wifi_connect.h"
#include "watchdog.h"
#include "./cjson/cjson_demo.h"
#include "./beep/pwm_demo.h"
#include "mqtt_demo.h"
#include "./sle/inc/server.h"

#define ADDRESS ""
#define CLIENTID ""
#define TOPIC "MQTT Examples"
#define PAYLOAD ""
#define QOS 1
#define TIMEOUT 10000L

unsigned long g_msg_queue;
volatile char g_subEnd = 0;
volatile MQTTClient_deliveryToken deliveredtoken;
char *username = "";
char *password = "";
MQTTClient client;
extern int MQTTClient_init(void);

void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\r\n", dt);
    deliveredtoken = dt;
}

int msgarrvd(void *context, char *topicName, int topicLen, MQTTClient_message *message)
{
    unused(context);
    unused(topicLen);
    MQTT_MSG *receive_msg = osal_kmalloc(sizeof(MQTT_MSG), 0);
    printf("mqtt_message_arrive() success, the topic is %s, the payload is %s \r\n", topicName, message->payload);
    receive_msg->msg_type = 0;
    receive_msg->recive_payload = message->payload;
    uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, receive_msg, sizeof(MQTT_MSG), OSAL_WAIT_FOREVER);
    if (ret != 0)
    {
        printf("ret = %#x \r\n", ret);
        osal_kfree(receive_msg);
        return -1;
    }
    return 1;
}

void connlost(void *context, char *cause)
{
    unused(context);
    printf("mqtt_connection_lost() error, cause: %s \r\n", cause);
}

int mqtt_subscribe(const char *topic)
{
    printf("subscribe start \r\n");
    MQTTClient_subscribe(client, topic, QOS);
    return 0;
}

int mqtt_publish(const char *topic, MQTT_MSG *report_msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;
    char *msg = makeJson("environment", report_msg->temp, report_msg->humi);
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;
    rc = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS)
    {
        printf("mqtt_publish failed\r\n");
    }
    printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);
    osal_kfree(msg);
    msg = NULL;
    return rc;
}

int mqtt_connect(void)
{
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    int rc;
    printf("start mqtt sync subscribe...\r\n");
    MQTTClient_init();
    MQTTClient_create(&client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    conn_opts.keepAliveInterval = 120;
    conn_opts.cleansession = 1;
    if (username != NULL)
    {
        conn_opts.username = username;
        conn_opts.password = password;
    }
    MQTTClient_setCallbacks(client, NULL, connlost, msgarrvd, delivered);
    if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS)
    {
        printf("Failed to connect, return code %d\r\n", rc);
        return -1;
    }
    printf("connect success\r\n");
    return rc;
}

void mqtt_recive(void)
{
    MQTT_MSG *mqtt_msg;
    mqtt_msg = osal_kmalloc(sizeof(MQTT_MSG), 0);
    if (mqtt_msg == NULL)
    {
        printf("Memory allocation failed\r\n");
    }
    pwm_init();
    while (1)
    {
        mqtt_msg->msg_type = 1;
        osal_msleep(1000);
    }
    osal_kfree(mqtt_msg);
}

int mqtt_task(void)
{
    MQTT_MSG *report_msg = osal_kmalloc(sizeof(MQTT_MSG), 0);
    int ret = 0;
    uint32_t resize = 32;
    char *beep_status = NULL;
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    ret = mqtt_connect();
    if (ret != 0)
    {
        printf("connect failed, result %d\r\n", ret);
    }
    osal_msleep(1000);
    char *cmd_topic = combine_strings(3, "$oc/devices/", username, "/sys/commands/#");
    ret = mqtt_subscribe(cmd_topic);
    if (ret < 0)
    {
        printf("subscribe topic error, result %d\r\n", ret);
    }
    char *report_topic = combine_strings(3, "$oc/devices/", username, "/sys/properties/report");
    while (1)
    {
        ret = osal_msg_queue_read_copy(g_msg_queue, report_msg, &resize, OSAL_WAIT_FOREVER);
        if (ret != 0)
        {
            printf("queue_read ret = %#x\r\n", ret);
            osal_kfree(report_msg);
            break;
        }
        if (report_msg != NULL)
        {
            switch (report_msg->msg_type)
            {
            case en_msg_pars:
                beep_status = parseJson(report_msg->recive_payload);
                pwm_task(beep_status);
                break;
            case en_msg_report:
                mqtt_publish(report_topic, report_msg);
                break;
            default:
                break;
            }
            osal_kfree(report_msg);
        }
        osal_msleep(1000);
    }
    return ret;
}