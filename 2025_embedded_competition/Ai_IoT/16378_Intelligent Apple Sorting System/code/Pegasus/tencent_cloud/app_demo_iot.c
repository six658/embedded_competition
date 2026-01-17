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

#include <hi_task.h>
#include <string.h>
#include <hi_wifi_api.h>
#include <hi_mux.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"

#include "uart_ex.h"
#include "robot_sg90_ex.h"
#include "lwip_tcp_ex_server.h"

#include "robot_action.h"

#include <cJSON.h>

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
#define ONE_SECOND                          (1000)
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
// #define WECHAT_SUBSCRIBE_LIGHT              "light"
#define WECHAT_SUBSCRIBE_LIGHT              "Iot_detect_status"
#define WECHAT_SUBSCRIBE_LIGHT_ON_STATE     "1"
#define WECHAT_SUBSCRIBE_LIGHT_OFF_STATE    "0"
// custome
#define WECHAT_SUBSCRIBE_RECORD              "Record"
#define WECHAT_SUBSCRIBE_ROBOTSTATUS         "RobotStatus"
#define WECHAT_SUBSCRIBE_ROBOT_ON_STATE     "1"
#define WECHAT_SUBSCRIBE_ROBOT_OFF_STATE    "0"
// #define WECHAT_SUBSCRIBE_LIGHT_ZERO_STATE    "0"
int g_ligthStatus = -1;
int record; // 记录任务上传的数据记录数
int robotstatus = -1; // 云端控制机器人启动 1:启动,0:待机
typedef void (*FnMsgCallBack)(hi_gpio_value val);

typedef struct FunctionCallback {
    hi_bool  stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack    msgCallBack;
}FunctionCallback;
FunctionCallback g_functinoCallback;

/* CPU Sleep time Set */
unsigned int iot_TaskMsleep(unsigned int ms)
{
    if (ms <= 0) {
        return HI_ERR_FAILURE;
    }
    return hi_sleep((hi_u32)ms);
}

static void  DeviceConfigInit(hi_gpio_value val)
{
    //这个io口被占用了
    IOT_LOG_DEBUG("===============HI_IO_NAME_GPIO_9 is============== %d \n", HI_IO_NAME_GPIO_9);
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO); // GPIO_9的功能设置为GPIO模式，即将其配置为普通的通用输入输出引脚。
    hi_gpio_set_dir(HI_GPIO_IDX_9, HI_GPIO_DIR_OUT); // GPIO_9的方向设置为输出模式，即将其配置为输出引脚。
    hi_gpio_set_ouput_val(HI_GPIO_IDX_9, val); // 置GPIO_9的输出值为val，其中val是作为函数参数传入的。
}

static int  DeviceMsgCallback(FnMsgCallBack msgCallBack)
{
    g_functinoCallback.msgCallBack = msgCallBack;
    return 0;
}

static void wechatControlDeviceMsg(hi_gpio_value val)
{
    DeviceConfigInit(val);
}

