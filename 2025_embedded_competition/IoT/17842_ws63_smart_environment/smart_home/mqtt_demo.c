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
#include "watchdog.h"

#include "adc.h"
#include "adc_porting.h"
#include "tcxo.h"

#include "wifi/wifi_connect.h"
#include "environment/ssd1306.h"
#include "environment/ssd1306_fonts.h"
#include "cjson/cjson_demo.h"
#include "environment/aht20_test.h"
#include "environment/aht20.h"
#include "beep/pwm_demo.h"
#include "body_infrared/body_infrared.h"
#include "NFC/FM11NC08I.h"
#include "blue/ble_gatt_server.h"
#include "mqtt_demo.h"
#include "math.h"

/*
APP_MODE_TEMARETURE:安装OLED模块和温湿度烟雾模块
APP_MODE_BODY_INFRARED: 安装NFC模块和人体红外模块
*/
enum APP_MODE{APP_MODE_TEMPERATURE, APP_MODE_BODY_INFRARED};
int  app_mode_value = APP_MODE_TEMPERATURE;

//#define ADDRESS       "tcp://iot-06z00g9epaf0zta.mqtt.iothub.aliyuncs.com"
#define ADDRESS       "tcp://30b34b07e5.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define CLIENTID1     "6852d306d582f2001832ac95_yxb20041214_0_0_2025061814"
#define CLIENTID2     "6829504884adf27cda59da86_yxb20041214_0_0_2025061806111"


#define QOS         1                   //QOS等级

#define CONFIG_WIFI_SSID            "HangHang"                              // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD             "00000000"                        // 要连接的WiFi 热点密码
#define MQTT_STA_TASK_PRIO 22
#define MQTT_STA_TASK_STACK_SIZE 0x2000
#define TIMEOUT     10000L
#define MSG_QUEUE_SIZE 32

static unsigned long g_msg_queue;
volatile char g_subEnd = 0;
volatile MQTTClient_deliveryToken deliveredtoken;

#define username1    "6852d306d582f2001832ac95_yxb20041214" //deviceId or nodeId
#define password1    "eb1ff99300e08e8b03eb8d29f32f57ba2eaacb0147ce1e49bb5167062ef65dd7"
#define devicename1  "yxb20041214" //不同的设备名要记得修改
#define username2    "6829504884adf27cda59da86_yxb20041214111" //deviceId or nodeId
#define password2    "0c0f5d515ba6962fe749ce4843909602e0923ac03fa746178f377ac5805d5e9e111"
#define devicename2  "yxb20041214111" //不同的设备名要记得修改
#define ProductKey   "6852d306d582f2001832ac95"

const char *username[2]={username1,username2};
const char *password[2]={password1,password2};
const char *devicename[2]={devicename1,devicename2};
const char *clientid[2]={CLIENTID1,CLIENTID2};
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
    printf( "mqtt_message_arrive() success, the topic is %s, the payload is %s \n", topicName, message->payload);
    receive_msg->msg_type = en_msg_pars;
    receive_msg->recive_payload = message->payload;
    uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, receive_msg, sizeof(MQTT_MSG), OSAL_WAIT_FOREVER);
    if (ret != 0) {
        printf("ret = %#x\r\n", ret);
        osal_kfree(receive_msg);
        return -1;
    }
    osal_kfree(receive_msg);//这里需不需要释放呢？
    return 1;
}

void connlost(void *context, char *cause)
{
    unused(context);
    printf("mqtt_connection_lost() error, cause: %s\n", cause);
}

int mqtt_subscribe(const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, QOS);
	return 0;
}

int mqtt_unsubscribe(const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_unsubscribe(client, topic);
	return 0;
}

