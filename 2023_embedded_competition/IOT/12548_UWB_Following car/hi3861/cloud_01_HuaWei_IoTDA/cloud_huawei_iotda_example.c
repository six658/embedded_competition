/*
 * Copyright (c) 2023 Beijing HuaQing YuanJian Education Technology Co., Ltd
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

#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <ohos_init.h>
#include "cmsis_os2.h"
#include "hi_time.h"
#include <math.h>

#include "hal_bsp_wifi.h"
#include "hal_bsp_mqtt.h"
#include "hal_bsp_ap3216c.h"
#include "hal_bsp_aw2013.h"
#include "hal_bsp_pcf8574.h"
#include "hal_bsp_sht20.h"
#include "hal_bsp_ssd1306.h"
#include "hal_bsp_structAll.h"

#include "cJSON.h"

#include "iot_gpio.h"
#include "iot_pwm.h"
#include "hi_adc.h"
#include "motor_control.h"
#include "iot_gpio_ex.h"
#include "iot_uart.h"
#include "motor_control.h"
#include "hx_711.h"

#define MAX_DISTANCE 200
#define obj_distance 100
#define MAX_ANGLE 60
#define CAR_SPEED 50

osThreadAttr_t options;

char mqtt_dis[10] = "get...";
char mqtt_angle[10] = "get...";

char battery[10] = "get...";
float Weight = 0;
char truck_weight[10] = "get...";
double distance, angle;


// 设备密码 fs12345678
// 设备ID
#define DEVICE_ID "64b4a6832807b07768eca96c_hi3861"
// MQTT客户端ID
#define MQTT_CLIENT_ID "64b4a6832807b07768eca96c_hi3861_0_0_2023071809"
// MQTT用户名
#define MQTT_USER_NAME "64b4a6832807b07768eca96c_hi3861"
// MQTT密码
#define MQTT_PASS_WORD "4a561e8625618b6a180c8c08370d3a4473bcd3e10ee37c162a9d0f4174e77c62"
// 华为云平台的IP地址
#define SERVER_IP_ADDR "121.36.42.100"
// 华为云平台的IP端口号
#define SERVER_IP_PORT 1883
// 订阅 接收控制命令的主题
#define MQTT_TOPIC_SUB_COMMANDS "$oc/devices/%s/sys/commands/#"
// 发布 成功接收到控制命令后的主题
#define MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices/%s/sys/commands/response/request_id=%s"
#define MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ "$oc/devices//sys/commands/response/request_id="

// 发布 设备属性数据的主题
#define MQTT_TOPIC_PUB_PROPERTIES "$oc/devices/%s/sys/properties/report"
#define MALLOC_MQTT_TOPIC_PUB_PROPERTIES "$oc/devices//sys/properties/report"

#define TASK_STACK_SIZE (1024 * 10)
#define MsgQueueObjectNumber 16 // 定义消息队列对象的个数
typedef struct message_sensorData {
    uint8_t start;     
    uint8_t battery;      
    uint8_t price;
    uint8_t object_distance;
    uint8_t object_angle;
    uint8_t ready;     
} msg_sensorData_t;
msg_sensorData_t sensorData = {0}; // 传感器的数据
osThreadId_t mqtt_send_task_id; // mqtt 发布数据任务ID
osThreadId_t mqtt_recv_task_id; // mqtt 接收数据任务ID
osThreadId_t battery_get_task_id;
osThreadId_t weight_get_task_id;
osThreadId_t location_task_id;
osThreadId_t follow_task_id;
#define MQTT_SEND_TASK_TIME 3 // s
#define MQTT_RECV_TASK_TIME 1 // s
#define TASK_INIT_TIME 2 // s
#define DISPLAY_BUFF_MAX 64
#define MQTT_DATA_MAX 256
uint8_t publish_topic[MQTT_DATA_MAX] = {0};
uint8_t mqtt_data[MQTT_DATA_MAX] = {0};
uint8_t displayBuffer[DISPLAY_BUFF_MAX] = {0};


//IO口控制语音
void voice_init(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_2);
    IoTGpioInit(IOT_IO_NAME_GPIO_7);
//    IoTGpioInit(IOT_IO_NAME_GPIO_14);

    IoSetFunc(IOT_IO_NAME_GPIO_2, IOT_IO_FUNC_GPIO_2_GPIO);
    IoSetFunc(IOT_IO_NAME_GPIO_7, IOT_IO_FUNC_GPIO_7_GPIO);
 //   IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_12_GPIO);

    IoTGpioSetDir(IOT_IO_NAME_GPIO_2, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_7, IOT_GPIO_DIR_OUT);
    // IoTGpioSetDir(IOT_IO_NAME_GPIO_14, IOT_GPIO_DIR_OUT);
}

void voice_peace(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2,0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7,0);
//    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14,0);
}

void voice_start(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2,0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7,1);
 //   IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14,0);
}

void voice_stop(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2,1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7,1);  
 //   IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14,0);
}

void voice_weight(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2,1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7,0);
 //   IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14,0);  
}

// void voice_line(void)
// {
//     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2,1);
//     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7,0);
//  //   IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14,1);  
// }

// void voice_follow_S(void)
// {
//     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2,0);
//     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7,1);
//  //   IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14,1);  
// }

// void voice_follow_f(void)
// {
//     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2,1);
//     IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_7,1);
//  //   IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_14,1);  
// }


void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(1, &uart_attr);
    if (ret != HI_ERR_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}

void location_task(void)
{
    uint32_t count = 0;
    uint32_t len = 0;
    unsigned char uartReadBuff[300] = {0};
    char name[20];

    Uart1GpioInit();
    Uart1Config();

    while (1) {
        memset(uartReadBuff, 0, sizeof(uartReadBuff));

        // 通过UART1 接收数据 Receive data through UART1
        len = IoTUartRead(1, uartReadBuff, 20);
        if (len > 0) {
            sscanf( uartReadBuff, "%6s,%lf,%lf",name, &distance, &angle );
            // 把接收到的数据打印出来 Print the received data
            printf("Uart Read Data is:  %.0f  %0f\r\n",  distance, angle);
            sprintf(mqtt_dis,"%.0f cm", distance);
            sprintf(mqtt_angle,"%.0f ", angle);

        }
    }
}

void follow_task(void)
{
    GA12N20Init();

    float speed = 0;
    float turn = 0;
    while (1)
    {
        while(Weight > 150)
        {
            voice_weight();
            sleep(1);
            voice_peace();
            Motor_Set(0,0);
        }

        if (distance > MAX_DISTANCE) {
            // 距离过远，小车前进
            speed = CAR_SPEED;
        } else if (distance > obj_distance) {
            // 距离适中，根据角度计算小车前进和转向的速度
            float angle_ratio = fabs(angle) / MAX_ANGLE;
            speed = CAR_SPEED * (1 - angle_ratio);
            turn = CAR_SPEED * angle_ratio * (angle > 0 ? -1 : 1);
        } else if (distance < obj_distance && distance > 0) {
            Motor_Set(0,0);
        }
        else {
            // 距离过近，小车后退
            speed = -CAR_SPEED;
            turn = 0;
        }
         
          // 控制小车运动
        int left_speed = speed + turn;
        int right_speed = speed - turn;
        Motor_Set(left_speed, right_speed);
    }
    
}

/***** 获取电压值函数 *****/
static float GetVoltage(void)
{
    unsigned int ret;
    unsigned short data;

    // 该函数通过使用AdcRead()函数来读取 ADC_CHANNEL_5 的数值存储在data中， 
    // WIFI_IOT_ADC_EQU_MODEL_8 表示8次平均算法模式，
    // WIFI_IOT_ADC_CUR_BAIS_DEFAULT 表示默认的自动识别模式，
    // 最后通过 data * 1.8 * 4 / 4096.0 计算出实际的电压值。
    ret = hi_adc_read(HI_ADC_CHANNEL_5, &data, HI_ADC_EQU_MODEL_8, HI_ADC_CUR_BAIS_DEFAULT, 0xff);
    if (ret != HI_ERR_SUCCESS)
    {
        printf("ADC Read Fail\n");
    }

    return (float)data * 1.8 * 4 / 4096.0 * 5;
}