// < this is the callback function, set to the mqtt, and if any messages come, it will be called
// < The payload here is the json string
static void DemoMsgRcvCallBack(int qos, const char *topic, const char *payload)
{
    IOT_LOG_DEBUG("\n=========RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* 云端下发命令后，板端的操作处理 */
    // if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT) != NULL) { // 用于判断payload字符串中是否包含WECHAT_SUBSCRIBE_LIGHT子字符串。如果包含，则返回该子字符串在payload中的位置，否则返回NULL。
    //                                                         //如果strstr(payload, WECHAT_SUBSCRIBE_LIGHT)的结果不为NULL，即payload中包含WECHAT_SUBSCRIBE_LIGHT子字符串，则进入if语句的代码块。
    //     if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL) { // 继续判断payload字符串是否包含WECHAT_SUBSCRIBE_LIGHT_OFF_STATE子字符串。如果包含，则进入if语句的第一个分支
    //         IOT_LOG_DEBUG("\nHI_GPIO_VALUE1 is %d\n", HI_GPIO_VALUE1);
    //         wechatControlDeviceMsg(HI_GPIO_VALUE1);
    //         g_ligthStatus = HI_FALSE;
    //     } else {
    //         IOT_LOG_DEBUG("\nHI_GPIO_VALUE0 is %d\n", HI_GPIO_VALUE0);
    //         wechatControlDeviceMsg(HI_GPIO_VALUE0);
    //         g_ligthStatus = HI_TRUE;
    //     }
    // }

    // 1. 解析字符串为cJSON对象
    cJSON *root = cJSON_Parse(payload);
    if (root == NULL) {
        // 解析失败
        return;
    }

    // 2. 获取key为"RobotStatus"的值
    cJSON *itemA = cJSON_GetObjectItem(root, "RobotStatus");
    if (itemA && cJSON_IsNumber(itemA)) {
        int valueA = itemA->valueint;
        // 使用valueA
        IOT_LOG_DEBUG ("RobotStatus:%d\r\n", valueA);

        Tcprobotstatus = (valueA == 0) ? HI_FALSE : HI_TRUE;
        
    }

    // 3. 获取key为"Iot_detect_status"的值
    cJSON *itemB = cJSON_GetObjectItem(root, "Iot_detect_status");
    if (itemB && cJSON_IsNumber(itemB)) {
        int valueB = itemB->valueint;
        // 使用valueB
        IOT_LOG_DEBUG ("Iot_detect_status:%d\r\n", valueB);
        resetAction();

    }

    // 4. 释放cJSON对象
    cJSON_Delete(root);


    //将上传的记录条数进行清0
    /*if (strstr(payload, WECHAT_SUBSCRIBE_RECORD) != NULL)
    {
        record = 0;
    }
    if (strstr(payload, WECHAT_SUBSCRIBE_ROBOTSTATUS) != NULL)
    {
        if (strstr(payload, WECHAT_SUBSCRIBE_ROBOT_OFF_STATE) != NULL) { // 继续判断payload字符串是否包含WECHAT_SUBSCRIBE_LIGHT_OFF_STATE子字符串。如果包含，则进入if语句的第一个分支
            robotstatus = HI_FALSE;
        } else {
            robotstatus = HI_TRUE;
        }
        Tcprobotstatus = robotstatus;
    }*/
    
    return HI_NULL;
}

/* publish sample */
hi_void IotPublishSample(void)
{
    int Position_left_up = x_min;
    int Position_right_up = y_min;
    int Position_left_down = x_max;
    int Position_right_down = y_max;
    // char Iot_detect_status = 0;
    char Flag = tankflag;
    
    int Record = record;
    int GoodAppleCount = goodAppleCount;
    int BadAppleCount = badAppleCount;
    int HuangAppleBigCount = huangAppleBigCount;
    int HuangAppleSmallCount = huangAppleSmallCount;
    int HongAppleBigCount = hongAppleBigCount;
    int HongAppleSmallCount = hongAppleSmallCount;
    int GuoAppleBigCount = guoAppleBigCount;
    int GuoAppleSmallCount = guoAppleSmallCount;


    /* reported attribute */
    WeChatProfile weChatProfile = {
        .subscribeType = "type",
        .status.subState = "state",
        .status.subReport = "reported",
        .status.reportVersion = "version",
        .status.Token = "clientToken",
        /* report Flag */
        .reportAction.subFlag = "Flag",
        .reportAction.Flag = Flag, /* Flag */
        /* report Position_left_up */
        .reportAction.subPosition_left_up = "Position_left_up",
        .reportAction.Position_left_up = Position_left_up, /* Position_right_down */
        /* report Position_right_up */
        .reportAction.subPosition_right_up = "Position_right_up",
        .reportAction.Position_right_up = Position_right_up, /* Position_right_up */
        /* report Position_left_down */
        .reportAction.subPosition_left_down = "Position_left_down",
        .reportAction.Position_left_down = Position_left_down, /* Position_left_down */
        /* report Position_right_down */
        .reportAction.subPosition_right_down = "Position_right_down",
        .reportAction.Position_right_down = Position_right_down, /* Position_right_down */
        /* report Record */
        .reportAction.subRecord = "Record",
        .reportAction.Record = Record, /* Record */
        /* report GoodAppleCount */
        .reportAction.subGoodAppleCount = "GoodAppleCount",
        .reportAction.GoodAppleCount = GoodAppleCount, /* GoodAppleCount */
        /* report BadAppleCount */
        .reportAction.subBadAppleCount = "BadAppleCount",
        .reportAction.BadAppleCount = BadAppleCount, /* BadAppleCount */


        .reportAction.subHuangAppleBigCount = "HuangAppleBigCount", 
        .reportAction.HuangAppleBigCount = HuangAppleBigCount,/* HuangAppleBigCount */
        /* report HuangAppleBigCount */
        .reportAction.subHuangAppleSmallCount = "HuangAppleSmallCount",
        .reportAction.HuangAppleSmallCount = HuangAppleSmallCount,/*HuangAppleSmallCount*/
        /* report HuangAppleSmallCount */
        .reportAction.subHongAppleBigCount = "HongAppleBigCount",
        .reportAction.HongAppleBigCount = HongAppleBigCount,/*HongAppleBigCount*/
        /* report HongAppleBigCount */
        .reportAction.subHongAppleSmallCount = "HongAppleSmallCount",
        .reportAction.HongAppleSmallCount = HongAppleSmallCount,/*HongAppleSmallCount*/
        /* report HongAppleSmallCount */
        .reportAction.subGuoAppleBigCount = "GuoAppleBigCount",
        .reportAction.GuoAppleBigCount = GuoAppleBigCount,/*GuoAppleBigCount*/
        /* report GuoAppleBigCount */
        .reportAction.subGuoAppleSmallCount = "GuoAppleSmallCount",
        .reportAction.GuoAppleSmallCount = GuoAppleSmallCount,/*GuoAppleSmallCount*/



    };

    /* report Iot_detect_status */
    if (g_ligthStatus == HI_TRUE) {
        weChatProfile.reportAction.subIot_detect_status = "Iot_detect_status";
        weChatProfile.reportAction.Iot_detect_status = 1; /* 1: light on */
    } else if (g_ligthStatus == HI_FALSE) {
        weChatProfile.reportAction.subIot_detect_status = "Iot_detect_status";
        weChatProfile.reportAction.Iot_detect_status = 0; /* 0: light off */
    } else {
        weChatProfile.reportAction.subIot_detect_status = "Iot_detect_status";
        weChatProfile.reportAction.Iot_detect_status = 0; /* 0: light off */
    }
    /* report RobotStatus */
    if (robotstatus == HI_TRUE) {
        weChatProfile.reportAction.subRoboStatus = "RobotStatus";
        weChatProfile.reportAction.RobotStatus = 1; /* 1: robot on */
    } else if (robotstatus == HI_FALSE) {
        weChatProfile.reportAction.subRoboStatus = "RobotStatus";
        weChatProfile.reportAction.RobotStatus = 0; /* 0: robot off */
    } else {
        weChatProfile.reportAction.subRoboStatus = "RobotStatus";
        weChatProfile.reportAction.RobotStatus = 0; /* 0: robot off */
    }
    /* profile report */
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}

// < this is the demo main task entry,here we will set the wifi/cjson/mqtt ready and
// < wait if any work to do in the while
static hi_void *DemoEntry(const char *arg)
{
    WifiStaReadyWait();
    cJsonInit();
    IoTMain();
    /* 云端下发回调 */
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    /* 主动上报 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) {
        /* 用户可以在这调用发布函数进行发布，需要用户自己写调用函数 */
        IotPublishSample(); // 发布例程
        record++;
        iot_TaskMsleep(ONE_SECOND); // 每秒发布一次
#endif
        iot_TaskMsleep(ONE_SECOND);
    }
    return NULL;
}

// < This is the demo entry, we create a task here,
// and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 25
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
        printf("[mqtt] Falied to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);