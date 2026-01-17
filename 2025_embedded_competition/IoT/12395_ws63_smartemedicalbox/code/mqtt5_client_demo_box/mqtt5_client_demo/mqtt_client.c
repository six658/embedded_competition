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
#include "time.h"
// #include "MQTTClient.h" // 重复
#include "MQTTClientPersistence.h"
#include "osal_debug.h"
// #include "MQTTClient.h" // 重复
#include "los_memory.h"
#include "los_task.h"
#include "pinctrl.h"
#include "common_def.h"
// #include "soc_osal.h" // 重复
#include "hal_gpio.h"
#include "systick.h"
#include "watchdog.h"
// #include "common_def.h" // 重复
// #include "pinctrl.h" // 重复
#include "pwm.h"
#include "tcxo.h"
// #include "soc_osal.h" // 重复
// #include "pinctrl.h" // 重复
// #include "pinctrl.h" // 重复
// #include "soc_osal.h" // 重复
#include "gpio.h"
// #include "osal_debug.h" // 重复
// #include "cmsis_os2.h" // 重复
// #include "app_init.h" // 重复
// #include "cmsis_os2.h" // 重复
// #include "app_init.h" // 重复
// #include <std_def.h> // 重复
// #include "soc_osal.h" // 重复
// #include "stdlib.h" // 重复
// #include "string.h" // 重复
// #include "unistd.h" // 重复
// #include "td_base.h" // 重复
// #include "td_type.h" // 重复
// #include "MQTTClientPersistence.h" // 重复
// #include "osal_debug.h" // 重复
// #include "MQTTClient.h" // 重复
// #include "los_memory.h" // 重复
// #include "los_task.h" // 重复
// #include "common_def.h" // 重复
// #include "soc_osal.h" // 重复
#include "timer.h"
// #include "osal_debug.h" // 重复
// #include "cmsis_os2.h" // 重复
// #include "app_init.h" // 重复
// #include "tcxo.h" // 重复
#include "chip_core_irq.h"
// #include "mqtt_client.h" // 重复
// #include "pinctrl.h" // 重复
// #include "common_def.h" // 重复
// #include "soc_osal.h" // 重复
// #include "hal_gpio.h" // 重复
// #include "systick.h" // 重复
// #include "watchdog.h" // 重复
// #include "common_def.h" // 重复
// #include "pinctrl.h" // 重复
// #include "pwm.h" // 重复
// #include "tcxo.h" // 重复
// #include "soc_osal.h" // 重复
// #include "pinctrl.h" // 重复
// #include "pinctrl.h // 重复
// #include "soc_osal.h" // 重复
// #include "gpio.h" // 重复
// #include "osal_debug.h" // 重复
// #include "cmsis_os2.h" // 重复
// #include "app_init.h" // 重复
// #include "cmsis_os2.h" // 重复
// #include "app_init.h" // 重复
// #include <std_def.h> // 重复
// #include "soc_osal.h" // 重复
// #include "stdlib.h" // 重复
// #include "string.h" // 重复
// #include "unistd.h" // 重复
// #include "td_base.h" // 重复
// #include "td_type.h" // 重复
// #include "MQTTClientPersistence.h" // 重复
// #include "osal_debug.h" // 重复
// #include "MQTTClient.h" // 重复
// #include "los_memory.h" // 重复
// #include "los_task.h" // 重复
// #include "common_def.h" // 重复
// #include "soc_osal.h" // 重复
// #include "timer.h" // 重复
// #include "osal_debug.h" // 重复
// #include "cmsis_os2.h" // 重复
// #include "app_init.h" // 重复
// #include "tcxo.h" // 重复
// #include "chip_core_irq.h" // 重复
// #include "mqtt_client.h" // 重复
#define TIMER_TASK_STACK_SIZE       0x1000
#define TIMER_TASK_PRIO             (osPriority_t)(15)
#define TIMER_TIMERS_NUM            4
#define TIMER_INDEX                 1
#define TIMER_PRIO                  1
#define TIMER_DELAY_INT             5
#define TIMER1_DELAY_1000US         1000
#define TIMER2_DELAY_2000US         2000
#define TIMER3_DELAY_3000US         3000
#define TIMER4_DELAY_4000US         4000
#define TIMER_MS_2_US               1000
int servo1=0;
int servo2=0;
int servo3=0;
//int i=0;
int ctrl_servo=0;
char Messge_Recieved[10];
char *Messge_Recieved2="";
int th_exe=0;
MedicationInfo *Info_Mess;
char* global_medicationName;
int global_periodUnit; // 1 for day, 7 for week
int global_periodValue1;
int global_periodValue2;
char *global_medicationName1=NULL;
char *global_medicationName2=NULL;
char *global_medicationName3=NULL;
int global_periodUnit_1=0; // 1 for day, 7 for week
int global_periodValue1_1=0;
int global_periodValue2_1=0;
int global_periodUnit_2=0; // 1 for day, 7 for week
int global_periodValue1_2=0;
int global_periodValue2_2=0;
int global_periodUnit_3=0; // 1 for day, 7 for week
int global_periodValue1_3=0;
int global_periodValue2_3=0;
char *time1=NULL;
char *time2=NULL;
char *time3=NULL;
char *time_box=NULL;
typedef struct timer_info {
    uint32_t start_time;
    uint32_t end_time;
    uint64_t delay_time;
} timer_info_t;



