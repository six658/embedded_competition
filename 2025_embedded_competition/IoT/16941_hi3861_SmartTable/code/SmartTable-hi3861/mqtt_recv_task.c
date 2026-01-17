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

#include "mqtt_recv_task.h"
#include "hal_bsp_mqtt.h"
#include "hal_bsp_structAll.h"
#include "hi_nv.h"
#include "hal_bsp_aw2013.h"
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>

#include "cJSON.h"
#include "cmsis_os2.h"
#include "sys_config.h"
#include "hal_bsp_wifi.h"
#include "mqtt_send_task.h"
#include "mqtt_recv_task.h"

int led_mode;
int led_duty;

int get_jsonData_value(const cJSON *const object, uint8_t *value)
{
    cJSON *json_value = NULL;
    json_value = cJSON_GetObjectItem(object, "value");
    if (json_value) {
        if (!strcmp(json_value->valuestring, '1')) {
            *value = 1;
            json_value = NULL;
            return 0; // 0为成功
        } else if (!strcmp(json_value->valuestring, '0')) {
            *value = 0;
            json_value = NULL;
            return 0;
        }
    }
    json_value = NULL;
    return -1; // -1为失败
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
    if ((topic == NULL) || (payload == NULL)) 
    {
        return -1;
    } 
    else 
    {
        printf("topic: %s\r\n", topic);
        printf("payload: %s\r\n", payload);
        /*
        led_value = strstr(payload, "value");
        printf("%c\n", led_value[7]);
        led_mode = led_value[7];
        */

        // 提取出topic中的request_id
        char request_id[50] = {0};
        int ret_code = 1; // 0为成功, 其余为失败。不带默认表示成功
        if (0 == strcpy_s(request_id, sizeof(request_id),
                          topic + strlen(DEVICE_ID) + strlen("$oc/devices//sys/commands/request_id="))) 
        {
            printf("request_id: %s\r\n", request_id);
            // 解析JSON数据
            //ret_code = cJSON_Parse_Payload(payload);
            send_cloud_request_code(request_id, ret_code, sizeof(request_id));
        }

        int value = -1;
        char command_name[32] = {0};
        ParsePayload((const char *)payload, &value, command_name, sizeof(command_name));
        printf("value: %d, command_name: %s\n", value, command_name);
        if(strcmp(command_name, "led") == 0)
        {
            publish_led_data(value);
            led_mode = value;
            printf("led_mode = %d\n", led_mode);
        }
        else if(strcmp(command_name, "led_duty") == 0)
        {
            publish_led_duty_data(value);
            led_duty = value;
            printf("%d\n", led_duty);
        }
        else
        {
            return 0;
        }
    }
    return 0;
}

void ParsePayload(const char *payload, int *value, char *command_name, size_t cmd_len)
{
    cJSON *root = cJSON_Parse(payload);
    if (!root) return;

    cJSON *paras = cJSON_GetObjectItem(root, "paras");
    if (paras) {
        cJSON *val = cJSON_GetObjectItem(paras, "value");
        if (val && cJSON_IsNumber(val)) {
            *value = val->valueint;
        }
    }

    cJSON *cmd = cJSON_GetObjectItem(root, "command_name");
    if (cmd && cJSON_IsString(cmd)) {
        strncpy(command_name, cmd->valuestring, cmd_len - 1);
        command_name[cmd_len - 1] = '\0';
    }

    cJSON_Delete(root);
}

int mqtt_init(void)
{
    // 连接MQTT服务器
    while (MQTTClient_connectServer(SERVER_IP_ADDR, SERVER_IP_PORT) != WIFI_SUCCESS) {
        printf("mqttClient_connectServer\r\n");
        sleep(TASK_INIT_DELAY);
    }
    printf("mqttClient_connectServer\r\n");
    sleep(TASK_INIT_DELAY);

    // 初始化MQTT客户端
    while (MQTTClient_init(MQTT_CLIENT_ID, MQTT_USER_NAME, MQTT_PASS_WORD) != WIFI_SUCCESS) {
        printf("mqttClient_init\r\n");
        sleep(TASK_INIT_DELAY);
    }
    printf("mqttClient_init\r\n");
    sleep(TASK_INIT_DELAY);

    // 订阅MQTT主题
    while (MQTTClient_subscribe(MQTT_TOPIC_SUB_COMMANDS) != 0) {
        printf("mqttClient_subscribe\r\n");
        sleep(TASK_INIT_DELAY);
    }
    printf("mqttClient_subscribe\r\n");
    sleep(TASK_INIT_DELAY);

    return 0;
}