int mqtt_publish(const char *topic, MQTT_MSG *report_msg) {
  
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;
    char *msg=NULL;
    if(app_mode_value == APP_MODE_TEMPERATURE)
    {
        int params_num=2;
        char *params_name[2]={"Temperature","Humidity"};
        char* params_value[2]={report_msg->temp,report_msg->humi};
        msg = makeJson("yxb20041214",params_num, params_name, params_value);
        pubmsg.payload = msg; 
        pubmsg.payloadlen = (int)strlen(msg); 
        pubmsg.qos = QOS; 
        pubmsg.retained = 0; 
    }
    else if(app_mode_value == APP_MODE_BODY_INFRARED)
    {
        int params_num=1;
        char *params_name[1]={"current_temperature"};//修改成
        char* params_value[1]={report_msg->body_infrared_state};
        msg = makeJson("AirConditioner",params_num, params_name, params_value);
        //msg = "hello";
        pubmsg.payload = msg; 
        pubmsg.payloadlen = (int)strlen(msg); 
        pubmsg.qos = QOS; 
        pubmsg.retained = 0; 

    }
   
    rc = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish failed\r\n");
    }
    printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);
    msg = NULL;
	return rc;
}

int mqtt_connect(void)
{
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    int rc;
    printf("start mqtt sync subscribe...\r\n"); 
    MQTTClient_init();
    MQTTClient_create(&client, ADDRESS, clientid[app_mode_value], MQTTCLIENT_PERSISTENCE_NONE, NULL);
    conn_opts.keepAliveInterval = 120;
    conn_opts.cleansession = 1;
    if (username[app_mode_value] != NULL) { 
        conn_opts.username = username[app_mode_value]; 
        conn_opts.password = password[app_mode_value]; 
    }
    MQTTClient_setCallbacks(client, NULL, connlost, msgarrvd, delivered);
    if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
        printf("Failed to connect, return code %d\n", rc);
        return -1; 
    }
    printf("connect success\r\n");
    return rc;
}

int mqtt_task(void)
{
    MQTT_MSG *report_msg = osal_kmalloc(sizeof(MQTT_MSG), 0);
    int ret = 0;
    uint32_t resize = sizeof(MQTT_MSG);
   
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    ret = mqtt_connect();
    if (ret != 0) {
		printf("connect failed, result %d\n", ret);
	}
    
    osal_msleep(1000); // 等待连接成功
    //"/sys/k0kbcDawfwf/Hi3861_temperature/thing/service/property/set" //订阅消息主题
    char *subscribe_topic = combine_strings(5, "/sys/", ProductKey, "/",devicename[app_mode_value],"/thing/service/property/set");
	ret = mqtt_subscribe(subscribe_topic);
    if (ret < 0) {
		printf("subscribe topic error, result %d\n", ret);
	}
    ///sys/{productKey}/{deviceName}/thing/event/property/post
    //$oc/devices/{device_id}/sys/properties/report 发布消息主题
    char *publish_topic = combine_strings(3, "$oc/devices/", devicename[app_mode_value], "/sys/properties/report");
    while (1) {
        ret = osal_msg_queue_read_copy(g_msg_queue, report_msg, &resize, OSAL_WAIT_FOREVER);
        if (ret != 0) {
                printf("=========queue_read failed,ret = %#x==============\r\n", ret);
                break;
        }
        
        if (report_msg!= NULL) {
            switch (report_msg->msg_type) {
            case en_msg_pars://接收到由云端发来的数据
                if(app_mode_value == APP_MODE_TEMPERATURE)
                {
                    char* control_status = parseJson(report_msg->recive_payload, PARSE_BEEP);

                    //char* beep_status = "beep_on";
                    printf("接收数据:%s\n",control_status);
                    pwm_task(control_status);
                }
                else if(app_mode_value == APP_MODE_BODY_INFRARED)
                {
                    char* NFC_status = parseJson(report_msg->recive_payload, PARSE_NFC);
                    NFC_Set(NFC_status);
                }
                break;
            case en_msg_report://上报数据
                mqtt_publish(publish_topic, report_msg);
                break;
            default:
                break;
            }  
        }
        osal_msleep(400); // 等待连接成功
    }
    osal_kfree(report_msg);
    return ret;
}