/* Timed task callback function list. */

static MQTTClient client;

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

void copy_info_to_globals(void) {
    if (Info_Mess == NULL) {
        osal_printk("Error: Info_Mess is NULL, cannot copy to globals.\n");
        return;
    }

    // 1. 复制 medicationName (深拷贝)
    // 首先释放 global_medicationName 可能存在的旧内存
    if (global_medicationName != NULL) {
        osal_vfree(global_medicationName);
        global_medicationName = NULL;
    }

    if (Info_Mess->medicationName != NULL) {
        size_t len = strlen(Info_Mess->medicationName);
        global_medicationName = (char*)osal_vmalloc(len + 1);
        if (global_medicationName == NULL) {
            osal_printk("Error: Failed to allocate memory for global_medicationName.\n");
            // 处理错误，可能需要返回或采取其他措施
            return;
        }
        strcpy(global_medicationName, Info_Mess->medicationName);
        osal_printk("Copied medicationName: %s\n", global_medicationName);
    } else {
        osal_printk("Info_Mess->medicationName is NULL, global_medicationName remains NULL.\n");
    }

    // 2. 复制 int 类型变量 (直接赋值)
    global_periodUnit = Info_Mess->periodUnit;
    global_periodValue1 = Info_Mess->periodValue1;
    global_periodValue2 = Info_Mess->periodValue2;

    osal_printk("Copied periodUnit: %d\n", global_periodUnit);
    osal_printk("Copied periodValue1: %d\n", global_periodValue1);
    osal_printk("Copied periodValue2: %d\n", global_periodValue2);
}

void publish(MQTTClient client, char *topic, char *payload) 
{
    MQTTClient_message message = MQTTClient_message_initializer;//发布的消息
    message.payload = payload;
    message.payloadlen = strlen(payload);
    message.qos = QOS;
    message.retained = 0;
    MQTTClient_deliveryToken token;
    MQTTClient_publishMessage5(client, topic, &message, &token);
    MQTTClient_waitForCompletion(client, token, TIMEOUT);
    printf("Send `%s` to topic `%s` \n", payload, topic);
}

