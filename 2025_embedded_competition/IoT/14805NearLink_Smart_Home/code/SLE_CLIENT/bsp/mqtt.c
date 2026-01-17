/*
 * Copyright (c) 2024 Beijing HuaQingYuanJian Education Technology Co., Ltd.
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
#include "bsp_init.h"
#include "mqtt.h"
#include "cJSON.h"
#include "hal_bsp_bmps.h"
#include "sle_client.h"
#include "common_def.h"
#include "soc_osal.h"
#include "securec.h"
#include "product.h"
#include "bts_le_gap.h"
#include "pinctrl.h"
#include "app_init.h"


#ifdef IOT
 char *g_username = "FS_Hi3863_Smart_Home";
 char *g_password = "499794cec4bd8db11a5dc8ffe6e10ba6518890602be96e66bcb8f7f877c26bee";
//char *g_username = "682b57f59314d118511d718d_0d000721";
//char *g_password = "abd7e9aa2e09d9a93ad40b9c9cb4b9c8ba23c17599784db7eea27efa454d2af1";
#endif


uint8_t emergency_ventilation=0;
uint8_t g_cmdFlag;
msg_data_t sys_msg_data = {0}; // 传感器的数据
peripheral_statues_t my_peripheral_statues={0};//外设状态
uint8_t mqtt_conn;
char g_send_buffer[1024] = {0}; // 发布数据缓冲区
char g_response_id[100] = {0}; // 保存命令id缓冲区
char send_command[128] = {0};
sle_msg_data_t sle_send_command ={0};

MQTTClient client;
volatile MQTTClient_deliveryToken deliveredToken;
extern int MQTTClient_init(void);

/* 回调函数，处理连接丢失 */
void connlost(void *context, char *cause)
{
    unused(context);
    printf("Connection lost: %s\n", cause);
}
int mqtt_subscribe(const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, 1);
    return 0;
}

int mqtt_publish(const char *topic, char *msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int ret = 0;
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = 1;
    pubmsg.retained = 0;
    // printf("[payload]:  %s, [topic]: %s\r\n", msg, topic);
    ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("mqtt publish failed\r\n");
        return ret;
    }

    return ret;
}

