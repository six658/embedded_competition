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
#include <unistd.h>

#include "iot_pwm.h"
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

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMAND_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */
#define TRAFFIC_LIGHT_CMD_CONTROL_MODE      "Store"
#define TRAFFIC_LIGHT_RED_ON_PAYLOAD        "Fruit"
#define TRAFFIC_LIGHT_RED_OFF_PAYLOAD        "book"
#define IOT_PWM_PORT_PWM0   0
#define IOT_PWM_PORT_PWM1   1
#define IOT_PWM_PORT_PWM2   2
#define IOT_PWM_PORT_PWM3   3
#define IOT_FREQ            65535
#define IOT_DUTY            50

#define TASK_SLEEP_1000MS (1000)
int g_lightStatus = -1;

void LeftWheelForword(void)
{
    IoTPwmStart(IOT_PWM_PORT_PWM2, IOT_DUTY, IOT_FREQ);
}

void LeftWheelBackword(void)
{
    IoTPwmStart(IOT_PWM_PORT_PWM3, IOT_DUTY, IOT_FREQ);
}

void LeftWheelStop(void)
{
    IoTPwmStop(IOT_PWM_PORT_PWM2);
    IoTPwmStop(IOT_PWM_PORT_PWM3);
}

void RightWheelForword(void)
{
    IoTPwmStart(IOT_PWM_PORT_PWM1, IOT_DUTY, IOT_FREQ);
}

void RightWheelBackword(void)
{
    IoTPwmStart(IOT_PWM_PORT_PWM0, IOT_DUTY, IOT_FREQ);
}

void RightWheelStop(void)
{
    IoTPwmStop(IOT_PWM_PORT_PWM0);
    IoTPwmStop(IOT_PWM_PORT_PWM1);
}

void GA12N20Init(void)
{
    // 左电机GPIO5,GPIO6初始化 Initialization of left motor GPIO5 and GPIO6
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    // 右电机GPIO9, GPIO10初始化 Right motor GPIO9, GPIO10 initialization
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    IoTGpioInit(IOT_IO_NAME_GPIO_10);

    // 设置GPIO5的管脚复用关系为PWM2输出 Set the pin multiplexing relationship of GPIO5 to PWM2 output
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_PWM2_OUT);
    // 设置GPIO6的管脚复用关系为PWM3输出 Set the pin multiplexing relationship of GPIO6 to PWM3 output
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_PWM3_OUT);
    // 设置GPIO9的管脚复用关系为PWM0输出 Set the pin multiplexing relationship of GPIO9 to PWM0 output
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_PWM0_OUT);
    // 设置GPIO10的管脚复用关系为PWM01输出 Set the pin multiplexing relationship of GPIO10 to PWM01 output
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_PWM1_OUT);

    // GPIO5方向设置为输出 GPIO5 direction set to output
    IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_OUT);
    // GPIO6方向设置为输出 GPIO6 direction set to output
    IoTGpioSetDir(IOT_IO_NAME_GPIO_6, IOT_GPIO_DIR_OUT);
    // GPIO9方向设置为输出 GPIO9 direction set to output
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);
    // GPIO10方向设置为输出 GPIO10 direction set to output
    IoTGpioSetDir(IOT_IO_NAME_GPIO_10, IOT_GPIO_DIR_OUT);
    // 初始化PWM2 Initialize PWM2
    IoTPwmInit(IOT_PWM_PORT_PWM2);
    // 初始化PWM3 Initialize PWM3
    IoTPwmInit(IOT_PWM_PORT_PWM3);
    // 初始化PWM0 Initialize PWM0
    IoTPwmInit(IOT_PWM_PORT_PWM0);
    // 初始化PWM1 Initialize PWM1
    IoTPwmInit(IOT_PWM_PORT_PWM1);
    // 先使两个电机处于停止状态 motors stop
    RightWheelStop();
    LeftWheelStop();
}

