#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "MQTTClient.h"
#include "osal_debug.h"
#include "los_memory.h"
#include "los_task.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "./wifi/wifi_connect.h"
#include "watchdog.h"
#include "./environment/ssd1306.h"
#include "./cjson/cjson_demo.h"
#include "./environment/aht20.h"
#include "./beep/pwm_demo.h"
#include "mqtt_demo.h"

#define MQTT_STA_TASK_PRIO 24
#define ENV_TASK_PRIO 25
#define MQTT_STA_TASK_STACK_SIZE 0x1000
#define ENV_TASK_STACK_SIZE 0x800
#define TIMEOUT 10000L
#define MSG_MAX_LEN 128  // 增加消息长度以容纳传感器数据
#define MSG_QUEUE_SIZE 32
#define MAX_RETRY_COUNT 5

static unsigned long g_msg_queue;
volatile MQTTClient_deliveryToken deliveredtoken;
MQTTClient client;
extern int MQTTClient_init(void);

// 定义传感器数据结构
typedef struct {
    float temperature;
    float humidity;
    float distance; // 可选：添加其他传感器数据
} SensorData;

// 增强MQTT消息结构
typedef struct {
    int msg_type;
    char* receive_payload;
    SensorData sensor_data; // 包含传感器数据
} MQTT_msg;

static void app_i2c_host_init(void)
{
    /* I2C主机模式初始化 */
    uapi_pin_set_mode(CONFIG_I2C_SCL_PIN, CONFIG_I2C_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_PIN, CONFIG_I2C_PIN_MODE);
    uapi_i2c_host_init(CONFIG_I2C_BUS_ID, I2C_SET_BAUDRATE);
}

void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message delivery confirmed, token: %d\r\n", dt);
    deliveredtoken = dt;
}

int msgArrved(void *context, char *topic_name, int topic_len, MQTTClient_message *message)
{
    unused(context);
    unused(topic_len);
    
    MQTT_msg receive_msg;
    receive_msg.msg_type = EN_MSG_PARS;
    receive_msg.receive_payload = (char*)message->payload;
    
    printf("Message arrived: topic=%s, payload=%.*s\n", 
           topic_name, message->payloadlen, (char*)message->payload);
    
    uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, &receive_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
    if (ret != OSAL_SUCCESS) {
        printf("Queue write failed: %#x\r\n", ret);
        return -1;
    }
    
    MQTTClient_freeMessage(&message);
    MQTTClient_free(topic_name);
    return 1;
}

void connlost(void *context, char *cause)
{
    unused(context);
    printf("Connection lost: %s\n", cause);
    // 触发重连机制
    mqtt_connect();
}

int mqtt_subscribe(const char *topic)
{
    printf("Subscribing to: %s\r\n", topic);
    return MQTTClient_subscribe(client, topic, QOS);
}

int mqtt_publish(const char *topic, const SensorData *sensor_data)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc;
    
    // 创建包含传感器数据的JSON
    char payload[128];
    snprintf(payload, sizeof(payload), 
             "{\"temp\":%.1f,\"hum\":%.1f,\"dist\":%.1f}",
             sensor_data->temperature,
             sensor_data->humidity,
             sensor_data->distance);
    
    pubmsg.payload = payload;
    pubmsg.payloadlen = strlen(payload);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;
    
    printf("Publishing to %s: %s\r\n", topic, payload);
    
    rc = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("Publish failed: %d\r\n", rc);
        return rc;
    }
    
    return MQTTCLIENT_SUCCESS;
}