static void ADCTask(void)
{
    float voltage;
    float full_voltage = 12.0;  // 满电压

    //上拉，让按键未按下时GPIO_11保持高电平状态
    IoSetPull(IOT_IO_FUNC_GPIO_11_GPIO, IOT_IO_PULL_UP);
    while (1)
    {
        //获取电压值
        voltage = GetVoltage();
        printf("vlt:%.3fV\n", voltage);

        float voltage_ratio = voltage / full_voltage;  // 电压比例
        int voltage_percentage = (int)round(voltage_ratio * 100.0);

        sprintf(battery,"%d%%", voltage_percentage);
        //延时1s
        sleep(1);
    }
}

void weight_get_task(void)
{
    Init_Hx711();
    Get_Maopi();		//获取毛皮

    while (1)
    {

        Weight = Get_Weight()*2;	//计算放在传感器上的重物重量
        if(Weight>9000000) Weight = 0;
        printf("weight = %.0f g\r\n", Weight);
        sprintf(truck_weight,"%.0f g",Weight);
        sleep(1);

    }
}


/**
 * @brief 组JSON数据 */
int Packaged_json_data(void)
{
    cJSON *root = NULL, *array = NULL, *services = NULL;
    cJSON *properties = NULL;
    int ret = 0;

    // 组JSON数据
    root = cJSON_CreateObject(); // 创建一个对象
    services = cJSON_CreateArray();
    cJSON_AddItemToObject(root, "services", services);
    array = cJSON_CreateObject();
    cJSON_AddStringToObject(array, "service_id", "hello");
    properties = cJSON_CreateObject();
    cJSON_AddItemToObject(array, "properties", properties);
    cJSON_AddStringToObject(properties, "Battery", battery);
    cJSON_AddStringToObject(properties, "Weight", truck_weight);
    cJSON_AddStringToObject(properties, "obj_distance", mqtt_dis);
    cJSON_AddStringToObject(properties, "obj_angle", mqtt_angle);


    cJSON_AddItemToArray(services, array);  // 将对象添加到数组中

    /* 格式化打印创建的带数组的JSON对象 */
    char *str_print = cJSON_PrintUnformatted(root);
    if (str_print != NULL) {
        // printf("%s\n", str_print);
        if (strcpy_s(mqtt_data, strlen(str_print) + 1, str_print) == 0) {
            ret = 0;
        } else {
            ret = -1;
        }
        cJSON_free(str_print);
    } else {
        ret = -1;
    }
    if (root != NULL) {
        cJSON_Delete(root);
    } else {
        ret = -1;
    }
    properties = str_print = root = array = services = NULL;

    return ret;
}