/* 回调函数，处理消息到达 */
void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\n", dt);

    deliveredToken = dt;
}
// 解析字符串并保存到数组中
void parse_after_equal(const char *input, char *output)
{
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
    
    memset(send_command, 0, sizeof(send_command));

    cJSON *root = cJSON_Parse((char *)message->payload);
    cJSON *paras = cJSON_GetObjectItem(root, "paras");
    printf("[Message]: %s\n", (char *)message->payload);
    // 进行传感器控制
     if (strstr((char *)message->payload, "fan_level") != NULL) {
        if (strstr((char *)message->payload, "level1") != NULL) 
        {
            my_peripheral_statues.fan_level=1;
            sprintf_s(send_command, sizeof(send_command), "level1");
            sle_send_command.value = (uint8_t *)send_command;
            sle_send_command.value_len = strlen((char *)send_command);
            client_send_command(sle_send_command);
        }
        else if (strstr((char *)message->payload, "level2") != NULL) 
        {
            my_peripheral_statues.fan_level=0;
            sprintf_s(send_command, sizeof(send_command), "level2");
            sle_send_command.value = (uint8_t *)send_command;
            sle_send_command.value_len = strlen((char *)send_command);
            client_send_command(sle_send_command);
        }
        else if (strstr((char *)message->payload, "level3") != NULL) 
        {
            my_peripheral_statues.fan_level=3;
            sprintf_s(send_command, sizeof(send_command), "level3");
            sle_send_command.value = (uint8_t *)send_command;
            sle_send_command.value_len = strlen((char *)send_command);
            client_send_command(sle_send_command);
        }
    }else if (strstr((char *)message->payload, "threshold_value") != NULL) {
        // 解析阈值上下限
        cJSON *ps = cJSON_GetObjectItem(paras, "ps");
        if (ps) {
            sys_msg_data.threshold_value.ps_threshold_value = ps->valueint;
            sprintf_s(send_command, sizeof(send_command), "threshold_value_ps:%d",sys_msg_data.threshold_value.ps_threshold_value);
        }
        cJSON *temp = cJSON_GetObjectItem(paras, "temp");
        if (temp) {
            sys_msg_data.threshold_value.temperatureThresholdMax = temp->valueint;
            sprintf_s(send_command, sizeof(send_command), "threshold_value_temp:%.1f",sys_msg_data.threshold_value.temperatureThresholdMax);
        }
        cJSON *als = cJSON_GetObjectItem(paras, "als");
        if (als) {
            sys_msg_data.threshold_value.als_threshold_value = als->valueint;
            sprintf_s(send_command, sizeof(send_command), "threshold_value_als:%d",sys_msg_data.threshold_value.als_threshold_value);
        }
        cJSON *hum = cJSON_GetObjectItem(paras, "hum");
        if (hum) {
            sys_msg_data.threshold_value.humidityThresholdMax = hum->valueint;
            sprintf_s(send_command, sizeof(send_command), "threshold_value_hum:%.1f",sys_msg_data.threshold_value.humidityThresholdMax);
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        ps = NULL;
        temp = NULL;
        als = NULL;
        hum = NULL;
    }else if (strstr((char *)message->payload, "Alert_mode") != NULL) {
        // 解析门禁模式
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.DoorAlertMode = cmd->valueint;
        }
        if(my_peripheral_statues.DoorAlertMode==1)
        {
            sprintf_s(send_command, sizeof(send_command), "DoorAlertMode_1");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "DoorAlertMode_0");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "selectedMode") != NULL) {
        // 解析模式
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            sys_msg_data.selectedMode = cmd->valueint;
        }
        if(sys_msg_data.selectedMode==0)
        {
            sprintf_s(send_command, sizeof(send_command), "selectedMode_0");
        }
        else if(sys_msg_data.selectedMode==1)
        {
            sprintf_s(send_command, sizeof(send_command), "selectedMode_1");
        }
        else if(sys_msg_data.selectedMode==2)
        {
            sprintf_s(send_command, sizeof(send_command), "selectedMode_2");
        }
        else if(sys_msg_data.selectedMode==3)
        {
            sprintf_s(send_command, sizeof(send_command), "selectedMode_3");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "lamp_bedroom") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.isLamp_bedroomOn= cmd->valueint;
        }
        if(my_peripheral_statues.isLamp_bedroomOn==1)
        {
            sprintf_s(send_command, sizeof(send_command), "isLamp_bedroomOn_ON");    
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "isLamp_bedroomOn_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "lamp_kitchen") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.isLamp_kitchenOn = cmd->valueint;
        }
        if(my_peripheral_statues.isLamp_kitchenOn==1)
        {
            sprintf_s(send_command, sizeof(send_command), "isLamp_kitchenOn_ON");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "isLamp_kitchenOn_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "lamp_toilet") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.isLamp_toiletOn = cmd->valueint;
        }
        if(my_peripheral_statues.isLamp_toiletOn==1)
        {
            sprintf_s(send_command, sizeof(send_command), "isLamp_toiletOn_ON");            
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "isLamp_toiletOn_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "lamp_livingroom") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.isLamp_livingroomOn = cmd->valueint;
        }
        if(my_peripheral_statues.isLamp_livingroomOn==1) 
        {
            sprintf_s(send_command, sizeof(send_command), "isLamp_livingroomOn_ON");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "isLamp_livingroomOn_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "emergency_ventilation") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            emergency_ventilation= cmd->valueint;
        }
        if(emergency_ventilation==1) 
        {
            sprintf_s(send_command, sizeof(send_command), "emergency_ventilation");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "stop_emergency_ventilation");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }
    else if (strstr((char *)message->payload, "Door") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.isDoorOpen = cmd->valueint;
        }
        if(my_peripheral_statues.isDoorOpen==1) 
        {
            sprintf_s(send_command, sizeof(send_command), "isDoorOpen_ON");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "isDoorOpen_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "FanAir") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.isFanAirOpen = cmd->valueint;
        }
        if(my_peripheral_statues.isFanAirOpen==1) 
        {
            sprintf_s(send_command, sizeof(send_command), "isFanAirOpen_ON");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "isFanAirOpen_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
         client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "Curtain") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.isCurtainOpen = cmd->valueint;
        }
        if(my_peripheral_statues.isCurtainOpen==1) 
        {
            sprintf_s(send_command, sizeof(send_command), "isCurtainOpen_ON");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "isCurtainOpen_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "Humidifier") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.isHumidifierOpen = cmd->valueint;
        }
        if(my_peripheral_statues.isHumidifierOpen==1) 
        {
            sprintf_s(send_command, sizeof(send_command), "isHumidifierOpen_ON");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "isHumidifierOpen_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "beep_mode") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.beep_status = cmd->valueint;
        }
        if(my_peripheral_statues.beep_status==1) 
        {
            sprintf_s(send_command, sizeof(send_command), "beep_status_ON");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "beep_status_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }else if (strstr((char *)message->payload, "isFanOpen") != NULL) {
        cJSON *cmd = cJSON_GetObjectItem(paras, "cmd");
        if (cmd) {
            my_peripheral_statues.isFanOpen = cmd->valueint;
        }
        if(my_peripheral_statues.isFanOpen==1) 
        {
            sprintf_s(send_command, sizeof(send_command), "isFanOpen_ON");
        }
        else
        {
            sprintf_s(send_command, sizeof(send_command), "isFanOpen_OFF");
        }
        sle_send_command.value = (uint8_t *)send_command;
        sle_send_command.value_len = strlen((char *)send_command);
        client_send_command(sle_send_command);
        cmd = NULL;
    }
    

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
        LCD_DrawPicture(100, 60, 220, 180, (uint8_t *)gImage_conn_fail);
        LCD_ShowString(70, 180, strlen((char *)"MQTT CONN FAIL!"), 24, (uint8_t *)"MQTT CONN FAIL!");
        MQTTClient_destroy(&client); // 连接失败时销毁客户端
        ili9341_Clear(WHITE);
        mqtt_conn = 2;
        return ERRCODE_FAIL;
    }
    LCD_DrawPicture(100, 60, 220, 180, (uint8_t *)gImage_conn_succ);
    LCD_ShowString(70, 180, strlen((char *)"MQTT CONN SUCC!"), 24, (uint8_t *)"MQTT CONN SUCC!");
    osDelay(DELAY_TIME_MS);
    // 订阅MQTT主题
    ili9341_Clear(WHITE);
    mqtt_conn = 1;
    osDelay(100); // 需要延时 否则会发布失败
    while (1) {
        // // 属性上报部分.
        osDelay(DELAY_TIME_MS);
        memset(g_send_buffer, 0, sizeof(g_send_buffer) / sizeof(g_send_buffer[0]));
        sprintf(g_send_buffer, MQTT_DATA_SEND,my_peripheral_statues.isFanOpen?true:false,my_peripheral_statues.isFanAirOpen?true:false,
        my_peripheral_statues.beep_status?true:false,my_peripheral_statues.lamp_state?true:false,my_peripheral_statues.fan_level,
        my_peripheral_statues.DoorAlertMode,my_peripheral_statues.isPeopleAroundDoor?true:false,my_peripheral_statues.isAlert?true:false,
        my_peripheral_statues.isHumidifierOpen?true:false,my_peripheral_statues.isDoorOpen?true:false,my_peripheral_statues.isAirDamage?true:false,
        my_peripheral_statues.isLamp_livingroomOn?true:false,my_peripheral_statues.isLamp_bedroomOn?true:false,my_peripheral_statues.isLamp_kitchenOn?true:false,
        my_peripheral_statues.isLamp_toiletOn?true:false,my_peripheral_statues.isCurtainOpen?true:false,
        sys_msg_data.humidity,sys_msg_data.temperature,sys_msg_data.humidity2,sys_msg_data.temperature2,
        sys_msg_data.is_Body?true:false,sys_msg_data.isFire?true:false,sys_msg_data.selectedMode,sys_msg_data.AirQuality,
        sys_msg_data.AirQuality2,sys_msg_data.irData,sys_msg_data.irData2,sys_msg_data.alsData,sys_msg_data.alsData2,
        sys_msg_data.touch_key,sys_msg_data.psData,sys_msg_data.psData2,sys_msg_data.threshold_value.temperatureThresholdMax,
        sys_msg_data.threshold_value.ps_threshold_value,sys_msg_data.threshold_value.als_threshold_value,
        sys_msg_data.threshold_value.humidityThresholdMax);
        mqtt_publish(MQTT_DATATOPIC_PUB, g_send_buffer);
        memset(g_send_buffer, 0, sizeof(g_send_buffer) / sizeof(g_send_buffer[0]));
    }
    return ERRCODE_SUCC;
}