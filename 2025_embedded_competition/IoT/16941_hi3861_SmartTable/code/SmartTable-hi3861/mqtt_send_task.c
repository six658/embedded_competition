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

#include "mqtt_send_task.h"
#include "sys_config.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include "cJSON.h"
#include "cmsis_os2.h"

#include "hal_bsp_mqtt.h"
#include "oled_show_log.h"
#include "ad_pwm_ultra.h"
#define MQTT_TOPIC_MAX 128

//void publish_sensor_data(msg_data_t *msg);

char publish_topic[MQTT_TOPIC_MAX] = {0};

/**
 * @brief  发布led的信息
 * @note
 * @param  msg:
 * @retval None
 */
void publish_led_data(int led_value)
{
    cJSON *root = NULL, *array = NULL, *services = NULL;
    cJSON *properties = NULL;

    // 拼接Topic
    memset_s(publish_topic, MQTT_TOPIC_MAX, 0, MQTT_TOPIC_MAX);
    if (sprintf_s(publish_topic, MQTT_TOPIC_MAX, MQTT_TOPIC_PUB_PROPERTIES, DEVICE_ID) > 0) {
        // 组JSON数据
        root = cJSON_CreateObject(); // 创建一个对象
        services = cJSON_CreateArray();
        cJSON_AddItemToObject(root, "services", services);
        array = cJSON_CreateObject();
        cJSON_AddStringToObject(array, "service_id", "TrafficLight");
        properties = cJSON_CreateObject();
        cJSON_AddItemToObject(array, "properties", properties);
        // led_value 为 '0' 或 '1'
        cJSON_AddNumberToObject(properties, "led", led_value);

        cJSON_AddItemToArray(services, array);  // 将对象添加到数组中

        /* 格式化打印创建的带数组的JSON对象 */
        char *str_print = cJSON_PrintUnformatted(root);
        if (str_print != NULL) {
            // printf("%s\n", str_print);
            // 发布消息
            MQTTClient_pub(publish_topic, str_print, strlen((char *)str_print));
            cJSON_free(str_print);
            str_print = NULL;
        }

        if (root != NULL) {
            cJSON_Delete(root);
            root = NULL;
            properties = array = services = NULL;
        }
    }
}

/**
 * @brief  发布distance的信息
 * @note
 * @param  msg:
 * @retval None
 */
//由于计算距离的函数GetDistance()返回值为float类型，
//因此这里的distance参数也定义为float类型，在内部向云端传参时进行强制类型转换
//这个函数仅用于发布距离数据到云端，不会更新distance的值
void publish_distance_data(float distance)
{
    cJSON *root = NULL, *array = NULL, *services = NULL;
    cJSON *properties = NULL;

    // 拼接Topic
    memset_s(publish_topic, MQTT_TOPIC_MAX, 0, MQTT_TOPIC_MAX);
    if (sprintf_s(publish_topic, MQTT_TOPIC_MAX, MQTT_TOPIC_PUB_PROPERTIES, DEVICE_ID) > 0) {
        // 组JSON数据
        root = cJSON_CreateObject(); // 创建一个对象
        services = cJSON_CreateArray();
        cJSON_AddItemToObject(root, "services", services);
        array = cJSON_CreateObject();
        cJSON_AddStringToObject(array, "service_id", "TrafficLight");
        properties = cJSON_CreateObject();
        cJSON_AddItemToObject(array, "properties", properties);
        cJSON_AddNumberToObject(properties, "distance", (int)distance);
        cJSON_AddItemToArray(services, array);  // 将对象添加到数组中

        /* 格式化打印创建的带数组的JSON对象 */
        char *str_print = cJSON_PrintUnformatted(root);
        if (str_print != NULL) {
            // printf("%s\n", str_print);
            // 发布消息
            MQTTClient_pub(publish_topic, str_print, strlen((char *)str_print));
            cJSON_free(str_print);
            str_print = NULL;
        }

        if (root != NULL) {
            cJSON_Delete(root);
            root = NULL;
            properties = array = services = NULL;
        }
    }
}

/**
 * @brief  发布led_duty的信息
 * @note
 * @param  msg:
 * @retval None
 */
void publish_led_duty_data(unsigned int led_duty)
{
    cJSON *root = NULL, *array = NULL, *services = NULL;
    cJSON *properties = NULL;

    // 拼接Topic
    memset_s(publish_topic, MQTT_TOPIC_MAX, 0, MQTT_TOPIC_MAX);
    if (sprintf_s(publish_topic, MQTT_TOPIC_MAX, MQTT_TOPIC_PUB_PROPERTIES, DEVICE_ID) > 0) {
        // 组JSON数据
        root = cJSON_CreateObject(); // 创建一个对象
        services = cJSON_CreateArray();
        cJSON_AddItemToObject(root, "services", services);
        array = cJSON_CreateObject();
        cJSON_AddStringToObject(array, "service_id", "TrafficLight");
        properties = cJSON_CreateObject();
        cJSON_AddItemToObject(array, "properties", properties);
        cJSON_AddNumberToObject(properties, "led_duty", led_duty);
        cJSON_AddItemToArray(services, array);  // 将对象添加到数组中

        /* 格式化打印创建的带数组的JSON对象 */
        char *str_print = cJSON_PrintUnformatted(root);
        if (str_print != NULL) {
            // printf("%s\n", str_print);
            // 发布消息
            MQTTClient_pub(publish_topic, str_print, strlen((char *)str_print));
            cJSON_free(str_print);
            str_print = NULL;
        }

        if (root != NULL) {
            cJSON_Delete(root);
            root = NULL;
            properties = array = services = NULL;
        }
    }
}