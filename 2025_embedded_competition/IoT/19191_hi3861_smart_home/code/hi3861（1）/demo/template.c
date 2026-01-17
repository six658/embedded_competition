#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "ohos_init.h"
#include "cmsis_os2.h"

#include "bsp_led.h"
#include "bsp_dht11.h"
#include "bsp_wifi.h"
#include "bsp_mqtt.h"
#include "bsp_dc_motor.h"
#include "bsp_relay.h"
#include "bsp_beep.h"
#include "bsp_sg90.h"
#include "bsp_adc.h"
#include "bsp_oled.h"
#include "bsp_key.h"

#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "lwip/api_shell.h"

#include "cJSON.h"

#define WIFI_SSID "ZZ"
#define WIFI_PAWD "98765432"

#define DEVICE_ID "685ca2a1d582f200183528ae_hi3861_led"
#define MQTT_CLIENT_ID "685ca2a1d582f200183528ae_hi3861_led_0_0_2025062602"
#define MQTT_USER_NAME "685ca2a1d582f200183528ae_hi3861_led"
#define MQTT_PASS_WORD "4e648f33aa4a4e36a1a02380dc92c78f1ba2733fa5918d5c549a34fab913941f"
#define SERVER_IP_ADDR "117.78.5.125"
#define SERVER_IP_PORT 1883

#define MQTT_TOPIC_SUB_COMMANDS "$oc/devices/%s/sys/commands/#"
#define MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices/%s/sys/commands/response/request_id=%s"
#define MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices/%s/sys/commands/response/request_id=%s"
#define MQTT_TOPIC_PUB_PROPERTIES "$oc/devices/%s/sys/properties/report"
#define MALLOC_MQTT_TOPIC_PUB_PROPERTIES "$oc/devices/%s/sys/properties/report"

#define TASK_STACK_SIZE (1024 * 10)
#define MsgQueueObjectNumber 16
#define MQTT_SEND_TASK_TIME 3
#define MQTT_RECV_TASK_TIME 1
#define TASK_INIT_TIME 2
#define DISPLAY_BUFF_MAX 64
#define MQTT_DATA_MAX 256

// 传感器数据结构体
typedef struct message_sensorData {
    uint8_t led;
    uint8_t fengs;
    uint8_t duoji;
    uint8_t relay;
    uint8_t beep;
    float temperature;
    float humidity;
    int light;
} msg_sensorData_t;

msg_sensorData_t sensorData = {0};
osThreadId_t mqtt_send_task_id;
osThreadId_t mqtt_recv_task_id;

char publish_topic[MQTT_DATA_MAX] = {0};
char mqtt_data[MQTT_DATA_MAX] = {0};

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

    cJSON_AddStringToObject(properties, "led", sensorData.led ? "ON" : "OFF");
    cJSON_AddStringToObject(properties, "fengs", sensorData.fengs ? "ON" : "OFF");
    cJSON_AddStringToObject(properties, "duoji", sensorData.duoji ? "ON" : "OFF");
    cJSON_AddStringToObject(properties, "relay", sensorData.relay ? "ON" : "OFF");
    usleep(1000); 
    cJSON_AddStringToObject(properties, "beep", sensorData.beep ? "ON" : "OFF");
    cJSON_AddNumberToObject(properties, "temperature", (int)sensorData.temperature);
    cJSON_AddNumberToObject(properties, "humidity", (int)sensorData.humidity);
    cJSON_AddNumberToObject(properties, "light", (int)sensorData.light);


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

    return -1;
}

