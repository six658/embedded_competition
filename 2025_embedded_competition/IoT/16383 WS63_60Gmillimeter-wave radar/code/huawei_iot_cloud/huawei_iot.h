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
#include "cJSON.h"
 
extern osThreadId_t mqtt_init_task_id; // mqtt订阅数据任务
 extern uint32_t ldr_value;
 
 #define SERVER_IP_ADDR "aa8d0e16b3.iotda-device.cn-south-4.myhuaweicloud.com" // 接入地址
 #define SERVER_IP_PORT 1883                                                       // 端口号
 #define CLIENT_ID "67f923586055f346aa166dd9_ws63_01_id_0_0_2025041411"                                        // 设备id
 
 #define MQTT_CMDTOPIC_SUB "$oc/devices/67f923586055f346aa166dd9_ws63_01_id/sys/commands/#" // 平台下发命令
 
 #define MQTT_DATATOPIC_PUB "$oc/devices/67f923586055f346aa166dd9_ws63_01_id/sys/properties/report"                 // 属性上报topic
 #define MQTT_CLIENT_RESPONSE "$oc/devices/67f923586055f346aa166dd9_ws63_01_id/sys/commands/response/request_id=%s" // 命令响应topic
 
 #define DATA_SEVER_NAME "ws63_01"
 #define DATA_ATTR_NAME "beep_state"
 #define MQTT_DATA_SEND "{\"services\": [{\"service_id\": \"%s\",\"properties\": {\"%s\": %s }}]}" // 上报数据格式
 
 #define KEEP_ALIVE_INTERVAL 120
 #define DELAY_TIME_MS 200
 #define IOT
 
 #ifdef IOT
 extern char *g_username;
 extern char *g_password;
 #endif
 
 extern char g_send_buffer[]; // 发布数据缓冲区
 extern char g_response_id[]; // 保存命令id缓冲区
 extern char g_response_buf[];
 extern uint8_t g_cmdFlag;
 extern MQTTClient client;
 extern volatile MQTTClient_deliveryToken deliveredToken;

 /**
  * @brief 构建属性上报JSON数据
  * 
  * @param service_id 服务ID（如"ws63_01"）
  * @param params 属性键值对数组（格式：{"属性名", 值指针, 类型},...）
  * @param param_count 参数个数
  * @return char* 生成的JSON字符串（需调用者释放内存）
  * 
  * @example 
  * cJSON_param params[] = {{"temp", &temp_val, DECIMAL_TYPE}, 
  *                        {"alarm", &alarm_flag, BOOL_TYPE}};
  * char *json = build_properties_json("ws63_01", params, 2);
  */
 typedef enum {
    INT_TYPE,
    DECIMAL_TYPE,
    BOOL_TYPE
} DataType;

typedef struct {
    const char *key;
    void *value;
    DataType type;
} cJSON_param;


 extern int MQTTClient_init(void);
 
 /* 回调函数，处理连接丢失 */
 void connlost(void *context, char *cause);

 int mqtt_subscribe(const char *topic);

 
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
 int mqtt_publish(const char *topic, char *msg);

 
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
 void delivered(void *context, MQTTClient_deliveryToken dt);

 // 解析字符串并保存到数组中
 void parse_after_equal(const char *input, char *output);

 /* 回调函数，处理接收到的消息 */
 int messageArrived(void *context, char *topic_name, int topic_len, MQTTClient_message *message);

 
 char* build_properties_json(const char *service_id, cJSON_param *params, int param_count);

 
 /**
  * @brief 构建命令响应JSON数据
  * 
  * @param result_code 响应码（0成功）
  * @param response_name 命令名称（如"beep"）
  * @param result_msg 结果描述（如"success"）
  * @return char* 生成的JSON字符串（需调用者释放内存）
  */
 char* build_command_response(int result_code, const char *response_name, const char *result_msg);

 
 /**
  * @brief 释放cJSON生成的字符串内存
  */
 void free_cjson_buffer(char *buf);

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
errcode_t mqtt_connect(void);


void mqtt_init_task(const char *argument);