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
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifi_connecter.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "app_demo_mq2.h"
#include "app_demo_aht20.h"
#include "iot_errno.h"
#include "sim900a.h"

extern Mq2SensorDef combGas;
/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */
#define IOT_GPIO_INDEX_10 10
#define IOT_GPIO_INDEX_11 11
#define IOT_GPIO_INDEX_12 12
#define IOT_DHT11_CMD_PAYLOAD "LED"
#define IOT_LED_VALUE_CMD_ON "ON"
#define IOT_LED_VALUE_CMD_OFF "OFF"


#define TASK_SLEEP_1000MS (500)

void GpioControl(unsigned int id, IotGpioDir dir, IotGpioValue  gpioVal,
                 unsigned char val)
{
    IoSetFunc(id, val);
    IoTGpioSetDir(id, dir);
    IoTGpioSetOutputVal(id, gpioVal);
}
static void MsgRcvCallBack(char *payload)
{
    IOT_LOG_DEBUG("PAYLOAD:%s\r\n", payload);
    if (strstr(payload, IOT_DHT11_CMD_PAYLOAD) != NULL) {
        if (strstr(payload,  IOT_LED_VALUE_CMD_ON ) != NULL) { 
            GpioControl(IOT_GPIO_INDEX_10, IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE1,IOT_IO_FUNC_GPIO_10_GPIO);
        }
          else if(strstr(payload,  IOT_LED_VALUE_CMD_OFF ) != NULL) { 
            GpioControl(IOT_GPIO_INDEX_10, IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0,IOT_IO_FUNC_GPIO_10_GPIO);
        }
    }
}
static void DemoMsgRcvCallBack(int qos, const char *topic, char *payload)//事件
{
    const char *requesID;
    char *tmp;
    IoTCmdResp resp;
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* app 下发的操作 */
    MsgRcvCallBack(payload);
    tmp = strstr(topic, CN_COMMADN_INDEX);
    if (tmp != NULL) {
        // /< now you could deal your own works here --THE COMMAND FROM THE PLATFORM
        // /< now er roport the command execute result to the platform
        requesID = tmp + strlen(CN_COMMADN_INDEX);
        resp.requestID = requesID;
        resp.respName = NULL;
        resp.retCode = 0;   ////< which means 0 success and others failed
        resp.paras = NULL;
        (void)IoTProfileCmdResp(CONFIG_DEVICE_PWD, &resp);
    }
    return;
}
extern uint32_t Status_posture; //姿态标志位
hi_void IotPublish(void) //发布函数
{
    IoTProfileService service;
    IoTProfileKV property;
    /*上传温度值*/
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "temperature";
    property.iValue = GetAhtSensorValue(AHT_TEMPERATURE);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "services";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if(property.iValue>=40)
    {
         //sim_call();
    }

    /*上传湿度值*/
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "humidity";
    property.iValue =GetAhtSensorValue(AHT_HUMIDITY);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "services";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
     if(property.iValue>=75)
    {
        //sim_call();
    }

    /*上传mq2值*/
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "mq2";
    property.iValue = GetCombuSensorValue();
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "services";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    //printf("sendmassage\r\n");
      if(property.iValue>=150000)
    {
        //sim_call();
    }
    
    /*上传status值*/
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "status";
    property.iValue = Status_posture;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "services";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    printf("sendmassage\r\n");
    
}

static void *DemoEntry(const char *arg)
{
    hi_watchdog_disable();
    WifiStaReadyWait();
    CJsonInit();
    printf("cJsonInit init \r\n");
    IoTMain();
    IoTSetMsgCallback(DemoMsgRcvCallBack);
/* 主动上报 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) {
        // /< here you could add your own works here--we report the data to the IoTplatform
        hi_sleep(TASK_SLEEP_1000MS);
        IotPublish(); // 发布例程
        hi_sleep(TASK_SLEEP_1000MS);
        // /< now we report the data to the iot platform
        
        hi_sleep(TASK_SLEEP_1000MS);
    }
#endif
}

///< This is the demo entry, we create a task here, and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 28
#define CN_IOT_TASK_NAME "IOTDEMO"
static void AppDemoIot(void)
{
    osThreadAttr_t attr;
    // IoTWatchDogDisable();

    attr.name = "IOTDEMO";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE;
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[TrafficLight] Falied to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);