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

#include "huawei_iot.h"


osThreadId_t mqtt_init_task_id; // mqtt订阅数据任务
extern float Breath_Rate;
extern float Heartbeat_Rate;
extern float Total_Phase;
extern float Breath_Phase;
extern float Heart_Phase;

#ifdef IOT
char *g_username = "67f923586055f346aa166dd9_ws63_01_id";
char *g_password = "e63464fdb972e63051dd92276f341980a214fe8f7d12ae7e29aaa893fecebe5c";
#endif

char g_send_buffer[512] = {0}; // 发布数据缓冲区
char g_response_id[100] = {0}; // 保存命令id缓冲区
char g_response_buf[] =
    "{\"result_code\": 0,\"response_name\": \"beep\",\"paras\": {\"result\": \"success\"}}"; // 响应json
uint8_t g_cmdFlag;
MQTTClient client;
volatile MQTTClient_deliveryToken deliveredToken;
extern int MQTTClient_init(void);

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

/**
 * @brief MQTT消息发布函数
 *
 * @param topic MQTT主题
 * @param msg 要发布的消息内容
 * @return int 返回发布结果
 *             - MQTTCLIENT_SUCCESS 发布成功
 *             - 其他值 发布失败
 *
 * @details 该函数用于向指定的MQTT主题发布消息。消息以QoS 1级别发送，
 *          不保留消息。函数会打印发布的消息内容和主题信息。
 */
/**
 * @brief 发布MQTT消息
 *
 * @param topic 要发布的消息主题
 * @param msg 要发布的消息内容
 * @return int 返回MQTT操作结果码，MQTTCLIENT_SUCCESS表示成功
 *
 * @note 该函数会打印发布的消息内容和主题，并在发布失败时打印错误信息
 */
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
/**
 * @brief MQTT消息发布完成的回调函数
 *
 * @param context 上下文指针，未使用
 * @param dt MQTT消息的传递令牌
 *
 * @details 当MQTT消息成功发布后，该函数会被调用。函数会打印确认消息，
 *          并将传递令牌保存到全局变量deliveredToken中。
 */
void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\n", dt);

    deliveredToken = dt;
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
int messageArrived(void *context, char *topic_name, int topic_len, MQTTClient_message *message)
{
    unused(context);
    unused(topic_len);
    printf("[Message recv topic]: %s\n", topic_name);
    printf("[Message]: %s\n", (char *)message->payload);
    // 进行传感器控制
    if (strstr((char *)message->payload, "true") != NULL)
        my_io_setval(SENSOR_IO, GPIO_LEVEL_HIGH);
    else
        my_io_setval(SENSOR_IO, GPIO_LEVEL_LOW);
    // 解析命令id
    parse_after_equal(topic_name, g_response_id);
    g_cmdFlag = 1;
    memset((char *)message->payload, 0, message->payloadlen);

    return 1; // 表示消息已被处理
}



// /**
//  * @brief 构建属性上报JSON数据
//  * 
//  * @param service_id 服务ID（如"ws63_01"）
//  * @param params 属性键值对数组（格式：{"属性名", 值指针, 类型},...）
//  * @param param_count 参数个数
//  * @return char* 生成的JSON字符串（需调用者释放内存）
//  * 
//  * @example 
//  * cJSON_param params[] = {{"temp", &temp_val, DECIMAL_TYPE}, 
//  *                        {"alarm", &alarm_flag, BOOL_TYPE}};
//  * char *json = build_properties_json("ws63_01", params, 2);
//  */
// typedef enum {
//     INT_TYPE,
//     DECIMAL_TYPE,
//     BOOL_TYPE
// } DataType;

// typedef struct {
//     const char *key;
//     void *value;
//     DataType type;
// } cJSON_param;

/**
 * @brief 构建属性JSON字符串
 *
 * 根据给定的服务ID和参数列表，构建一个符合华为云IoT平台要求的JSON字符串。
 *
 * @param service_id 服务ID字符串
 * @param params 参数数组，包含键值对和数据类型
 * @param param_count 参数数量
 * @return char* 返回生成的JSON字符串，使用后需要调用free释放内存
 *
 * @note 支持的参数类型包括：整型(INT_TYPE)、浮点型(DECIMAL_TYPE)、布尔型(BOOL_TYPE)
 */
char *build_properties_json(const char *service_id, cJSON_param *params, int param_count)
{
    cJSON *root = cJSON_CreateObject();
    cJSON *services = cJSON_AddArrayToObject(root, "services");
    cJSON *service = cJSON_CreateObject();
    
    cJSON_AddStringToObject(service, "service_id", service_id);
    cJSON *properties = cJSON_AddObjectToObject(service, "properties");

    for (int i = 0; i < param_count; i++) {
        switch (params[i].type) {
            case INT_TYPE:
                cJSON_AddNumberToObject(properties, params[i].key, *(int*)params[i].value);
                break;
            case DECIMAL_TYPE:
                cJSON_AddNumberToObject(properties, params[i].key, *(float*)params[i].value);
                break;
            case BOOL_TYPE:
                cJSON_AddBoolToObject(properties, params[i].key, *(bool*)params[i].value);
                break;
        }
    }
    
    cJSON_AddItemToArray(services, service);
    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    return json_str;
}

