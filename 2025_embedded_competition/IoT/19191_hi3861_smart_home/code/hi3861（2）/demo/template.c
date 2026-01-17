#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "bsp_wifi.h"
#include "bsp_mqtt.h"
#include "bsp_kongt.h"
#include "bsp_shuih.h"
#include "bsp_key.h"
#include "bsp_ledd.h"
#include "bsp_leddd.h"

#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "lwip/api_shell.h"

#include "cJSON.h"

// 常量和配置信息
#define WIFI_SSID "ZZ"
#define WIFI_PAWD "98765432"

#define DEVICE_ID "685ca2a1d582f200183528ae_ledd"
#define MQTT_CLIENT_ID "685ca2a1d582f200183528ae_ledd_0_0_2025070111"
#define MQTT_USER_NAME "685ca2a1d582f200183528ae_ledd"
#define MQTT_PASS_WORD "339b55eacf0915d051b1d83022e743e644ddab8af5822cfadd211c1ba8b7dca3"
#define SERVER_IP_ADDR "117.78.5.125"
#define SERVER_IP_PORT 1883

#define MQTT_TOPIC_SUB_COMMANDS "$oc/devices/%s/sys/commands/#"
#define MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices/%s/sys/commands/response/request_id=%s"
#define MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices/%s/sys/commands/response/request_id="
#define MQTT_TOPIC_PUB_PROPERTIES "$oc/devices/%s/sys/properties/report"
#define MALLOC_MQTT_TOPIC_PUB_PROPERTIES "$oc/devices//sys/properties/report"

#define TASK_STACK_SIZE (1024 * 10)
#define MsgQueueObjectNumber 16
#define MQTT_SEND_TASK_TIME 3
#define MQTT_RECV_TASK_TIME 1
#define TASK_INIT_TIME 2
#define DISPLAY_BUFF_MAX 64
#define MQTT_DATA_MAX 256

typedef struct message_sensorData {
    uint8_t shuih;
    uint8_t kongt;
    uint8_t ledd; 
    uint8_t leddd; 
} msg_sensorData_t;

msg_sensorData_t sensorData = {0};
osThreadId_t mqtt_send_task_id;
osThreadId_t mqtt_recv_task_id;

char publish_topic[MQTT_DATA_MAX] = {0};
char mqtt_data[MQTT_DATA_MAX] = {0};
const char* get_ledd_state_str(uint8_t state) {
    static const char* const state_strings[] = {
        "0", "1", "2", "3"
    };
    
    return (state < 4) ? state_strings[state] : state_strings[3];
}

const char* get_leddd_state_str(uint8_t state) {
    static const char* const state_strings[] = {
        "0", "1", "2", "3"
    };
    
    return (state < 4) ? state_strings[state] : state_strings[3];
}
// 组JSON数据
int Packaged_json_data(void) {
    cJSON *root = cJSON_CreateObject();
    if (root == NULL) {
        return -1;
    }

    cJSON *services = cJSON_CreateArray();
    cJSON_AddItemToObject(root, "services", services);

    cJSON *array = cJSON_CreateObject();
    cJSON_AddStringToObject(array, "service_id", "attribute");

    cJSON *properties = cJSON_CreateObject();
    cJSON_AddItemToObject(array, "properties", properties);

    cJSON_AddStringToObject(properties, "kongt", sensorData.kongt ? "ON" : "OFF");
    cJSON_AddStringToObject(properties, "fengs", sensorData.shuih ? "ON" : "OFF");
    cJSON_AddStringToObject(properties, "ledd", get_ledd_state_str(sensorData.ledd));
    cJSON_AddStringToObject(properties, "leddd", get_leddd_state_str(sensorData.leddd));
    usleep(1000); 
    
    cJSON_AddItemToArray(services, array);

    char *str_print = cJSON_PrintUnformatted(root);
    if (str_print == NULL) {
        cJSON_Delete(root);
        return -1;
    }

    int ret = strcpy_s(mqtt_data, strlen(str_print) + 1, str_print);
    cJSON_free(str_print);
    cJSON_Delete(root);

    return ret == 0 ? 0 : -1;
}

// 获取JSON数据中的值
int get_jsonData_value(const cJSON *object, uint8_t *value) {
    cJSON *json_value = cJSON_GetObjectItem(object, "value");
    if (json_value == NULL) {
        return -1;
    }

    if (!strcmp(json_value->valuestring, "ON")) {
        *value = 1;
        return 0;
    } else if (!strcmp(json_value->valuestring, "OFF")) {
        *value = 0;
        return 0;
    }

     if (!strcmp(json_value->valuestring, "0")) {
            *value = 0;
            return 0;  
        } else if (!strcmp(json_value->valuestring, "1")) {
            *value = 1;
            return 0;
        } else if (!strcmp(json_value->valuestring, "2")) {
            *value = 2;
            return 0;
        } else if (!strcmp(json_value->valuestring, "3")) {
            *value = 3;
            return 0;
        }
    json_value = NULL; 
    return -1;
}