// 解析JSON数据
int Parsing_json_data(const char *payload) {
    cJSON *root = cJSON_Parse(payload);
    if (root == NULL) {
        return 1;
    }

    cJSON *command_name = cJSON_GetObjectItem(root, "command_name");
    cJSON *paras = cJSON_GetObjectItem(root, "paras");

    int ret_code = 1;
    if (command_name != NULL) {
        if (!strcmp(command_name->valuestring, "led")) {
            ret_code = get_jsonData_value(paras, &sensorData.led);
        } else if (!strcmp(command_name->valuestring, "fengs")) {
            ret_code = get_jsonData_value(paras, &sensorData.fengs);
        } else if (!strcmp(command_name->valuestring, "duoji")) {
            ret_code = get_jsonData_value(paras, &sensorData.duoji);
        } else if (!strcmp(command_name->valuestring, "relay")) {
            ret_code = get_jsonData_value(paras, &sensorData.relay);
        } else if (!strcmp(command_name->valuestring, "beep")) {
            ret_code = get_jsonData_value(paras, &sensorData.beep);
        }
    }

    cJSON_Delete(root);

    (sensorData.led == 1) ? LED(1) : LED(0);
    (sensorData.fengs == 1) ? DC_MOTOR(1) : DC_MOTOR(0);
    (sensorData.duoji == 1) ? set_sg90_angle(90) : set_sg90_angle(0);
    (sensorData.relay == 1) ? RELAY(1) : RELAY(0);
    (sensorData.beep == 1) ? BEEP(1) : BEEP(0);
    return ret_code;
}

// MQTT 发布消息任务
void mqtt_send_task(void) {
    uint8_t temp , humi ;
    char temp_str[16] = {0};
    char humi_str[16] = {0};
    char light_str[16] = {0};
    while (1) {
        dht11_read_data(&temp,&humi);
		printf("温度=%d°C  湿度=%d%%RH\r\n",temp,humi);
        sensorData.temperature = temp;
        sensorData.humidity = humi;
        sensorData.light=get_adc5_value();
        
        sprintf(temp_str, "Temp: %d C", (int)sensorData.temperature);
        sprintf(humi_str, "Humi: %d %%", (int)sensorData.humidity);
        sprintf(light_str, "Light: %d", sensorData.light);

        oled_showstring(0, 0, (const uint8_t *)temp_str, 16);
        oled_showstring(0, 16, (const uint8_t *)humi_str, 16);
        oled_showstring(0, 32, (const uint8_t *)light_str, 16);
        oled_refresh_gram();
        
        usleep(10*1000);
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

    printf("topic: %s\r\n", topic);
    printf("payload: %s\r\n", payload);

    char request_id[50] = {0};
    int ret_code = 1;
    if (strcpy_s(request_id, sizeof(request_id),
                 topic + strlen(DEVICE_ID) + strlen("$oc/devices//sys/commands/request_id=")) == 0) {
        printf("request_id: %s\r\n", request_id);

        ret_code = Parsing_json_data(payload);
        send_cloud_request_code(request_id, ret_code);
    }

    return 0;
}

// MQTT 接收消息任务
void mqtt_recv_task(void) {
    while (1) {
        MQTTClient_sub();
        sleep(MQTT_RECV_TASK_TIME);
    }
}

// 硬件初始化
void hardware_init(void) {
    led_init();
    dht11_init();
    adc5_init();
    relay_init();
    RELAY(1);
    beep_init();

    sg90_init();
    dc_motor_init();
    oled_init();
    key_init(); // 添加按键初始化
    // 初始化OLED显示
    oled_clear();
    oled_showstring(0, 0, (const uint8_t *)"Temp: -- C", 16);
    oled_showstring(0, 16, (const uint8_t *)"Humi: -- %", 16);
    oled_showstring(0, 32, (const uint8_t *)"Light: -- ", 16);
    oled_refresh_gram();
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

osThreadId_t KEY_Task_ID; 

void KEY_Task(void)
{
    uint8_t key=0;

    while (1) 
    {
        key=key_scan(0);
        if(key==KEY1_PRESS){DC_MOTOR(1);sensorData.fengs=1;}
        if(key==KEY2_PRESS){DC_MOTOR(0);sensorData.fengs=0;}

        usleep(10*1000);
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