/**
 * @brief MQTT  发布消息任务
 */
void mqtt_send_task(void)
{
    while (1) {

        // 组Topic
            memset_s(publish_topic, MQTT_DATA_MAX, 0, MQTT_DATA_MAX);
                if (sprintf_s(publish_topic, MQTT_DATA_MAX, MQTT_TOPIC_PUB_PROPERTIES, DEVICE_ID) > 0) {
            // 组JSON数据
            Packaged_json_data();
            // 发布消息
            MQTTClient_pub(publish_topic, mqtt_data, strlen((char *)mqtt_data));
            sleep(2);

        }
    }
    sleep(MQTT_SEND_TASK_TIME);
}

int get_jsonData_value(const cJSON *const object, uint8_t *value)
{
    cJSON *json_value = NULL;
    int ret = -1;
    json_value = cJSON_GetObjectItem(object, "start");
    if (json_value) {
        if (!strcmp(json_value->valuestring, "ON")) {
            *value = 1;
            json_value = NULL;
            ret = 0; // 0为成功
        } else if (!strcmp(json_value->valuestring, "OFF")) {
            *value = 0;
            json_value = NULL;
            ret = 0;
        }
    }
    json_value = NULL;
    return ret; // -1为失败
}

int get2_jsonData_value(const cJSON *const object, uint8_t *value)
{
    cJSON *json_value = NULL;
    int ret = -1;
    json_value = cJSON_GetObjectItem(object, "readyGo");
    if (json_value) {
        if (!strcmp(json_value->valuestring, "ON")) {
            *value = 1;
            json_value = NULL;
            ret = 0; // 0为成功
        } else if (!strcmp(json_value->valuestring, "OFF")) {
            *value = 0;
            json_value = NULL;
            ret = 0;
        }
    }
    json_value = NULL;
    return ret; // -1为失败
}

