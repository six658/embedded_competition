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
#include "wifi_connect.h"
#include "watchdog.h"
#include "cjson_demo.h"
#include "mqtt_demo.h"
#include "motor.h"

#define ADDRESS "tcp://5844bea542.st1.iotda-device.cn-north-4.myhuaweicloud.com:1883"
#define CLIENTID "68025d379314d11851135d88_dev1_0_0_2025041905"
#define TOPIC "MQTT Examples"
#define PAYLOAD "Hello World!"
#define QOS 1

#define CONFIG_WIFI_SSID "Tanyuantao" // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD "272761qa"    // 要连接的WiFi 热点密码
#define TIMEOUT 10000L
#define MSG_MAX_LEN 28
#define MSG_QUEUE_SIZE 32

volatile MQTTClient_deliveryToken deliveredtoken;
char *g_username = "68025d379314d11851135d88_dev1"; // deviceId or nodeId
char *g_password = "e45db193feb6aeaf08538bc65f5f349049e3f280b4dff39929cf687e3fa927a4";
MQTTClient client;
extern int MQTTClient_init(void);

void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\r\n", dt);
    deliveredtoken = dt;
}
int msgArrved(void *context, char *topic_name, int topic_len, MQTTClient_message *message)
{
    unused(context);
    unused(topic_len);
    printf("Entering msgArrved function...\n"); // 添加调试信息
    if (message == NULL || message->payload == NULL) {
        printf("Received message is NULL.\n");
        return 0;
    }
    printf("mqtt_message_arrive() success, the topic is %s, the payload is %s \n", topic_name, message->payload);

    // 打印接收到的JSON数据
    printf("Received JSON data: %s\n", message->payload);

    // 直接处理接收到的命令
    char leftmotor[2] = {0};
    char rightmotor[2] = {0};
    char deliver[2] = {0};

    char *leftmotor_str = parse_json1(message->payload);
    char *rightmotor_str = parse_json2(message->payload);
    char *deliver_str = parse_json3(message->payload);

    if (leftmotor_str != NULL) {
        memcpy(leftmotor, leftmotor_str, 2);
    }
    if (rightmotor_str != NULL) {
        memcpy(rightmotor, rightmotor_str, 2);
    }
    if (deliver_str != NULL) {
        memcpy(deliver, deliver_str, 2);
    }

    // 打印解析结果
    printf("leftmotor: %s, rightmotor: %s, deliver: %s\n", leftmotor, rightmotor, deliver);

    robotstatus(leftmotor, rightmotor);
    // deliverstatus(deliver);

    return 1;
}

void connlost(void *context, char *cause)
{
    unused(context);
    printf("mqtt_connection_lost() error, cause: %s\n", cause);
    int ret;
    while (1) {
        ret = wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
        if (ret == 0) {
            ret = mqtt_connect();
            if (ret == 0) {
                printf("Reconnected to MQTT server.\n");
                break;
            }
        }
        osal_msleep(5000); // 等待5秒后重试
    }
}

// 订阅主题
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
    char *msg = make_json("hi3863", report_msg->ph, report_msg->turbidity,report_msg->gpsdata);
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

// int mqtt_task(void)
// {
//     MQTT_msg *report_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
//     int ret = 0;
//     // uint32_t resize = 32;
//     // char *leftmotor = NULL;
//     // char *rightmotor = NULL;
//     // char *deliver = NULL;
//     wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
//     ret = mqtt_connect();
//     if (ret != 0) {
//         printf("connect failed, result %d\n", ret);
//     }
//     osal_msleep(1000); // 1000等待连接成功
//     char *cmd_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/commands/#");
//     ret = mqtt_subscribe(cmd_topic);
//     if (ret < 0) {
//         printf("subscribe topic error, result %d\n", ret);
//     }
//     // 订阅主题的命令
//     char *report_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/properties/report");
//     while (1) {
//         ret = osal_msg_queue_read_copy(g_msg_queue, report_msg, &resize, OSAL_WAIT_FOREVER);
//         if (ret != 0) {
//             printf("queue_read ret = %#x\r\n", ret);
//             osal_kfree(report_msg);
//             break;
//         }
//         if (report_msg != NULL) {
//             printf("report_msg->msg_type = %d, report_msg->temp = %s\r\n", report_msg->msg_type, report_msg->temp);
//             switch (report_msg->msg_type) {
//                 case EN_MSG_PARS:
//                     leftmotor = parse_json1(report_msg->receive_payload);
//                     // rightmotor = parse_json2(report_msg->receive_payload);
//                     // deliver = parse_json3(report_msg->receive_payload);
//                     pwm_task(leftmotor);
//                     break;
//                 case EN_MSG_REPORT:
//                     mqtt_publish(report_topic, report_msg);
//                     break;
//                 default:
//                     break;
//             }
//             osal_kfree(report_msg);
//         }
//         osal_msleep(1000); // 1000等待连接成功
//     }
//     return ret;
// }


// // void environment_task_entry(void)
// // {
// //     MQTT_msg *mqtt_msg;
// //     environment_msg aht_msg;
// //     mqtt_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
// //     // 检查内存分配
// //     if (mqtt_msg == NULL) {
// //         printf("Memory allocation failed\r\n");
// //     }
// //     aht20_init();
// //     pwm_init();
// //     while (1) {
// //         aht20_test_task(&aht_msg);
// //         mqtt_msg->msg_type = EN_MSG_REPORT;
// //         if ((mqtt_msg != NULL) && (aht_msg.temperature != 0) && (aht_msg.humidity != 0)) {
// //             sprintf(mqtt_msg->temp, "%.2f", aht_msg.temperature);
// //             sprintf(mqtt_msg->ph, "%.2f", aht_msg.humidity);
// //             printf("temperature = %s, humidity= %s\r\n", mqtt_msg->temp, mqtt_msg->ph);
// //             uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, mqtt_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
// //             if (ret != 0) {
// //                 printf("ret = %#x\r\n", ret);
// //                 osal_kfree(mqtt_msg);
// //                 break;
// //             }
// //         }
// //         osal_msleep(1000); // 1000ms读取数据
// //     }
// //     osal_kfree(mqtt_msg);
// // }

// // static void mqtt_sample_entry(void)
// // {
// //     uint32_t ret;
// //     uapi_watchdog_disable();
// //     ret = osal_msg_queue_create("name", MSG_QUEUE_SIZE, &g_msg_queue, 0, MSG_MAX_LEN);
// //     if (ret != OSAL_SUCCESS) {
// //         printf("create queue failure!,error:%x\n", ret);
// //     }
// //     printf("create the queue success! queue_id = %d\n", g_msg_queue);
// //     osal_task *task_handle = NULL;
// //     // osal_task *env_task_handle = NULL;
// //     osal_kthread_lock();
//     task_handle = osal_kthread_create((osal_kthread_handler)mqtt_task, 0, "MqttDemoTask", MQTT_STA_TASK_STACK_SIZE);
//     if (task_handle != NULL) {
//         osal_kthread_set_priority(task_handle, MQTT_STA_TASK_PRIO);
//         osal_kfree(task_handle);
//     }
//     // env_task_handle =
//     //     osal_kthread_create((osal_kthread_handler)environment_task_entry, 0, "EnvDemoTask",
//     //     MQTT_STA_TASK_STACK_SIZE);
//     // if (env_task_handle != NULL) {
//     //     osal_kthread_set_priority(env_task_handle, MQTT_STA_TASK_PRIO);
//     //     osal_kfree(env_task_handle);
//     // }
//     osal_kthread_unlock();
// }

// /* Run the udp_client_sample_task. */
// app_run(mqtt_sample_entry);