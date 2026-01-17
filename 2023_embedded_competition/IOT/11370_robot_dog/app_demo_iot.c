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
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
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
#include "pca9685.h"
#include "iot_i2c.h"


/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMAND_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */
#define TRAFFIC_LIGHT_CMD_CONTROL_MODE       "ControlModule"
#define ARM_UP                               "armup"
#define ARM_DOWN                             "armdown"
#define ARM_FORWARD                          "armforward"
#define ARM_BACKWARD                         "armbackward"
#define ARM_CATCH                            "armcatch"
#define ARM_LOOSE                            "armloose"
#define ARM_TURNLEFT                         "armturnleft"
#define ARM_TURNRIGHT                        "armturnright"
#define STANDUP                              "standup"
#define STEP                                 "step"
#define WALK                                 "walk"
#define TASK_SLEEP_1000MS (1000)


int g_lightStatus = -1;
int angle[15]={90,90,90,0,65,95,95,75,125,55,130,40};
void RedLedInit(void)
{
    
    IoSetFunc(IOT_IO_NAME_GPIO_10, IOT_IO_FUNC_GPIO_10_I2C0_SDA);
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_I2C0_SCL);
    IoTI2cInit(0, 400000);
    PCA9685_Init(50,180);
    PCA9685_setPWM(0,0,2048);
    PCA9685_setPWM(1,0,2048);
    PCA9685_setPWM(2,0,2048);
    PCA9685_setPWM(3,0,2048);
    PCA9685_setPWM(4,0,2048);
    PCA9685_setPWM(5,0,2048);
    PCA9685_setPWM(6,0,2048);
    PCA9685_setPWM(7,0,2048);
    PCA9685_setPWM(8,0,2048);
    PCA9685_setPWM(9,0,2048);
    PCA9685_setPWM(10,0,2048);
    PCA9685_setPWM(11,0,2048);
    PCA9685_setPWM(12,0,2048);
    PCA9685_setPWM(13,0,2048);
    PCA9685_setPWM(14,0,2048);
    PCA9685_setPWM(15,0,2048);
}
//walk
void Walk(void){
        setAngle(4,130);
        usleep(100000);
        setAngle(4,90);
        setAngle(7,50);
        
       
        usleep(100000);
        setAngle(7,90);
        setAngle(5,50);
        
        usleep(100000);
        setAngle(5,90);
        setAngle(6,130);
        usleep(100000);
        setAngle(6,90);
        usleep(100000);
}
//step
void stepInit(void)
{
    setAngle(8,angle[8]-20);
    setAngle(9,angle[9]+10);
    setAngle(10,angle[10]-15);
    setAngle(11,angle[11]+15);
    setAngle(4,angle[4]);
    setAngle(7,angle[7]);
    setAngle(5,angle[5]);
    setAngle(6,angle[6]);
}

void stepstart(void)
{
        setAngle(4,angle[4]+40);
        setAngle(7,angle[7]-40);
        usleep(200000);
        setAngle(4,angle[4]);
        setAngle(7,angle[7]);
        
        setAngle(5,angle[5]-40);
        setAngle(6,angle[6]+40);
        usleep(200000);
        setAngle(5,angle[5]);
        setAngle(6,angle[6]);
        
}
void Standup(void)
{
    setAngle(6,angle[6]);
    setAngle(7,angle[7]);
    usleep(500);
    setAngle(5,angle[5]);
    setAngle(4,angle[4]);
    usleep(500);
    setAngle(8,angle[8]);
    setAngle(9,angle[9]);
    usleep(500);
    setAngle(10,angle[10]);
    setAngle(11,angle[11]);
    usleep(500);
    setAngle(6,angle[6]);
    setAngle(7,angle[7]);
    usleep(500);
    setAngle(5,angle[5]);
    setAngle(4,angle[4]);
    
}
//machine arm control
void ArmCatch(void)
{
   
    angle[2]=angle[2]-20;
    
    setAngle( 2,angle[2]);
}
void ArmLoose(void)
{
   
    angle[2]=angle[2]+20;
    
    setAngle( 2,angle[2]);
}
void ArmTurnLeft(void)
{
    setAngle( 3,180);
}
void ArmTurnRight(void)
{
    setAngle(3,0);
}
//arm up
void ArmUp(void)
{ 
    PCA9685_setPWM(0,0,2048);
    if(angle[0]<180)
    {
    angle[0]=angle[0]+20;
    }
    setAngle(0,angle[0]);
    usleep(10000);
    PCA9685_setPWM(1,0,0);
}
// arm down
void ArmDown(void)
{
    PCA9685_setPWM(0,0,2048);
    if(angle[0]>20)
    {
    angle[0]=angle[0]-20;
    }
    setAngle( 0,angle[1]);
    usleep(10000);
    PCA9685_setPWM(1,0,0);
}
void ArmBackward(void)
{
    PCA9685_setPWM(1,0,2048);
    if(angle[1]>20)
    {
    angle[1]=angle[1]-20;
    }
    setAngle(1,angle[1]);
    usleep(10000);
    PCA9685_setPWM(0,0,0);
}
void ArmForward(void)
{
    PCA9685_setPWM(1,0,2048);
    if(angle[1]<180)
    {
    angle[1]=angle[1]+20;
    }
    setAngle( 1,angle[1]);
    usleep(10000);
    PCA9685_setPWM(0,0,0);
}
static void TrafficLightMsgRcvCallBack(char *payload)
{
    printf("PAYLOAD:%s\r\n", payload);
    if (strstr(payload, TRAFFIC_LIGHT_CMD_CONTROL_MODE) != NULL) {
        if (strstr(payload, ARM_UP) != NULL) { 
            ArmUp();
           
        } else if (strstr(payload, ARM_DOWN) != NULL) {
            ArmDown();    
        }else if (strstr(payload, ARM_FORWARD) != NULL) {
            ArmForward();    
        }else if (strstr(payload, ARM_BACKWARD) != NULL) {
            ArmBackward();    
        }else if (strstr(payload, STEP) != NULL) {
            stepInit();
            usleep(1000000);
            for(int a=1;a<50;a++){
            stepstart();    }
        }else if (strstr(payload, ARM_CATCH) != NULL) {
            ArmCatch();    
        }else if (strstr(payload, ARM_LOOSE) != NULL) {
            ArmLoose();    
        }else if (strstr(payload, ARM_TURNLEFT) != NULL) {
            ArmTurnLeft();    
        } else if (strstr(payload, ARM_TURNRIGHT) != NULL) {
            ArmTurnRight();    
        }else if (strstr(payload, STANDUP) != NULL) {
            Standup();    
        }else if (strstr(payload, WALK) != NULL) {
            for(int a=1;a<10;a++){
            Walk();    }
                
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
    property.key = "ControlModule";
    if (g_lightStatus == 0) {
        property.value = "RED_LED_ON";
    } else {
        property.value = "RED_LED_OFF";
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
    RedLedInit();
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