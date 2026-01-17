#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "osal_debug.h"
#include "los_memory.h"
#include "los_task.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "wifi_connect.h"
#include "./Host/cjson/cjson_demo.h"
#include "./Host/mqtt/mqtt_init.h"
#include "./Host/Sle_client.h"
#define ADDRESS "tcp://mqtts.heclouds.com"
#define CLIENTID "lsh"
#define QOS 1
char *g_username = "GzNsoRO3oJ"; // deviceId or nodeId
char *g_password = "version=2018-10-31&res=products%2FGzNsoRO3oJ%2Fdevices%2Flsh&et=1848151313&method=md5&sign=wsa5Qw5hRUwq7N39RcN1TA%3D%3D";
MQTTClient client;
//volatile MQTTClient_deliveryToken deliveredtoken;
int mode=0;
extern int MQTTClient_init(void);

void delivered(void *context, MQTTClient_deliveryToken dt)//消息发送完成
{
    unused(context);
    unused(dt);
    printf("sub_success\r\n");
   // printf("Message with token value %d delivery confirmed\r\n", dt);
  //  deliveredtoken = dt;
}

int msgArrved(void *context, char *topic_name, int topic_len, MQTTClient_message *message)//消息到达
{
    unused(context);
    unused(topic_len);
    unused(topic_name);
 // message->payload  MQTT_msg *receive_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
  //  printf("mqtt_message_arrive() success, the topic is %s, the payload is %s \r\n", topic_name, message->payload);
   // receive_msg->receive_payload = message->payload;
  //  uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, receive_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
   // osal_kfree(receive_msg);
   printf("Rec: %s \r\n",message->payload);
   Sle_Send_ser(0,message->payload,message->payloadlen);
 //  process_json_request(message->payload);
   // mode= parse_json(message->payload);
    return -1;
}

void connlost(void *context, char *cause)//丢失重连
{
    unused(context);
    Mqtt_init();
    printf("mqtt_connection_lost() error, cause: %s\n", cause);
}

int modeValun(void)
{
  return mode;
}


int mqtt_subscribe(const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, QOS);
    return 0;
}


int mqtt_publish_int_two(const char *identifier,uint8_t value,const char *identifier2,uint8_t value2)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;

    // 使用新的 make_int_json 函数构造 JSON 字符串
    char *msg = make_two_ints_json(identifier, value,identifier2,value2);

    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;

    rc = MQTTClient_publishMessage(client, SUB_Topic, &pubmsg, &token);

    if (rc != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish failed\r\n");
    }

   // printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);

    osal_kfree(msg);  // 注意：确保内存是由 malloc 分配的，否则不能 free
    msg = NULL;

    return rc;
}

int mqtt_publish_int(const char *identifier,uint8_t value)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;

    // 使用新的 make_int_json 函数构造 JSON 字符串
    char *msg = make_int_json("123", "1.0",identifier,value);

    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;

    rc = MQTTClient_publishMessage(client, SUB_Topic, &pubmsg, &token);

    if (rc != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish failed\r\n");
    }

   // printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);

    osal_kfree(msg);  // 注意：确保内存是由 malloc 分配的，否则不能 free
    msg = NULL;

    return rc;
}

int mqtt_publish_float(const char *identifier,float value)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;

    // 使用新的 make_int_json 函数构造 JSON 字符串
    char *msg = make_float_json("123", "1.0",identifier,value);

    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;

    rc = MQTTClient_publishMessage(client, SUB_Topic, &pubmsg, &token);

    if (rc != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish failed\r\n");
    }

   // printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);

    osal_kfree(msg);  // 注意：确保内存是由 malloc 分配的，否则不能 free
    msg = NULL;

    return rc;
}

int mqtt_publish_bool(const char *identifier,int value)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;

    // 使用新的 make_int_json 函数构造 JSON 字符串
    char *msg = make_bool_json("123", "1.0",identifier,value);

    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;

    rc = MQTTClient_publishMessage(client, SUB_Topic, &pubmsg, &token);

    if (rc != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish failed\r\n");
    }

   // printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);

    osal_kfree(msg);  // 注意：确保内存是由 malloc 分配的，否则不能 free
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
    mqtt_subscribe("$sys/GzNsoRO3oJ/lsh/thing/property/set");
    return rc;
}


int Mqtt_init(void)
{
  int ret = 0;
  wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
  ret = mqtt_connect();
  if (ret != 0) {
        printf("connect failed, result %d\n", ret);
  }

  return 1;
}