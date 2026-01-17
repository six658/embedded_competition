#include "cmsis_os2.h"
#include "app_init.h"
#include <std_def.h>
#include "soc_osal.h"
#include "stdlib.h"
#include "string.h"
#include "unistd.h"
#include "td_base.h"
#include "td_type.h"
#include "MQTTClient.h"
#include "mqtt_client.h"
static MQTTClient client;
char* datetime_watch = NULL; // 用于存储时间字符串，初始化为 NULL
bool datetime_watch_set = false; // 标记是否已成功设置
#if USE_SSL
static MQTTClient_SSLOptions configureSSLOptions() 
{
    MQTTClient_SSLOptions ssl_opts = MQTTClient_SSLOptions_initializer;
    ssl_opts.enableServerCertAuth = 1;
    // CA_CERTIFICATE_FILE_Path specify server CA
    // ssl_opts.trustStore = CA_CERTIFICATE_FILE_Path;
    return ssl_opts;
}
#endif

void publish(MQTTClient client, char *topic, char *payload) 
{
    MQTTClient_message message = MQTTClient_message_initializer;
    message.payload = payload;
    message.payloadlen = strlen(payload);
    message.qos = QOS;
    message.retained = 0;
    MQTTClient_deliveryToken token;
    MQTTClient_publishMessage5(client, topic, &message, &token);
    MQTTClient_waitForCompletion(client, token, TIMEOUT);
    printf("Send `%s` to topic `%s` \n", payload, topic);
}
void set_global_datetime_watch(const char* new_value) {
    if (datetime_watch != NULL) {
        // 如果之前有分配的内存，先释放它
        // 注意：这里假设 soc_osal.h 中有对应的内存释放函数，例如 osal_free 或 free
        // 如果您平台使用其他内存管理方式，请替换为对应的函数
        osal_vfree(datetime_watch); // 使用您RTOS提供的内存释放函数
        datetime_watch = NULL;
    }

    if (new_value != NULL) {
        size_t len = strlen(new_value);
        // 分配足够的内存来存储新字符串和空终止符
        // 注意：这里假设 soc_osal.h 中有对应的内存分配函数，例如 osal_malloc 或 malloc
        datetime_watch = (char*)osal_vmalloc(len + 1); // 使用您RTOS提供的内存分配函数
        if (datetime_watch != NULL) {
            strcpy(datetime_watch, new_value); // 复制内容
        } else {
            // 内存分配失败处理
            printf("Error: Failed to allocate memory for datetime_watch!\n");
            // 根据您的错误处理策略，这里可能需要更多的操作，例如系统复位或错误日志
        }
    }
}


// Define the on_message callback function to print the content of the messages received by the subscribed topic
static int on_message(void *context, char *topicName, int topicLen, MQTTClient_message *message) 
{
    UNUSED(context);
    UNUSED(topicLen);
    char *payload = message->payload;
    printf("Received `%s` from `%s` topic \n", payload, topicName);
   if (strcmp(topicName, "testM2M/date_time_set_to_watch") == 0)
    {
        set_global_datetime_watch(payload);
        if (payload != NULL) {
            datetime_watch_set = true;
            printf("Successfully set datetime_watch to: %s\n", datetime_watch);
        } 
        else {
            datetime_watch_set = false;
        }
    }
    MQTTClient_freeMessage(&message);
    MQTTClient_free(topicName);
    return 1;
}

void mqtt_client_deinit(void)
{
    enum MQTTReasonCodes reasonCode = 0;
    MQTTProperties props;
    MQTTClient_disconnect5(client, 0, reasonCode, &props);
    MQTTClient_destroy(&client);
}

void mqtt_client_init(void) 
{
    int rc;
    MQTTResponse ret;
    MQTTClient_init_options ops;
    ops.do_openssl_init = 0;
    MQTTClient_global_init(&ops);
    MQTTClient_createOptions create_opts = { {'M', 'Q', 'C', 'O'}, 0, MQTTVERSION_5 };

    rc = MQTTClient_createWithOptions(&client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_DEFAULT, NULL, &create_opts);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("Failed to create mqtt client, return code %d\n", rc);
    }
    // 设置MQTT消息接受回调函数
    MQTTClient_setCallbacks(client, NULL, NULL, on_message, NULL);
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer5;
    conn_opts.username = USERNAME;
    conn_opts.password = PASSWORD;
    MQTTProperties props = MQTTProperties_initializer;
    MQTTProperties willProps = MQTTProperties_initializer;

    
    #if USE_SSL
        MQTTClient_SSLOptions ssl_opts = configureSSLOptions();
        conn_opts.ssl = &ssl_opts;
    #endif

    ret = MQTTClient_connect5(client, &conn_opts, &props, &willProps);
    if (ret.reasonCode == MQTTREASONCODE_SUCCESS) {
        printf("Connected to MQTT Broker!\n");
    } else {
        printf("failed to connect to MQTT Broker, return code %d\n", (int8_t)ret.reasonCode);
    }
    MQTTResponse_free(ret);
    // subscribe topic
    MQTTSubscribe_options subopts = MQTTSubscribe_options_initializer;

    subopts.retainAsPublished = 1;
    subopts.noLocal = 0;
    subopts.retainHandling = 0;

    ret = MQTTClient_subscribe5(client, TOPIC, QOS, &subopts, &props);
    if (ret.reasonCode == MQTTREASONCODE_SUCCESS) {
        printf("subscribe topic succ!\n");
    } else {
        printf("failed to connect to MQTT Broker, return code %d\n", (int8_t)ret.reasonCode);
    }

    for (int i = 0; i < 5; i++) {
        publish(client,"testM2M/watch_setdate","watch_setdate");
        (void)osDelay(100);
    }
    MQTTResponse_free(ret);
}
void set_time(void)
{
        for (int i = 0; i < 5; i++) 
    {
        publish(client,"testM2M/watch_setdate","watch_setdate");
        (void)osDelay(100);
    }
}
void pub_hr_sp(int hr_,int sp_)
{
    // 定义一个足够大的字符数组来存储格式化后的字符串
    // 假设心率和血氧值都是两位或三位，加上 "HR:", " SpO2:", 空格和空字符 '\0'
    // 比如 "HR:120 SpO2:99" 大约需要 15-20 个字符
    char hr_sp_buffer[32]; // 分配32字节，确保足够容纳

   
        int chars_written = snprintf(hr_sp_buffer, sizeof(hr_sp_buffer), "HR:%d SpO2:%d", hr_, sp_);

        // 检查 snprintf 是否成功写入，或是否被截断
        if (chars_written < 0 || (size_t)chars_written >= sizeof(hr_sp_buffer)) 
        {
           
        }

        else{publish(client, "testM2M/pub_hr_sp", hr_sp_buffer);
        (void)osDelay(100);}
        
    
}