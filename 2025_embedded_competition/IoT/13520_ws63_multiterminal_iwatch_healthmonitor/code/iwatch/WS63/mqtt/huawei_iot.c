/*
 * Modified to connect to ThingsCloud MQTT broker and use correct attribute reporting format.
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
#include "bsp/bsp.h"

//波形数据(-128 to +127)[source:27]
    //extern int8_t mks_waveform_data[MKS_WAVEFORM_SAMPLES];
    //心率(bpm)[source:27]
    extern uint8_t mks_heart_rate;
    //血氧(%)[source:27]
    extern uint8_t mks_spo2;
    //微循环 [source:27]
    extern uint8_t mks_bk;
    //疲劳指数 [source:27]
    extern uint8_t mks_tir;



#define MKS_WAVEFORM_SAMPLES NULL

// 声明用于MQTT初始化任务的线程ID
osThreadId_t mqtt_init_task_id;

// MQTT代理服务器设置
#define SERVER_IP_ADDR "bj-3-mqtt.iot-api.com"  // MQTT代理的IP地址
#define SERVER_IP_PORT 1883                      // MQTT代理的端口号
#define CLIENT_ID "dbnmks40tlgd14ca"             // 客户端ID

// MQTT订阅和发布的主题
#define MQTT_CMDTOPIC_SUB "command/send/+"  // 订阅命令主题
#define MQTT_DATATOPIC_PUB "attributes"     // 发布数据的主题
#define MQTT_CLIENT_RESPONSE "v1/devices/dbnmks40tlgd14ca/response"  // 响应主题

// 数据属性
#define DATA_SEVER_NAME "Switch"
#define DATA_ATTR_NAME "iwatch_state"
#define MQTT_DATA_SEND "{\"%s\": %s, \"heartRate\": %s, \"bloodOxygen\": %s,\"microCycle\":%s, \"fatigueIndex\":%s}"

// MQTT连接设置
#define KEEP_ALIVE_INTERVAL 120 // Keep-alive间隔（单位：秒）
#define DELAY_TIME_MS 30000      // 任务之间的延迟时间（单位：毫秒）
#define IOT

#ifdef IOT
char *g_username = "dbnmks40tlgd14ca";
char *g_password = "pANfkG56lT";
#endif

// 数据存储缓冲区
char g_send_buffer[512] = {0};
char g_response_id[100] = {0};
char g_response_buf[] = "{\"result_code\": 0,\"response_name\": \"iwatch\",\"paras\": {\"result\": \"success\"}}";
uint8_t g_cmdFlag;      // 标志位，指示是否接收到命令
MQTTClient client;      // MQTT客户端实例
volatile MQTTClient_deliveryToken deliveredToken;   // 消息投递的标记（用于确认消息投递）
extern int MQTTClient_init(void);   // MQTT客户端初始化函数

// 连接丢失的回调函数
void connlost(void *context, char *cause) {
    unused(context);    // 避免未使用参数的警告
    printf("Connection lost: %s\n", cause);     // 输出连接丢失的原因
}

// 订阅MQTT主题
int mqtt_subscribe(const char *topic) {
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, 1);  // 以QoS级别1订阅主题
    return 0;
}

// 向MQTT主题发布消息
int mqtt_publish(const char *topic, char *msg) {
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int ret = 0;
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);   // 设置消息的长度
    pubmsg.qos = 1;                         // 设置QoS级别1
    pubmsg.retained = 0;                    // 不保留消息
    printf("[payload]:  %s, [topic]: %s\r\n", msg, topic);          // 输出消息和主题
    ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);// 发布消息
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("mqtt publish failed\r\n");
        return ret;     // 如果发布失败，返回错误码
    }
    return ret;
}

// 消息投递确认的回调函数
void delivered(void *context, MQTTClient_deliveryToken dt) {
    unused(context);// 避免未使用参数的警告
    printf("Message with token value %d delivery confirmed\n", dt);     // 输出投递确认信息
    deliveredToken = dt;
}

// 辅助函数，解析字符串中'='后面的部分
void parse_after_equal(const char *input, char *output) {
    const char *equalsign = strchr(input, '=');
    if (equalsign != NULL) {
        strcpy(output, equalsign + 1);  // 将'='后面的字符串复制到output中
    }
}

// 消息到达的回调函数
int messageArrived(void *context, char *topic_name, int topic_len, MQTTClient_message *message) {
    unused(context);    // 避免未使用参数的警告
    unused(topic_len);
    printf("[Message recv topic]: %s\n", topic_name);       // 输出接收到的主题
    printf("[Message]: %s\n", (char *)message->payload);    // 输出接收到的消息

    // 检查消息内容是否包含"true"，如果是则控制GPIO引脚
    if (strstr((char *)message->payload, "true") != NULL)
        my_io_setval(SENSOR_IO, GPIO_LEVEL_HIGH);
    else
        my_io_setval(SENSOR_IO, GPIO_LEVEL_LOW);

    parse_after_equal(topic_name, g_response_id);   // 从主题中提取响应ID
    g_cmdFlag = 1;      // 设置标志位，表示命令已接收
    memset((char *)message->payload, 0, message->payloadlen);   // 清空消息内容
    return 1;
}

// 连接MQTT代理的函数
static errcode_t mqtt_connect(void) {
    int ret;
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    MQTTClient_init();              // 初始化MQTT客户端
    ret = MQTTClient_create(&client, SERVER_IP_ADDR, CLIENT_ID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("Failed to create MQTT client, return code %d\n", ret);
        return ERRCODE_FAIL;        // 如果创建失败，返回失败
    }

    conn_opts.keepAliveInterval = KEEP_ALIVE_INTERVAL;      // 设置Keep-alive间隔
    conn_opts.cleansession = 1;                             // 启用清除会话
#ifdef IOT
    conn_opts.username = g_username;        // 设置MQTT用户名
    conn_opts.password = g_password;        // 设置MQTT密码
#endif
    MQTTClient_setCallbacks(client, NULL, connlost, messageArrived, delivered); // 设置MQTT回调函数

    if ((ret = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
        printf("Failed to connect, return code %d\n", ret);
        MQTTClient_destroy(&client);             // 如果连接失败，销毁客户端
        return ERRCODE_FAIL;                     // 返回失败
    }
    printf("Connected to MQTT broker!\n");       // 输出连接成功的消息
    osDelay(DELAY_TIME_MS);                      // 延迟以确保连接稳定
    mqtt_subscribe(MQTT_CMDTOPIC_SUB);           // 订阅命令主题

    // 模拟传感器读取并定期发送数据
    char temper[10], accelerate[10];
    float temp = 11.11, acceler = 11.11;
    sprintf(temper, "%.2f", temp);// 将温度格式化为字符串
    sprintf(accelerate, "%.2f", acceler);// 将加速度格式化为字符串

    //心血管
    char heartRate[10], bloodOxygen[10], microCycle[10], fatigueIndex[10];
    

    sprintf(heartRate, "%d", mks_heart_rate);
    sprintf(bloodOxygen, "%d", mks_spo2);
    sprintf(microCycle, "%d", mks_bk);
    sprintf(fatigueIndex, "%d", mks_tir);

    while (1) {
        osDelay(DELAY_TIME_MS);// 延迟
        if (g_cmdFlag) {
            // 如果收到命令，发布响应消息
            sprintf(g_send_buffer, MQTT_CLIENT_RESPONSE, g_response_id);
            mqtt_publish(g_send_buffer, g_response_buf);
            g_cmdFlag = 0;// 重置命令标志位
            memset(g_response_id, 0, sizeof(g_response_id));// 清空响应ID
        }
        osDelay(DELAY_TIME_MS);// 延迟
        memset(g_send_buffer, 0, sizeof(g_send_buffer));// 清空发送缓冲区
        sprintf(g_send_buffer, MQTT_DATA_SEND, DATA_ATTR_NAME,
                my_io_readval(SENSOR_IO) ? "true" : "false",
                heartRate, bloodOxygen, microCycle, fatigueIndex);
        mqtt_publish(MQTT_DATATOPIC_PUB, g_send_buffer);
        memset(g_send_buffer, 0, sizeof(g_send_buffer));
    }
    return ERRCODE_SUCC;
}

void mqtt_init_task(const char *argument) {
    unused(argument);
    my_gpio_init(SENSOR_IO);
    wifi_connect();
    osDelay(DELAY_TIME_MS);
    mqtt_connect();
}

static void network_wifi_mqtt_example(void) {
    printf("Enter ThingsCloud MQTT example()!");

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

app_run(network_wifi_mqtt_example);
