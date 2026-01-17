#include "bsp_init.h"
#include "mqtt.h"
#include "cJSON.h"
#include "sgp30.h"
#ifdef IOT
char *g_username = "home";
char *g_password = "ed393ebdb886b8d9f6fa7f2f2a6af004ff6b28128f0d67bb2409379d5d52973b";
#endif

uint8_t g_cmdFlag;
msg_data_t sys_msg_data = {0}; // 传感器的数据
uint8_t mqtt_conn;
char g_send_buffer[1024] = {0}; // 发布数据缓冲区
char g_response_id[100] = {0}; // 保存命令id缓冲区

MQTTClient client;
volatile MQTTClient_deliveryToken deliveredToken;
extern int MQTTClient_init(void);

/* 回调函数，处理连接丢失 */
void connlost(void *context, char *cause)
{
    unused(context);
    printf("Connection lost: %s\n", cause);
}
/**
 * 订阅指定主题
 * 
 * @param topic 需要订阅的主题名称
 * @return 总是返回0，表示成功
 * 
 * 此函数使用MQTT协议订阅一个指定的主题订阅操作由MQTT客户端库执行
 * 它的目的是让MQTT客户端接收特定主题的消息
 */
int mqtt_subscribe(const char *topic)
{
    // 表示订阅操作开始
    printf("subscribe start\r\n");
    
    // 执行订阅操作，其中client是MQTT客户端实例，topic是订阅的主题，1表示QoS等级
    MQTTClient_subscribe(client, topic, 1);
    
    // 返回0，表示订阅操作成功完成
    return 0;
}

/**
 * @brief 发布MQTT消息到指定主题
 * 
 * 该函数初始化MQTT消息，设置消息的有效载荷、QoS等级等参数，并调用MQTT客户端函数发布消息
 * 
 * @param topic 消息发布的目标主题
 * @param msg 要发布的消息内容
 * @return int 返回MQTT客户端函数调用的结果，表示发布是否成功
 */
int mqtt_publish(const char *topic, char *msg)
{
    // 初始化MQTT消息结构体
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    // 用于存储发布消息的令牌
    MQTTClient_deliveryToken token;
    // 用于存储函数执行结果的变量
    int ret = 0;

    // 设置消息的有效载荷为传入的消息内容
    pubmsg.payload = msg;
    // 设置有效载荷长度为消息内容的长度
    pubmsg.payloadlen = (int)strlen(msg);
    // 设置消息的QoS等级为1
    pubmsg.qos = 1;
    // 设置消息是否保留，0表示不保留
    pubmsg.retained = 0;

    // （此行代码被注释掉）可以用于调试，打印消息内容和主题
    // printf("[payload]:  %s, [topic]: %s\r\n", msg, topic);

    // 调用MQTT客户端函数发布消息
    ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    // 如果发布失败，打印错误信息并返回错误代码
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("mqtt publish failed\r\n");
        return ret;
    }

    // 返回函数执行结果
    return ret;
}

/* 回调函数，处理消息到达 */
/**
 * 当消息成功交付时调用的回调函数。
 * 
 * @param context 应用程序提供的上下文信息，这里未使用。
 * @param dt 消息的唯一标识符，用于跟踪消息的交付情况。
 */
void delivered(void *context, MQTTClient_deliveryToken dt)
{
    // 忽略未使用的上下文参数，以避免编译器警告。
    unused(context);

    // 打印消息交付确认信息，包括消息的令牌值。
    printf("Message with token value %d delivery confirmed\n", dt);

    // 将交付的令牌存储在全局变量中，以便后续使用。
    deliveredToken = dt;
}
// 解析字符串并保存到数组中
/**
 * 解析字符串中等号后的部分
 * 
 * @param input 输入的字符串，期望包含等号
 * @param output 输出等号后的字符串，由调用者负责内存分配
 * 
 * 该函数查找输入字符串中的等号，如果找到，将等号后的部分复制到输出参数
 * 如果输入字符串中没有等号，则输出参数不会被修改
 */
