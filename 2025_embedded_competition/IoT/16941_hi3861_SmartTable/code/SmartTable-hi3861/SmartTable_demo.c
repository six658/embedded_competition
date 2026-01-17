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

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "cJSON.h"
#include "hi_nv.h"
#include "sys_config.h"
#include "iot_gpio_ex.h"

#include "hal_bsp_wifi.h"
#include "hal_bsp_mqtt.h"
#include "hal_bsp_key.h"
#include "hal_bsp_sht20.h"
#include "hal_bsp_ssd1306.h"
#include "hal_bsp_nfc.h"
#include "hal_bsp_pcf8574.h"
#include "hal_bsp_nfc_to_wifi.h"

#include "mqtt_send_task.h"
#include "mqtt_recv_task.h"
#include "oled_show_log.h"
#include "wifi.h"
#include "led.h"
#include "ad_pwm_ultra.h"

#define TASK_STACK_SIZE (5 * 1024)

osThreadId_t mqtt_send_task_id;      // mqtt 发布数据任务ID
osThreadId_t mqtt_recv_task_id;      // mqtt 接收数据任务ID



/**
 * @brief MQTT  发送消息任务
 */
void mqtt_send_task(void)
{
    while (1) 
    {
        distance=GetDistance();//此处进行了超声波测距，不用单独再写一个线程
        publish_distance_data(distance);
        TaskMsleep(1000);
    }
}

/**
 * @brief MQTT  接收消息任务
 */
void mqtt_recv_task(void)
{
    int i = 30;
    while (1) 
    {
        MQTTClient_sub();
        if(i > 0)
        {
            i--;
        }
        else
        {
            mqtt_init();
            i = 30;
        }
        TaskMsleep(1000);
    }
}

static void smartHome_Project_example(void)
{
    printf("Enter smartHome_Project_example()!\r\n");
    p_MQTTClient_sub_callback = &mqttClient_sub_callback;

    IoTWatchDogDisable();

    Hcsr04Init();
    AdcInit();
    PwmInit();

    WifiConnect();
    sleep(TASK_INIT_DELAY);
    LedInit();
    mqtt_init();
    LedLight(GREEN);
    //  创建线程
    osThreadAttr_t options;
    options.name = "mqtt_send_task";
    options.attr_bits = 0;
    options.cb_mem = NULL;
    options.cb_size = 0;
    options.stack_mem = NULL;
    options.stack_size = TASK_STACK_SIZE;
    options.priority = osPriorityNormal;
    //mqtt数据发送
    mqtt_send_task_id = osThreadNew((osThreadFunc_t)mqtt_send_task, NULL, &options);
    if (mqtt_send_task_id != NULL) {
        printf("ID = %d, Create mqtt_send_id is OK!\r\n", mqtt_send_task_id);
    }
    // mqtt数据接收
    options.name = "mqtt_recv_task";
    mqtt_recv_task_id = osThreadNew((osThreadFunc_t)mqtt_recv_task, NULL, &options);
    if (mqtt_recv_task_id != NULL) {
        printf("ID = %d, Create mqtt_recv_task_id is OK!\r\n", mqtt_recv_task_id);
    }

    // ADC 采集，pwm调光
    options.name = "AdcPwmTask";
    mqtt_recv_task_id = osThreadNew((osThreadFunc_t)AdcPwmTask, NULL, &options);
     if (osThreadNew((osThreadFunc_t)AdcPwmTask, NULL, &options) == NULL) {
         printf("[AdcPwmTask] Failed to create AdcPwmTask!\n");
    }

    //mqtt_send_task已经含有了getdistace的测距函数，无需单独给测距建立线程
     /*
     options.name = "Hcsr04Task";
    if (osThreadNew((osThreadFunc_t)Hcsr04Task, NULL, &options) == NULL) {
         printf("[Hcsr04Task] Failed to create Hcsr04Task!\n");
    }
    */

     //未来可能的线程：语音识别，串口屏
}

SYS_RUN(smartHome_Project_example);
