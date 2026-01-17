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
#include <app_demo_uart.h>
#include <hisignalling_protocol.h>

#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "stdio.h"

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT            
#define ONE_SECOND                          (100)
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
#define WECHAT_SUBSCRIBE_LIGHT              "light"
#define WECHAT_SUBSCRIBE_LIGHT_ON_STATE     "1"
#define WECHAT_SUBSCRIBE_LIGHT_OFF_STATE    "0"

uint32_t pre_x1 ;
uint32_t pre_y1 ;
uint32_t pre_x2 ;
uint32_t pre_y2 ;


int g_ligthStatus = -1;
typedef void (*FnMsgCallBack)(hi_gpio_value val);

typedef struct FunctionCallback {
    hi_bool  stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack    msgCallBack;
}FunctionCallback;
FunctionCallback g_functinoCallback;


void save_as_pre(uint32_t x1,uint32_t y1,uint32_t x2,uint32_t y2){
    pre_x1=x1;
    pre_y1=y1;
    pre_x2=x2;
    pre_y2=y2;
}

hi_bool area_increasing(uint32_t x1,uint32_t y1,uint32_t x2,uint32_t y2,uint32_t* app_dir){
    int pre_area= (pre_x2-pre_x1)*(pre_y2-pre_y1) ;
    int cur_area= (x2-x1)*(y2-y1);
    if (cur_area>pre_area){
        if((x1+x2)>1280){
            *app_dir=1;//left 1
            if(cur_area>70000){
                *app_dir=5;
            }
        }
        else if((x1+x2)<640){
            *app_dir=2;//right 2
            if(cur_area>70000){
                *app_dir=4;
            }
        }
        else{
            *app_dir=0;//straight 0
            if(cur_area>60000){
                *app_dir=6;
            }
        }
        return HI_TRUE;
    }
    else{
        return HI_FALSE;
    }
}






/* CPU Sleep time Set */
unsigned int TaskMsleep(unsigned int ms)
{
    if (ms <= 0) {
        return HI_ERR_FAILURE;
    }
    return hi_sleep((hi_u32)ms);
}

static void DeviceConfigInit(hi_gpio_value val)
{
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO);
    hi_gpio_set_dir(HI_GPIO_IDX_9, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(HI_GPIO_IDX_9, val);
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
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* 云端下发命令后，板端的操作处理 */
    if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT) != NULL) {
        if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL) {
            wechatControlDeviceMsg(HI_GPIO_VALUE1);
            g_ligthStatus = HI_FALSE;
        } else {
            wechatControlDeviceMsg(HI_GPIO_VALUE0);
            g_ligthStatus = HI_TRUE;
        }
    }
    return HI_NULL;
}



/* publish sample */
hi_void IotPublishSample(void)
{
    hi_u8 *buf=GetUartReceiveMsg();
    // hi_u8 buf[12] = {0};
    // hi_u32 len=GetUartConfig(UART_RECVIVE_LEN);
    uint32_t x1 ;
    uint32_t y1 ;
    uint32_t x2 ;
    uint32_t y2 ;
    uint32_t app_dir=3;
    hi_bool approch;
    if(buf[2]!=0){
        x1 = (buf[3]<<8)+buf[4];
        y1 = (buf[5]<<8)+buf[6];
        x2 = (buf[7]<<8)+buf[8];
        y2 = (buf[9]<<8)+buf[10];
        approch=area_increasing(x1,y1,x2,y2,&app_dir);
        save_as_pre(x1,y1,x2,y2);
    }
    else{
        approch=HI_FALSE;
    }
    uint32_t Loc[4]={x1,y1,x2,y2};
    
    /* reported attribute */
    WeChatProfile weChatProfile = {
        .subscribeType = "type",
        .status.subState = "state",
        .status.subReport = "reported",
        .status.reportVersion = "version",
        .status.Token = "clientToken",
        .reportAction.subDeviceLotionx1 = "X1",
        .reportAction.x1 = x1,
        .reportAction.subDeviceLotiony1 = "Y1",
        .reportAction.y1 = y1,
        .reportAction.subDeviceLotionx2 = "X2",
        .reportAction.x2 = x2,
        .reportAction.subDeviceLotiony2 = "Y2",
        .reportAction.y2 = y2,
        .reportAction.subDeviceDetection = "Detection",
        .reportAction.subDeviceapp_direction = "App_direction"
    };
    printf("app_dir:%d",app_dir);
    if(approch=HI_TRUE){
        switch (app_dir)
        {
        case 1:
            weChatProfile.reportAction.app_direciton=8;//left
            break;
        case 2:
            weChatProfile.reportAction.app_direciton=6;//right
            break;
        case 0:
            weChatProfile.reportAction.app_direciton=7;//straight
            break;
        case 4:
            weChatProfile.reportAction.app_direciton=5;//left-far
            break;
        case 5:
            weChatProfile.reportAction.app_direciton=2;//right-far
            break;
        case 6:
            weChatProfile.reportAction.app_direciton=3;//midddle
        default:
            weChatProfile.reportAction.app_direciton=1;//no approuch
            break;
        }
    }
    else{
        weChatProfile.reportAction.app_direciton=1;//no approuch
    }


    switch (buf[2])
    {
    case 5:
        weChatProfile.reportAction.detection=1;
        break;
    case 7:
        weChatProfile.reportAction.detection=1;
        break;
    case 8:
        weChatProfile.reportAction.detection=1;
        break;
    default:
        weChatProfile.reportAction.detection=0;
        break;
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
#endif
        TaskMsleep(ONE_SECOND);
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