void environmentTask(void)
{
    MQTT_MSG *mqtt_msg;
    Environment_Msg aht_msg;

    mqtt_msg = osal_kmalloc(sizeof(MQTT_MSG), 0);
    // 检查内存分配
    if (mqtt_msg == NULL) {
        printf("Memory allocation failed\r\n");
    }
    aht20_init();
    pwm_init();
    while (1) {
        Aht20TestTask(&aht_msg);
        mqtt_msg->msg_type = en_msg_report;
        if ((mqtt_msg != NULL) && (aht_msg.temperature != 0) && (aht_msg.humidity != 0)) {
            sprintf(mqtt_msg->temp, "%.2f", aht_msg.temperature);
            sprintf(mqtt_msg->humi, "%.2f", aht_msg.humidity);
            //sprintf(mqtt_msg->qiti, "%.2f", aht_msg.qiti);          
            printf("=========temperature = %s, humidity= %s=========\r\n", mqtt_msg->temp, mqtt_msg->humi);
            uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, mqtt_msg, sizeof(MQTT_MSG), OSAL_WAIT_FOREVER);
            if (ret != 0) {
                printf("ret = %#x\r\n", ret);
                //break;
            }
        }
         osal_msleep(400);
    }
    osal_kfree(mqtt_msg);
}

void environment_Entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)environmentTask, 0, "EnvDemoTask", 8 * 1024);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, 24);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();

}
void body_infrared_Task(void)
{
    
    MQTT_MSG *mqtt_msg;
    mqtt_msg = osal_kmalloc(sizeof(MQTT_MSG), 0);
    // 检查内存分配
    if (mqtt_msg == NULL) {
        printf("Memory allocation failed\r\n");
    }
    led_init();
    //led_ctrl(LED_COLOR_GREEN, LED_ON);
    body_infrared_init();


    while (1) {
        int body_value=body_infrared_get_value();
        if(body_value)
        {
            //led_ctrl(LED_COLOR_RED, LED_OFF);
            led_ctrl(LED_COLOR_BLUE, LED_OFF);
            led_ctrl(LED_COLOR_GREEN, LED_ON);
        }
        else 
        {
            //led_ctrl(LED_COLOR_RED, LED_OFF);
            led_ctrl(LED_COLOR_BLUE, LED_ON);
            led_ctrl(LED_COLOR_GREEN, LED_OFF);
        }
        mqtt_msg->msg_type = en_msg_report;
        if (mqtt_msg != NULL) {
            
            sprintf(mqtt_msg->body_infrared_state, "%s", "26.8");
            printf("=======body_infrared_state= %s============\r\n", mqtt_msg->body_infrared_state);
            uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, mqtt_msg, sizeof(MQTT_MSG), OSAL_WAIT_FOREVER);
            if (ret != 0) {
                printf("======msg queue write failed,ret = %#x\r\n=======", ret);
                break;
            }
        }
        osal_msleep(1000);
    }
    osal_kfree(mqtt_msg);
}

void infrared_Entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)body_infrared_Task, 0, "BodyInfraredTask", 4 * 1024);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, 24);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();

}
static void mqtt_sample_entry(void)
{
    uint32_t ret;
    uapi_watchdog_disable();
    ret = osal_msg_queue_create("name", MSG_QUEUE_SIZE, &g_msg_queue, 0, sizeof(MQTT_MSG));
    if (ret != OSAL_SUCCESS) {
        printf("create queue failure!,error:%x\n", ret);
    }
    printf("create the queue success! queue_id = %d\n", g_msg_queue);

    #if 1
    osal_task *task_handle = NULL;
    
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)mqtt_task, 0, "MqttDemoTask", 4 * 1024);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, MQTT_STA_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
    #endif
   
    if(app_mode_value == APP_MODE_TEMPERATURE)
    {
        environment_Entry();
        ble_uuid_server_entry();//启动蓝牙线程
    }
    else if(app_mode_value == APP_MODE_BODY_INFRARED)
    {
        infrared_Entry();
        NFC_entry();//启动NFC线程
    }
   
}

/* Run the udp_client_sample_task. */
app_run(mqtt_sample_entry);