// Define the on_message callback function to print the content of the messages received by the subscribed topic
static int on_message(void *context, char *topicName, int topicLen, MQTTClient_message *message) 
{
    UNUSED(context);
    UNUSED(topicLen);
    char *payload = message->payload;//接收的消息
    printf("Received `%s` from `%s` topic \n", payload, topicName);
if (strcmp(topicName, "testM2M/SET_SERVO") == 0)
{
    strncpy(Messge_Recieved,payload,10);
   osal_printk("get message %s\n",payload);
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
        publish(client,"testM2M/cnm","123456789");//发布内容
        (void)osDelay(100);
    }
    MQTTResponse_free(ret);
}
int parseMedicationJson(const char* message, MedicationInfo* info) {
    if (message == NULL || info == NULL) {
        return -1; // 无效参数
    }
    info->medicationName = NULL;
    info->periodUnit = 0;
    info->periodValue1 = 0;
    info->periodValue2 = 0;
    info->takeDate = 0;

    const char* ptr = message;
    const char* start;
    const char* end;

    // 查找 medicationName
    start = strstr(ptr, "\"medicationName\":\"");
    if (start) {
        start += strlen("\"medicationName\":\"");
        end = strchr(start, '\"');
        if (end) {
            size_t len = end - start;
            info->medicationName = (char*)malloc(len + 1);
            if (info->medicationName == NULL) return -1; // 内存分配失败
            strncpy(info->medicationName, start, len);
            info->medicationName[len] = '\0';
        }
    }

    // 查找 periodUnit
    start = strstr(ptr, "\"periodUnit\":\"");
    if (start) {
        start += strlen("\"periodUnit\":\"");
        end = strchr(start, '\"');
        if (end) {
            char unitStr[10]; // 足够存储 "week" 或 "day"
            size_t len = end - start;
            if (len < sizeof(unitStr)) {
                strncpy(unitStr, start, len);
                unitStr[len] = '\0';
                if (strcmp(unitStr, "week") == 0) {
                    info->periodUnit = 7;
                } else if (strcmp(unitStr, "day") == 0) {
                    info->periodUnit = 1;
                }
            }
        }
    }

    // 查找 periodValue1
    start = strstr(ptr, "\"periodValue1\":");
    if (start) {
        start += strlen("\"periodValue1\":");
        info->periodValue1 = atoi(start); // atoi 会自动停止解析非数字字符
    }

    // 查找 periodValue2
    start = strstr(ptr, "\"periodValue2\":");
    if (start) {
        start += strlen("\"periodValue2\":");
        info->periodValue2 = atoi(start);
    }

    // 查找 takeDate
    start = strstr(ptr, "\"takeDate\":\"");
    if (start) {
        start += strlen("\"takeDate\":\"");
        end = strchr(start, '\"');
        if (end) {
            char dateStr[11]; // 2025-06-03\0
            size_t len = end - start;
            if (len == 10) { // 确保是 YYYY-MM-DD 格式
                strncpy(dateStr, start, len);
                dateStr[len] = '\0';

                // 将 YYYY-MM-DD 转换为 YYYYMMDD
                char year[5];
                char month[3];
                char day[3];

                strncpy(year, dateStr, 4);
                year[4] = '\0';
                strncpy(month, dateStr + 5, 2);
                month[2] = '\0';
                strncpy(day, dateStr + 8, 2);
                day[2] = '\0';

                info->takeDate = atoi(year) * 10000 + atoi(month) * 100 + atoi(day);
            }
        }
    }
    
    strncpy(global_medicationName,Info_Mess->medicationName,100);
    global_periodUnit=Info_Mess->periodUnit;
    global_periodValue1=Info_Mess->periodValue1;
    global_periodValue2=Info_Mess->periodValue2;
    return 0; // 成功
}
void get_time(void)
{
       for (int i = 0; i < 5; i++) {
        publish(client,"testM2M/BOX_GET_TIME","BOX_GET_TIME");//发布内容
        (void)osDelay(100);
    }
}
void set_box_time(void)
{
   if(global_medicationName1==NULL)
   {
     strncpy(global_medicationName1,global_medicationName,100);
     global_periodUnit_1=global_periodUnit;
     global_periodValue2_1=global_periodValue2;
     global_periodValue1_1=global_periodValue1;
     get_time();
     osal_msleep(2000);
     strncpy(time1,time_box,100);
     servo1=1;
     th_exe=1;
   }
   else{
    if(global_medicationName2==NULL){
    strncpy(global_medicationName2,global_medicationName,100);
     global_periodUnit_2=global_periodUnit;
     global_periodValue2_2=global_periodValue2;
     global_periodValue1_2=global_periodValue1;
          get_time();
     osal_msleep(2000);
     strncpy(time1,time_box,100);
     servo2=1;
     th_exe=2;
     }
     else{
         if(global_medicationName3==NULL)
         {
                strncpy(global_medicationName3,global_medicationName,100);
     global_periodUnit_3=global_periodUnit;
     global_periodValue2_3=global_periodValue2;
     global_periodValue1_3=global_periodValue1;
          get_time();
     osal_msleep(2000);
     strncpy(time2,time_box,100);
     servo3=1;
     th_exe=3;
     }
         
         else{
                strncpy(global_medicationName1,global_medicationName,100);
     global_periodUnit_1=global_periodUnit;
     global_periodValue2_1=global_periodValue2;
     global_periodValue1_1=global_periodValue1;
          get_time();
     osal_msleep(2000);
     strncpy(time3,time_box,100);
              servo1=1;
         }
     }
     }
    }
void get_time_ (void)
{
  publish(client,"testM2M/GET_SERVO","GET_SERVO");
}
//#include "timer_demo.h"