void RedLight(void)
{   for(int i = 1;i<=20;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    
    LeftWheelStop();
    RightWheelStop();
    TaskMsleep(1500);
   
    RightWheelForword();
    LeftWheelStop();
    TaskMsleep(600);
    for(int i = 1;i<=10;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    LeftWheelStop();
    RightWheelStop();

    
    g_lightStatus = 0;
}

void water(void)
{   for(int i = 1;i<=40;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    
    LeftWheelStop();
    RightWheelStop();
    TaskMsleep(1500);
    RightWheelForword();
    LeftWheelStop();
    TaskMsleep(550);
    for(int i = 1;i<=10;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    LeftWheelStop();
    RightWheelStop();
   g_lightStatus = 2;
}


void Bread(void)
{   for(int i = 1;i<=60;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    LeftWheelStop();
    RightWheelStop();
    g_lightStatus = 1;
}

void paper(void)
{   for(int i = 1;i<=40;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    
    LeftWheelStop();
    RightWheelStop();
    TaskMsleep(1500);
    LefttWheelForword();
    RightWheelStop();
    TaskMsleep(550);
    for(int i = 1;i<=20;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    LeftWheelStop();
    RightWheelStop();
    TaskMsleep(1000);
    LefttWheelForword();
    RightWheelStop();
    TaskMsleep(550);
    for(int i = 1;i<=40;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    LeftWheelStop();
    RightWheelStop();
    g_lightStatus = 3;
}


void drink(void)
{   for(int i = 1;i<=20;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    
    LeftWheelStop();
    RightWheelStop();
    TaskMsleep(1500);
    LefttWheelForword();
    RightWheelStop();
    TaskMsleep(550);
    for(int i = 1;i<=20;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    LeftWheelStop();
    RightWheelStop();
    TaskMsleep(1000);
    LefttWheelForword();
    RightWheelStop();
    TaskMsleep(550);
    for(int i = 1;i<=20;i++){
    LeftWheelForword();
    RightWheelForword();
    TaskMsleep(100);
    }
    LeftWheelStop();
    RightWheelStop();
    g_lightStatus = 4;
}
void RedOff(void)
{
    LeftWheelStop();
    // 实现右电机向前转动 The right motor rotates forward
    RightWheelStop();
    g_lightStatus = 5;
}

static void TrafficLightMsgRcvCallBack(char *payload)
{
    printf("PAYLOAD:%s\r\n", payload);
    if (strstr(payload, TRAFFIC_LIGHT_CMD_CONTROL_MODE) != NULL) {
        if (strstr(payload, TRAFFIC_LIGHT_RED_ON_PAYLOAD) != NULL) { // RED LED
            RedLight();
        } else if (strstr(payload, TRAFFIC_LIGHT_RED_OFF_PAYLOAD) != NULL) {
            RedOff();
        }
    }
}

// /< this is the callback function, set to the mqtt, and if any messages come, it will be called
// /< The payload here is the json string
static void DemoMsgRcvCallBack(int qos, char *topic, char *payload)
{
    const char *requesID;
    char *tmp;
    IoTCmdResp resp;
    printf("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* app 下发的操作 */
    TrafficLightMsgRcvCallBack(payload);
    tmp = strstr(topic, CN_COMMAND_INDEX);
    if (tmp != NULL) {
        // /< now you could deal your own works here --THE COMMAND FROM THE PLATFORM
        // /< now er roport the command execute result to the platform
        requesID = tmp + strlen(CN_COMMAND_INDEX);
        resp.requestID = requesID;
        resp.respName = NULL;
        resp.retCode = 0;   ////< which means 0 success and others failed
        resp.paras = NULL;
        (void)IoTProfileCmdResp(CONFIG_DEVICE_PWD, &resp);
    }
}

/* traffic light:1.control module */
void IotPublishSample(void)
{
    IoTProfileService service;
    IoTProfileKV property;
    printf("traffic light:control module\r\n");
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "ControlStore";
    if (g_lightStatus == 0) {
        property.value = "Fruit";
    } else if(g_lightStatus = 1)
    {
        property.value = "Bread";
    }
    else if(g_lightStatus = 2)
    {
        property.value = "book";
    }
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}

// /< this is the demo main task entry,here we will set the wifi/cjson/mqtt ready ,and
// /< wait if any work to do in the while
static void DemoEntry(void)
{
    ConnectToHotspot();
    GA12N20Init();
    CJsonInit();
    IoTMain();
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    TaskMsleep(30000); // 30000 = 3s连接华为云
/* 主动上报 */
    while (1) {
        // here you could add your own works here--we report the data to the IoTplatform
        TaskMsleep(TASK_SLEEP_1000MS);
        // know we report the data to the iot platform
        IotPublishSample();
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