/**
 * @brief 构建命令响应JSON数据
 * 
 * @param result_code 响应码（0成功）
 * @param response_name 命令名称（如"beep"）
 * @param result_msg 结果描述（如"success"）
 * @return char* 生成的JSON字符串（需调用者释放内存）
 */
char* build_command_response(int result_code, const char *response_name, const char *result_msg) {
    cJSON *root = cJSON_CreateObject();
    cJSON_AddNumberToObject(root, "result_code", result_code);
    cJSON_AddStringToObject(root, "response_name", response_name);
    
    cJSON *paras = cJSON_AddObjectToObject(root, "paras");
    cJSON_AddStringToObject(paras, "result", result_msg);
    
    char *json_str = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    return json_str;
}

/**
 * @brief 释放cJSON生成的字符串内存
 */
void free_cjson_buffer(char *buf) {
    if (buf != NULL) {
        free(buf);
    }
}



/**
 * @brief 建立并维护MQTT连接，处理消息收发
 *
 * 该函数完成以下功能:
 * 1. 初始化并创建MQTT客户端
 * 2. 设置连接参数和回调函数
 * 3. 连接到MQTT服务器
 * 4. 订阅指定主题
 * 5. 进入消息处理循环:
 *    - 处理平台下发的命令
 *    - 定期上报传感器数据
 *
 * @return ERRCODE_SUCC 连接成功
 * @return ERRCODE_FAIL 连接失败
 */
errcode_t mqtt_connect(void)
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
    osDelay(DELAY_TIME_MS);
    // 订阅MQTT主题
    mqtt_subscribe(MQTT_CMDTOPIC_SUB);
    while (1) {
        // 响应平台命令部分
        osDelay(DELAY_TIME_MS); // 需要延时 否则会发布失败
        if (g_cmdFlag) {
             sprintf(g_send_buffer, MQTT_CLIENT_RESPONSE, g_response_id);
            // 设备响应命令
            mqtt_publish(g_send_buffer, g_response_buf);
            g_cmdFlag = 0;
            memset(g_response_id, 0, sizeof(g_response_id) / sizeof(g_response_id[0]));
        }
        // 属性上报部分
        osDelay(DELAY_TIME_MS);
        memset(g_send_buffer, 0, sizeof(g_send_buffer) / sizeof(g_send_buffer[0]));
        // sprintf(g_send_buffer, MQTT_DATA_SEND, DATA_SEVER_NAME, DATA_ATTR_NAME,
        //         my_io_readval(SENSOR_IO) ? "true" : "false");
    //     double* Breath_Rate = &Breath_Rate;  // 从传感器读取
    //    uint32_t* Heartbeat_Rate = &Heartbeat_Rate;
        bool alarm = true;
        bool Alarm_State = my_io_readval(SENSOR_IO);
        osal_printk("breath_rate: %d\n", (int)Breath_Rate);
        osal_printk("heartbeat_rate: %d\n", (int)Heartbeat_Rate);
        // sprintf(g_send_buffer, MQTT_DATA_SEND, DATA_SEVER_NAME, DATA_ATTR_NAME,
        //         my_io_readval(SENSOR_IO) ? "true" : "false");
        cJSON_param params[] = {
            {"Breath_Rate", &Breath_Rate, DECIMAL_TYPE},
            {"Heartbeat_Rate", &Heartbeat_Rate, DECIMAL_TYPE},
            {"Total_Phase", &Total_Phase, DECIMAL_TYPE}, 
            {"Breath_Phase", &Breath_Phase, DECIMAL_TYPE},
            {"Heart_Phase", &Heart_Phase, DECIMAL_TYPE},
            {"Alarm", &alarm, BOOL_TYPE},
            {"Alarm_State", &Alarm_State, BOOL_TYPE}
        };
        char *msg=build_properties_json(DATA_SEVER_NAME, params, 4);
        mqtt_publish(MQTT_DATATOPIC_PUB, msg);
        free_cjson_buffer(msg);
        // memset(g_send_buffer, 0, sizeof(g_send_buffer) / sizeof(g_send_buffer[0]));
    }
    return ERRCODE_SUCC;
}

void mqtt_init_task(const char *argument)
{
    unused(argument);
    my_gpio_init(SENSOR_IO);
    wifi_connect();
    osDelay(DELAY_TIME_MS);
    mqtt_connect();
}

// static void network_wifi_mqtt_example(void)
// {
//     printf("Enter HUAWEI IOT example()!");

//     osThreadAttr_t options;
//     options.name = "mqtt_init_task";
//     options.attr_bits = 0;
//     options.cb_mem = NULL;
//     options.cb_size = 0;
//     options.stack_mem = NULL;
//     options.stack_size = 0x2000;
//     options.priority = osPriorityNormal;

//     mqtt_init_task_id = osThreadNew((osThreadFunc_t)mqtt_init_task, NULL, &options);
//     if (mqtt_init_task_id != NULL) {
//         printf("ID = %d, Create mqtt_init_task_id is OK!", mqtt_init_task_id);
//     }
// }
// /* Run the sample. */
// app_run(network_wifi_mqtt_example);