// 解析JSON数据
int Parsing_json_data(const char *payload) {
    if (payload == NULL || strlen(payload) == 0) {
        return 1;
    }

    cJSON *root = cJSON_Parse(payload);
    if (root == NULL) {
        return 1;
    }

    cJSON *command_name = cJSON_GetObjectItemCaseSensitive(root, "command_name");
    cJSON *paras = cJSON_GetObjectItemCaseSensitive(root, "paras");

    int ret_code = 1;
    if (command_name != NULL && command_name->type == cJSON_String && paras != NULL) {
        const char *cmd = command_name->valuestring;
        
        if (!strcmp(cmd, "shuih")) {
            ret_code = get_jsonData_value(paras, &sensorData.shuih);
        } else if (!strcmp(cmd, "kongt")) {
            ret_code = get_jsonData_value(paras, &sensorData.kongt);
        } else if (!strcmp(cmd, "ledd")) {
            if (cJSON_IsObject(paras)) {
                cJSON *value = cJSON_GetObjectItemCaseSensitive(paras, "value");
                if (value != NULL) {
                    if (cJSON_IsNumber(value)) {
                        int val = value->valueint;
                        if (val >= 0 && val <= 3) {
                            sensorData.ledd = val;
                            ret_code = 0;
                        }
                    } else if (cJSON_IsString(value)) {
                      
                        int val = atoi(value->valuestring);
                        if (val >= 0 && val <= 3) {
                            sensorData.ledd = val;
                            ret_code = 0;
                        }
                    }
                }
            }
        } else if (!strcmp(cmd, "leddd")) {
            if (cJSON_IsObject(paras)) {
                cJSON *value = cJSON_GetObjectItemCaseSensitive(paras, "value");
                if (value != NULL && cJSON_IsNumber(value)) {
                    int val = value->valueint;
                    if (val >= 0 && val <= 3) {
                        sensorData.leddd = val;
                        ret_code = 0;
                    }
                }
            }
            
        }
    }

    cJSON_Delete(root);

    (sensorData.shuih == 1) ? SHUIH(1) : SHUIH(0);
    (sensorData.kongt == 1) ? KONGT(1) : KONGT(0);
    if(sensorData.ledd == 0){
        SET_WARM(1);
        SET_WHITE(1);
    }else if(sensorData.ledd == 1){
        SET_WARM(1);
        SET_WHITE(0);
    }else if(sensorData.ledd == 2){
        SET_WARM(0);
        SET_WHITE(1);
    }else if(sensorData.ledd == 3){
        SET_WARM(0);
        SET_WHITE(0);
    }
    if(sensorData.leddd == 0){
        SET_WAR(1);
        SET_WHIT(1);
    }else if(sensorData.leddd == 1){
        SET_WAR(1);
        SET_WHIT(0);
    }else if(sensorData.leddd == 2){
        SET_WAR(0);
        SET_WHIT(1);
    }else if(sensorData.leddd == 3){
        SET_WAR(0);
        SET_WHIT(0);
    }
    return ret_code;
}

// MQTT 发布消息任务
void mqtt_send_task(void) {
    
    while (1) {
        
        usleep(10*1000); 
        sleep(MQTT_SEND_TASK_TIME); 
        memset(publish_topic, 0, MQTT_DATA_MAX);
        if (sprintf_s(publish_topic, MQTT_DATA_MAX, MQTT_TOPIC_PUB_PROPERTIES, DEVICE_ID) > 0) {
            if (Packaged_json_data() == 0) {
                MQTTClient_pub(publish_topic, mqtt_data, strlen(mqtt_data));
            }
    }
        usleep(10 * 1000);
        sleep(MQTT_SEND_TASK_TIME);
    }
}

// 向云端发送返回值
void send_cloud_request_code(const char *request_id, int ret_code) {
    size_t request_len = strlen(request_id);
    char *request_topic = (char *)malloc(strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + strlen(DEVICE_ID) + request_len + 1);
    if (request_topic == NULL) {
        return;
    }

    memset(request_topic, 0, strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + strlen(DEVICE_ID) + request_len + 1);
    if (sprintf_s(request_topic, strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + strlen(DEVICE_ID) + request_len + 1,
                  MQTT_TOPIC_PUB_COMMANDS_REQ, DEVICE_ID, request_id) > 0) {
        const char *response;
        if (ret_code == 0) {
            response = "{\"result_code\":0}";
        } else if (ret_code == 1) {
            response = "{\"result_code\":1}";
        } else {
            response = "{\"result_code\":-1}";
        }
        MQTTClient_pub(request_topic, response, strlen(response));
    }

    free(request_topic);
}