int mqtt_connect(void)
{
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    int rc;
    int retry_count = 0;
    
    printf("Connecting to MQTT broker...\r\n");
    
    do {
        if (client) {
            MQTTClient_disconnect(client, 1000);
            MQTTClient_destroy(&client);
        }
        
        MQTTClient_create(&client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
        
        conn_opts.keepAliveInterval = 120;
        conn_opts.cleansession = 1;
        conn_opts.connectTimeout = 5;
        
        if (g_username != NULL) {
            conn_opts.username = g_username;
            conn_opts.password = g_password;
        }
        
        MQTTClient_setCallbacks(client, NULL, connlost, msgArrved, delivered);
        
        if ((rc = MQTTClient_connect(client, &conn_opts)) == MQTTCLIENT_SUCCESS) {
            printf("Connected successfully\r\n");
            return 0;
        }
        
        printf("Connection failed (%d), retrying...\n", rc);
        osal_msleep(2000);
    } while (retry_count++ < MAX_RETRY_COUNT);
    
    printf("Failed to connect after %d attempts\n", MAX_RETRY_COUNT);
    return -1;
}

int mqtt_task(void)
{
    int ret = 0;
    char *cmd_topic = NULL;
    char *report_topic = NULL;
    
    // 初始化硬件
    app_i2c_host_init();  // 主机模式初始化
    aht20_init();         // 初始化温湿度传感器
    
    // 创建MQTT主题
    cmd_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/commands/#");
    report_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/properties/report");
    
    // 主循环
    while (1) {
        // 确保网络连接
        if (!wifi_is_connected()) {
            wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
        }
        
        // 确保MQTT连接
        if (!MQTTClient_isConnected(client)) {
            mqtt_connect();
            mqtt_subscribe(cmd_topic);
        }
        
        // 处理消息队列
        MQTT_msg msg;
        uint32_t msg_size = sizeof(MQTT_msg);
        uint32_t queue_ret;
        
        while ((queue_ret = osal_msg_queue_read_copy(g_msg_queue, &msg, &msg_size, 0)) == OSAL_SUCCESS) {
            switch (msg.msg_type) {
                case EN_MSG_PARS:
                    printf("Parsing command: %s\n", msg.receive_payload);
                    char *beep_status = parse_json(msg.receive_payload);
                    pwm_task(beep_status); // 控制蜂鸣器
                    break;
                    
                case EN_MSG_REPORT:
                    printf("Reporting sensor data\n");
                    mqtt_publish(report_topic, &msg.sensor_data);
                    break;
                    
                default:
                    printf("Unknown message type: %d\n", msg.msg_type);
                    break;
            }
        }
        
        osal_msleep(500); // 降低CPU占用
    }
    
    // 清理资源
    osal_kfree(cmd_topic);
    osal_kfree(report_topic);
    return ret;
}

void environment_task_entry(void)
{
    SensorData sensor_data;
    
    while (1) {
        // 读取传感器数据
        if (aht20_read(&sensor_data.temperature, &sensor_data.humidity) != 0) {
            printf("AHT20 read failed\n");
        }
        
        // 可选：读取其他传感器（如测距）
        // sensor_data.distance = read_distance_sensor();
        
        // 创建上报消息
        MQTT_msg report_msg = {
            .msg_type = EN_MSG_REPORT,
            .sensor_data = sensor_data
        };
        
        // 发送到消息队列
        uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, &report_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
        if (ret != OSAL_SUCCESS) {
            printf("Queue write failed: %#x\n", ret);
        }
        
        osal_msleep(2000); // 2秒采集一次
    }
}

static void mqtt_sample_entry(void)
{
    uint32_t ret;
    uapi_watchdog_disable();
    
    // 创建消息队列
    ret = osal_msg_queue_create("mqtt_queue", MSG_QUEUE_SIZE, &g_msg_queue, 0, MSG_MAX_LEN);
    if (ret != OSAL_SUCCESS) {
        printf("Queue creation failed: %#x\n", ret);
        return;
    }
    
    // 创建任务
    osal_task *mqtt_task_handle = NULL;
    osal_task *env_task_handle = NULL;
    
    osal_kthread_lock();
    
    // MQTT通信任务
    mqtt_task_handle = osal_kthread_create((osal_kthread_handler)mqtt_task, 
                                          0, "MqttTask", MQTT_STA_TASK_STACK_SIZE);
    if (mqtt_task_handle) {
        osal_kthread_set_priority(mqtt_task_handle, MQTT_STA_TASK_PRIO);
    }
    
    // 传感器采集任务
    env_task_handle = osal_kthread_create((osal_kthread_handler)environment_task_entry, 
                                        0, "EnvTask", ENV_TASK_STACK_SIZE);
    if (env_task_handle) {
        osal_kthread_set_priority(env_task_handle, ENV_TASK_PRIO);
    }
    
    osal_kthread_unlock();
}

/* Run the mqtt_sample_entry */
app_run(mqtt_sample_entry);