void parse_after_equal(const char *input, char *output)
{
    // 查找输入字符串中的等号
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
    unused(topic_name);
    const char *payload = (char *)message->payload;  // 提取有效载荷为公共变量
    cJSON *root = cJSON_Parse(payload);
    cJSON *paras = cJSON_GetObjectItem(root, "paras");
     printf("[Message]: %s\n", (char *)message->payload);
    // 进行传感器控制
    if (strstr((char *)message->payload, "autoMode") != NULL) {
        if (strstr((char *)message->payload, "ON") != NULL) {
            sys_msg_data.smartControl_flag = 1;
        } else if (strstr((char *)message->payload, "OFF") != NULL) {
            sys_msg_data.smartControl_flag = 0;
            FAN2_OFF();    
            FAN1_OFF();
            LED_OFF();
            BEEP_OFF();

        }
    } else if (strstr((char *)message->payload, "AC") != NULL) {
        if (strstr((char *)message->payload, "ON") != NULL) {
            FAN2_ON();
            sys_msg_data.AC_Status = 1;
        } else if (strstr((char *)message->payload, "OFF") != NULL) {
            FAN2_OFF();
            sys_msg_data.AC_Status = 0;      
        }
    } else if (strstr((char *)message->payload, "lamp_mode") != NULL) {
        if (strstr((char *)message->payload, "ON") != NULL) {
            LED_ON();
            sys_msg_data.lamp_state = 1;
        } else if (strstr((char *)message->payload, "OFF") != NULL) {
            LED_OFF();
            sys_msg_data.lamp_state = 0;
        }
    } else if (strstr((char *)message->payload, "beep_mode") != NULL) {
        if (strstr((char *)message->payload, "ON") != NULL) {
            BEEP_ON();
            sys_msg_data.beep_status = 1;
        } else if (strstr((char *)message->payload, "OFF") != NULL) {
            BEEP_OFF();
            sys_msg_data.beep_status = 0;
        }
    } else if (strstr((char *)message->payload, "threshold_value") != NULL) {
        // 解析阈值上下限
        cJSON *ps = cJSON_GetObjectItem(paras, "ps");
        if (ps) {
            sys_msg_data.threshold_value.ps_threshold_value = ps->valueint;
        }
        cJSON *temp = cJSON_GetObjectItem(paras, "temp");
        if (temp) {
            sys_msg_data.threshold_value.temp_threshold_value = temp->valueint;
        }
        cJSON *als = cJSON_GetObjectItem(paras, "als");
        if (als) {
            sys_msg_data.threshold_value.als_threshold_value = als->valueint;
        }
                cJSON *TVOC = cJSON_GetObjectItem(paras, "TVOC");
        if (TVOC) {
            sys_msg_data.threshold_value.TVOC_threshold_value = TVOC->valueint;
        }
        ps = NULL;
        temp = NULL;
        als = NULL;
        TVOC = NULL;
    }
    // printf("[Message]: %s\n", payload);
    // 进行传感器控制（保持原有逻辑，优化代码可读性）
    // if (strstr(payload, "autoMode") != NULL) {
    //     if (strstr(payload, "ON") != NULL) {
    //         sys_msg_data.smartControl_flag = 1;
    //     } else if (strstr(payload, "OFF") != NULL) {
    //         sys_msg_data.smartControl_flag = 0;
    //     }
    // }  else if (strstr(payload, "lamp_mode") != NULL) {
    //     if (strstr(payload, "ON") != NULL) {
    //         sys_msg_data.lamp_state = LAMP_ON;
    //     } else if (strstr(payload, "OFF") != NULL) {
    //         sys_msg_data.lamp_state = LAMP_OFF;
    //     }
    // } else if (strstr(payload, "beep_mode") != NULL) {
    //     if (strstr(payload, "ON") != NULL) {
    //         sys_msg_data.beep_status = BEEP_STATUS_ON;
    //     } else if (strstr(payload, "OFF") != NULL) {
    //         sys_msg_data.beep_status = BEEP_STATUS_OFF;
    //     }
    // }else if (strstr(payload, "AC") != NULL) {
    //     if (strstr(payload, "ON") != NULL) {
    //         sys_msg_data.AC_Status=AC_ON;
    //     } else if (strstr(payload, "OFF") != NULL) {
    //         sys_msg_data.AC_Status=AC_OFF;
    //     }
    // } else if (strstr(payload, "threshold_value") != NULL) {
    //     // 解析阈值上下限（保持原有解析逻辑）
    //     cJSON *ps = cJSON_GetObjectItem(paras, "ps");
    //     if (ps) sys_msg_data.threshold_value.ps_threshold_value = ps->valueint;
    //     cJSON *temp = cJSON_GetObjectItem(paras, "temp");
    //     if (temp) sys_msg_data.threshold_value.temp_threshold_value = temp->valueint;
    //     cJSON *als = cJSON_GetObjectItem(paras, "als");
    //     if (als) sys_msg_data.threshold_value.als_threshold_value = als->valueint;
    //     cJSON *TVOC = cJSON_GetObjectItem(paras, "TVOC");
    //     if (TVOC) sys_msg_data.threshold_value.TVOC_threshold_value = TVOC->valueint;
    //     ps = temp = als = TVOC = NULL;
    // }

    // 解析命令id
    parse_after_equal(topic_name, g_response_id);
    g_cmdFlag = 1;
    memset((char *)message->payload, 0, message->payloadlen);

    return 1; // 表示消息已被处理
}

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
        MQTTClient_destroy(&client); // 连接失败时销毁客户端
        mqtt_conn = 2;
        return ERRCODE_FAIL;
    }
    osDelay(DELAY_TIME_MS);
    // 订阅MQTT主题
    mqtt_conn = 1;
    osDelay(100); // 需要延时 否则会发布失败
    while (1) {
        // "{\"services\": [{\"service_id\": \"control\",\"properties\": {\"humidity\" : \"%.1f\",\"temperature\" : "
        // "\"%.1f\",\"fan\" : \"%s\" ,   \"autoMode\" : \"%s\" ,     \"alsData\" : \"%d\" ,   \"is_Body\" : \"%s\" , "
        // "\"lamp_state\" : \"%s\" ,\"temp_threshold\" : \"%d\" , \"ps_threshold\" : \"%d\" ,   \"beep\" : \"%s\" }}]}";
        // // 属性上报部分
        osDelay(DELAY_TIME_MS);
        memset(g_send_buffer, 0, sizeof(g_send_buffer) / sizeof(g_send_buffer[0]));
        sprintf(g_send_buffer, MQTT_DATA_SEND, sys_msg_data.humidity, sys_msg_data.temperature,
                sys_msg_data.smartControl_flag ? "ON" : "OFF",sys_msg_data.alsData,sys_msg_data.is_Body ? "YES" : "NO", 
                sys_msg_data.lamp_state ? "ON" : "OFF",sys_msg_data.threshold_value.temp_threshold_value, 
                sys_msg_data.threshold_value.ps_threshold_value,sys_msg_data.beep_status ? "ON" : "OFF",
                sys_msg_data.fg ? "ON" : "OFF",sys_msg_data.TVOC,sys_msg_data.AC_Status ? "ON" : "OFF");
        mqtt_publish(MQTT_DATATOPIC_PUB, g_send_buffer);
        memset(g_send_buffer, 0, sizeof(g_send_buffer) / sizeof(g_send_buffer[0]));
    }
    return ERRCODE_SUCC;
}