// MQTT接收数据的回调函数
int8_t mqttClient_sub_callback(char *topic, char *payload) {
    if (topic == NULL || payload == NULL) {
        return -1;
    }

    size_t topic_len = strlen(topic);
    size_t min_expected_len = strlen(DEVICE_ID) + strlen("$oc/devices/%s/sys/commands/request_id=");
    if (topic_len <= min_expected_len) {
        printf("Invalid topic length\r\n");
        return -1;
    }

  
    printf("topic: %.64s\r\n", topic);
    printf("payload: %.128s\r\n", payload);

    char request_id[50] = {0};
    int ret_code = 1;
    
    const char *request_id_start = topic + min_expected_len;
    size_t request_id_len = topic_len - min_expected_len;
    
    if (request_id_len < sizeof(request_id)) {
        if (strncpy_s(request_id, sizeof(request_id), request_id_start, request_id_len) == 0) {
            printf("request_id: %s\r\n", request_id);
 
            if (strlen(payload) < 512) { 
                
                ret_code = Parsing_json_data(payload);
                send_cloud_request_code(request_id, ret_code);
            } else {
                printf("payload too long\r\n");
            }
        }
    } else {
        printf("request_id too long\r\n");
    }

    return 0;
}

// MQTT 接收消息任务
void mqtt_recv_task(void) {
    while (1) {
        int result = MQTTClient_sub();
        if (result != WIFI_SUCCESS) {
            printf("MQTT subscription error: %d\r\n", result);
            sleep(5); 
            continue;
        }
        sleep(MQTT_RECV_TASK_TIME);
    }
}

// 硬件初始化
void hardware_init(void) {
    shuih_init();
    kongt_init();
    ledd_init();
    SET_WARM(1);
    SET_WHITE(1);
    leddd_init();
    SET_WAR(1);
    SET_WHIT(1);
    key_init(); 
    
    p_MQTTClient_sub_callback = &mqttClient_sub_callback;

    if (WiFi_connectHotspots(WIFI_SSID, WIFI_PAWD) != WIFI_SUCCESS) {
        printf("[error] connectWiFiHotspots\r\n");
    }
    sleep(TASK_INIT_TIME);

    if (MQTTClient_connectServer(SERVER_IP_ADDR, SERVER_IP_PORT) != WIFI_SUCCESS) {
        printf("[error] mqttClient_connectServer\r\n");
    }
    sleep(TASK_INIT_TIME);

    if (MQTTClient_init(MQTT_CLIENT_ID, MQTT_USER_NAME, MQTT_PASS_WORD) != WIFI_SUCCESS) {
        printf("[error] mqttClient_init\r\n");
    }
    sleep(TASK_INIT_TIME);

    if (MQTTClient_subscribe(MQTT_TOPIC_SUB_COMMANDS) != WIFI_SUCCESS) {
        printf("[error] mqttClient_subscribe\r\n");
    }
    sleep(TASK_INIT_TIME);
}
//按键控制任务
osThreadId_t KEY_Task_ID; 

void KEY_Task(void)
{
    uint8_t key=0;

    while (1) 
    {
         key=key_scan(0);
        if(key==KEY1_PRESS){
            sensorData.kongt = !sensorData.kongt; 
            KONGT(sensorData.kongt);
            while (key_scan(0) == KEY1_PRESS); 
        }
        else if(key==KEY2_PRESS){
            sensorData.shuih = !sensorData.shuih; 
            SHUIH(sensorData.shuih);
            while (key_scan(0) == KEY2_PRESS); 
        }

        usleep(20*1000);

    }

}
//按键控制任务创建
void key_task_create(void)
{
    osThreadAttr_t taskOptions;
    taskOptions.name = "keyTask";            // 任务的名字
    taskOptions.attr_bits = 0;               // 属性位
    taskOptions.cb_mem = NULL;               // 堆空间地址
    taskOptions.cb_size = 0;                 // 堆空间大小
    taskOptions.stack_mem = NULL;            // 栈空间地址
    taskOptions.stack_size = 1024;           // 栈空间大小 单位:字节
    taskOptions.priority = osPriorityNormal; // 任务的优先级

    KEY_Task_ID = osThreadNew((osThreadFunc_t)KEY_Task, NULL, &taskOptions); 
    if (KEY_Task_ID != NULL)
    {
        printf("ID = %d, Task Create OK!\n", KEY_Task_ID);
    }
}
// 任务创建
void wifi_iotda_task_create(void) {
    osThreadAttr_t taskOptions = {
        .name = "mqtt_send_task",
        .attr_bits = 0,
        .cb_mem = NULL,
        .cb_size = 0,
        .stack_mem = NULL,
        .stack_size = TASK_STACK_SIZE,
        .priority = osPriorityNormal
    };

    mqtt_send_task_id = osThreadNew((osThreadFunc_t)mqtt_send_task, NULL, &taskOptions);
    if (mqtt_send_task_id != NULL) {
        printf("ID = %d, mqtt_send_task_id Create OK!\n", mqtt_send_task_id);
    }

    taskOptions.name = "mqtt_recv_task";
    mqtt_recv_task_id = osThreadNew((osThreadFunc_t)mqtt_recv_task, NULL, &taskOptions);
    if (mqtt_recv_task_id != NULL) {
        printf("ID = %d, Create mqtt_recv_task_id is OK!\r\n", mqtt_recv_task_id);
    }
}

// 初始化并创建任务
static void template_demo(void) {
    printf("普中-Hi3861开发板--WIFI 华为IoTDA设备接入实验\r\n");
    hardware_init();
    wifi_iotda_task_create();
    key_task_create();
    
}

SYS_RUN(template_demo);