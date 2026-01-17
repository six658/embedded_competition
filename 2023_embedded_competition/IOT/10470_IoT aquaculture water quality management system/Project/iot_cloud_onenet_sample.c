/*
 * Copyright (c) 2020 Nanjing Xiaoxiongpai Intelligent Technology Co., Ltd.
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
#include "ohos_init.h"
#include "cmsis_os2.h"

#include "onenet.h"
#include "wifi_connect.h"
#include "E53_IA1.h"
#include "temperature.h"
#include "project.h"
#include "MQTTClient.h"
#include "mqtt_switch_val.h"

#define ONENET_INFO_PROID "612883"
#define ONENET_MASTER_APIKEY "1ngrawAXj6TlIWcMiyTKb=pca=8="

#define ONENET_INFO_DEVID "1108035618"
#define ONENET_INFO_AUTH "20230710"
#define ONENET_INFO_APIKEY "5aAE=fMkpPjCy80gWMThbtttaXs="

#define Wifi_SSID "521"
#define Wifi_PASSWORD "12345678"


//extern int rand(void);

void onenet_cmd_rsp_cb(uint8_t *recv_data, size_t recv_size, uint8_t **resp_data, size_t *resp_size)
{
    printf("recv data is %s\n", recv_data);
    printf("recv data is %.*s\n", recv_size, recv_data);
    value_judge((char*)recv_data);
    messageArrived((char*)recv_data);
    
    *resp_data = NULL;
    *resp_size = 0;
}



void MQTT_Report_Task(void)
{
    WifiConnect(Wifi_SSID, Wifi_PASSWORD);
    device_info_init(ONENET_INFO_DEVID, ONENET_INFO_PROID, ONENET_INFO_AUTH, ONENET_INFO_APIKEY, ONENET_MASTER_APIKEY);
    onenet_mqtt_init();
    onenet_MQTTSubscribe_ALL_switch();
    onenet_MQTTSubscribe_ALL_value();
    /*
    onenet_MQTTSubscribe_LED_value();
    onenet_MQTTSubscribe_O2_value();
    onenet_MQTTSubscribe_add_temp_value();
    onenet_MQTTSubscribe_Pumps_value();
    onenet_MQTTSubscribe_open_Pump_value();
    */
    onenet_set_cmd_rsp_cb(onenet_cmd_rsp_cb);
    while (1)
    {
        printf("onenet_publish\n");
        onenet_mqtt_upload_digit("temp", (double)_temperature);
        onenet_mqtt_upload_digit("PH_val", (double)PH.REAL);
        onenet_mqtt_upload_digit("ORP_val", (double)OPR.REAL);
        sleep(1);
    }
}
static void MQTT_Demo(void)
{
    osThreadAttr_t attr;

    attr.name = "MQTT_Report_Task";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 2*10240;
    attr.priority = 30;

    if (osThreadNew((osThreadFunc_t)MQTT_Report_Task, NULL, &attr) == NULL)
    {
        printf("Falied to create MQTT_Report_Task!\n");
    }

}

APP_FEATURE_INIT(MQTT_Demo);