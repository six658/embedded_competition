/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <string.h>
#include "iot_config.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifi_connecter.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "cjson_init.h"
#include "hi_stdlib.h"
#include "app_demo_iot.h"
#include <stdbool.h>  // 提供 bool、true、false 的定义
#include "iot_profile.h"


/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMAND_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */
#define TRAFFIC_LIGHT_CMD_CONTROL_MODE      "ControlModule"
#define TRAFFIC_LIGHT_RED_ON_PAYLOAD        "RED_LED_ON"
#define TRAFFIC_LIGHT_RED_OFF_PAYLOAD        "RED_LED_OFF"

#define TASK_SLEEP_1000MS (1000)
int g_lightStatus = -1;




// /< this is the callback function, set to the mqtt, and if any messages come, it will be called
// /< The payload here is the json string

/* traffic light:1.control module */



// 上报烟雾传感器数据到华为云
void ReportSmokeToCloud(uint32_t concentration, bool isAlarm)
{
    IoTProfileService service;
    IoTProfileKV property1, property2;
    
    printf("Reporting smoke data to cloud...\n");
    
    // 设置烟雾浓度属性
    memset_s(&property1, sizeof(property1), 0, sizeof(property1));
    property1.type = EN_IOT_DATATYPE_INT;
    property1.key = "SmokeConcentration";
    property1.iValue = concentration;
    
    // 设置报警状态属性
    memset_s(&property2, sizeof(property2), 0, sizeof(property2));
    property2.type = EN_IOT_DATATYPE_STRING;
    property2.key = "SmokeAlarm";
    property2.value = isAlarm ? "ALARM" : "NORMAL";
    
    // 设置服务
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "SmokeSensor";
    service.serviceProperty = &property1;
    property1.nxt = &property2;
    
    // 上报属性
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}

void ReportIRToCloud(bool isHumanDetected)
{
    IoTProfileService service;
    IoTProfileKV property;
    
    printf("Reporting IR data to cloud...\n");
    
    // 设置红外检测属性
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "HumanDetection";
    property.value = isHumanDetected ? "DETECTED" : "NONE";
    
    // 设置服务
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "IRSensor";
    service.serviceProperty = &property;
    
    // 上报属性
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}
// /< this is the demo main task entry,here we will set the wifi/cjson/mqtt ready ,and
// /< wait if any work to do in the while
static void DemoEntry(void)
{
    ConnectToHotspot();
  
    CJsonInit();
    IoTMain();
    
    TaskMsleep(3000); // 30000 = 3s连接华为云
/* 主动上报 */
    while (1) {
        // here you could add your own works here--we report the data to the IoTplatform
        TaskMsleep(TASK_SLEEP_1000MS);
        // know we report the data to the iot platform
        
    }
}

// This is the demo entry, we create a task here, and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 28
#define CN_IOT_TASK_NAME "IOTDEMO"
static void AppDemoIot(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();
    attr.name = "IOTDEMO";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE;
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[TrafficLight] Failed to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);