/**
 * @brief 解析JSON数据
 */
int Parsing_json_data(const char *payload)
{
    cJSON *root = NULL, *command_name = NULL, *paras = NULL, *value = NULL;
    cJSON *red = NULL, *green = NULL, *blue = NULL;
    int ret_code = 1;
    root = cJSON_Parse((const char *)payload);
    if (root) {
        // 解析JSON数据
        command_name = cJSON_GetObjectItem(root, "command_name");
        paras = cJSON_GetObjectItem(root, "paras");
        if (command_name) {
            if (!strcmp(command_name->valuestring, "hi")) {
                ret_code = get_jsonData_value(paras, &sensorData.start);
            } else if(!strcmp(command_name->valuestring, "follow")) {
                ret_code = get2_jsonData_value(paras, &sensorData.ready);
            }
        }
    }
    cJSON_Delete(root);
    root = command_name = paras = value = NULL;

    if(sensorData.ready == 1)
    {
         options.name = "Follow";
         options.priority = osPriorityNormal;
         follow_task_id = osThreadNew((osThreadFunc_t)follow_task, NULL, &options);
        if (follow_task_id != NULL) {
            printf("ID = %d, Create follow_task is OK!\r\n", follow_task_id);
        }

        // voice_follow_S();
        // sleep(1);
        // voice_peace();
        printf("car start!!!!\r\n");
    }
    else
    {
        Motor_Set(0,0);
        osThreadTerminate(follow_task_id);
        // voice_follow_f();
        // sleep(1);
        // voice_peace();
        printf("car stop!!!!\r\n");
    }

    if(sensorData.start == 1)
    {

        options.name = "ADCTask";
        options.priority = osPriorityNormal;
        battery_get_task_id = osThreadNew((osThreadFunc_t)ADCTask, NULL, &options);
        if (battery_get_task_id != NULL) {
            printf("ID = %d, Create battery_get_task_id is OK!\r\n", battery_get_task_id);
        }

        options.name = "weight_get_task";
        options.priority = osPriorityNormal;
        weight_get_task_id = osThreadNew((osThreadFunc_t)weight_get_task, NULL, &options);
        if (weight_get_task_id != NULL) {
            printf("ID = %d, Create weight_get_task is OK!\r\n", weight_get_task_id);
        }


        options.name = "Loaction";
        options.priority = osPriorityNormal;
        location_task_id = osThreadNew((osThreadFunc_t)location_task, NULL, &options);   
        if (location_task_id != NULL) {
            printf("ID = %d, Create location_task_id is OK!\r\n", location_task_id);
        }
        
        voice_start();
        sleep(1);
        voice_peace();
        
    }
    else
    {
        osThreadTerminate(battery_get_task_id);
        osThreadTerminate(weight_get_task_id);
        osThreadTerminate(location_task_id);

        voice_stop();
        sleep(1);
        voice_peace();
    }

    return ret_code;
}

// 向云端发送返回值
void send_cloud_request_code(const char *request_id, int ret_code, int request_len)
{
    char *request_topic = (char *)malloc(strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) +
                                            strlen(DEVICE_ID) + request_len + 1);
    if (request_topic != NULL) {
        memset_s(request_topic,
                 strlen(DEVICE_ID) + strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + request_len + 1,
                 0,
                 strlen(DEVICE_ID) + strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + request_len + 1);
        if (sprintf_s(request_topic,
                      strlen(DEVICE_ID) + strlen(MALLOC_MQTT_TOPIC_PUB_COMMANDS_REQ) + request_len + 1,
                      MQTT_TOPIC_PUB_COMMANDS_REQ, DEVICE_ID, request_id) > 0) {
            if (ret_code == 0) {
                MQTTClient_pub(request_topic, "{\"result_code\":0}", strlen("{\"result_code\":0}"));
            } else if (ret_code == 1) {
                MQTTClient_pub(request_topic, "{\"result_code\":1}", strlen("{\"result_code\":1}"));
            }
        }
        free(request_topic);
        request_topic = NULL;
    }
}
/**
 * @brief MQTT接收数据的回调函数
 */
int8_t mqttClient_sub_callback(unsigned char *topic, unsigned char *payload)
{
    if ((topic == NULL) || (payload == NULL)) {
        return -1;
    } else {
        printf("topic: %s\r\n", topic);
        printf("payload: %s\r\n", payload);

        // 提取出topic中的request_id
        char request_id[50] = {0};
        int ret_code = 1; // 1为失败
        if (0 == strcpy_s(request_id, sizeof(request_id),
                          topic + strlen(DEVICE_ID) + strlen("$oc/devices//sys/commands/request_id="))) {
            printf("request_id: %s\r\n", request_id);
            // 解析JSON数据
            ret_code = Parsing_json_data(payload);
            send_cloud_request_code(request_id, ret_code, sizeof(request_id));
        }
    }
    return 0;
}

/**
 * @brief MQTT  接收消息任务
 */
void mqtt_recv_task(void)
{
    while (1) {
        MQTTClient_sub();
        sleep(MQTT_RECV_TASK_TIME);
    }
}




static void network_wifi_mqtt_example(void)
{
    IoTWatchDogDisable();

    voice_init();
   //voice_stop();

    p_MQTTClient_sub_callback = &mqttClient_sub_callback;

    // 连接WiFi
    if (WiFi_connectHotspots("Lemon", "lcy406lcy") != WIFI_SUCCESS) {
        printf("[error] connectWiFiHotspots\r\n");
    }
    sleep(TASK_INIT_TIME);

    // 连接MQTT服务器
    if (MQTTClient_connectServer(SERVER_IP_ADDR, SERVER_IP_PORT) != WIFI_SUCCESS) {
        printf("[error] mqttClient_connectServer\r\n");
    }
    sleep(TASK_INIT_TIME);

    // 初始化MQTT客户端
    if (MQTTClient_init(MQTT_CLIENT_ID, MQTT_USER_NAME, MQTT_PASS_WORD) != WIFI_SUCCESS) {
        printf("[error] mqttClient_init\r\n");
    }
    sleep(TASK_INIT_TIME);

    // 订阅主题
    if (MQTTClient_subscribe(MQTT_TOPIC_SUB_COMMANDS) != WIFI_SUCCESS) {
        printf("[error] mqttClient_subscribe\r\n");
    }
    sleep(TASK_INIT_TIME);


    //  创建线程

    // options.name = "mqtt_send_task";
    options.name = "mqtt_recv_task";
    options.attr_bits = 0;
    options.cb_mem = NULL;
    options.cb_size = 0;
    options.stack_mem = NULL;
    options.stack_size = TASK_STACK_SIZE;
    options.priority = osPriorityNormal;

    mqtt_recv_task_id = osThreadNew((osThreadFunc_t)mqtt_recv_task, NULL, &options);
    if (mqtt_recv_task_id != NULL) {
        printf("ID = %d, Create mqtt_recv_task_id is OK!\r\n", mqtt_recv_task_id);
    }

    options.name = "mqtt_send_task";
    options.priority = osPriorityNormal;
    mqtt_send_task_id = osThreadNew((osThreadFunc_t)mqtt_send_task, NULL, &options);
    if (mqtt_send_task_id != NULL) {
        printf("ID = %d, Create mqtt_send_task_id is OK!\r\n", mqtt_send_task_id);
    }


    // voice_line();
    // sleep(1);
    // voice_peace();

}
SYS_RUN(network_wifi_mqtt_example);
