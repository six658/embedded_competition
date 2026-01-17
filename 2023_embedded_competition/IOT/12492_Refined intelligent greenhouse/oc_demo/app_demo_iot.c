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

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMAND_INDEX "commands/request_id="
/* oc report HiSpark attribute */
#define TRAFFIC_LIGHT_CMD_CONTROL_MODE "ControlModule"
#define TRAFFIC_LIGHT_RED_ON_PAYLOAD "RED_LED_ON"
#define TRAFFIC_LIGHT_RED_OFF_PAYLOAD "RED_LED_OFF"

#define Green_House_SetMoistureThreshold "SetMoistureThreshold"
#define Green_House_SetLuxThreshold "SetLuxThreshold"
#define Green_House_SetTempThreshold "SetTempThreshold"

#define TASK_SLEEP_1000MS (1000)
int g_lightStatus = -1;

extern moisture_value;
extern float temp_value;
extern float humidity_value;
extern float lux;
// int moisture_value;
// double temp_value;
// double humidity_value;
// double lux;

int moisture_threshold;
float lux_threshold;
float temp_threshold=40.0;
int test = 0;

void RedLedInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_9);
    // 设置GPIO9的管脚复用关系为GPIO
    IoSetFunc(IOT_IO_NAME_GPIO_9, IOT_IO_FUNC_GPIO_9_GPIO);
    // GPIO方向设置为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_9, IOT_GPIO_DIR_OUT);
}

void RedLight(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE1);
    g_lightStatus = 0;
}

void RedOff(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_9, IOT_GPIO_VALUE0);
    g_lightStatus = 1;
}

static void TrafficLightMsgRcvCallBack(char *payload)
{
    printf("PAYLOAD:%s\r\n", payload);
    if (strstr(payload, TRAFFIC_LIGHT_CMD_CONTROL_MODE) != NULL)
    {
        if (strstr(payload, TRAFFIC_LIGHT_RED_ON_PAYLOAD) != NULL)
        { // RED LED
            RedLight();
        }
        else if (strstr(payload, TRAFFIC_LIGHT_RED_OFF_PAYLOAD) != NULL)
        {
            RedOff();
        }
    }
}
static double GetThreshold(char *payload, char *target)
{
    printf("@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@@\n");
    double res = 0;
    int mode = 0;
    int size = strlen(payload);
    int len = strlen(target);
    printf("size:\n");
    printf("%d\n", size);
    int p1, p2 = 0, flag = 0;
    for (int i = 0; i < size; i++)
    {
        if (payload[i] == target[p2])
        {
            p1 = i + 1;
            p2++;
            while (1)
            {
                if (p2 == len)
                {
                    p1 += 2;
                    while (payload[p1] != '}')
                    {
                        if (payload[p1] == '.')
                        {
                            mode = 10;
                            p1++;
                            continue;
                        }
                        if (mode == 0)
                        {
                            res *= 10;
                            printf("payload[p1]:%c\n", payload[p1]);
                            res += payload[p1++] - '0';
                        }
                        else
                        {
                            res += ((double)(payload[p1++] - '0')) / (double)mode;
                            mode *= 10;
                        }
                    }
                    printf("res:%f\n", res);
                    return res;
                }
                if (payload[p1] == target[p2])
                {
                    p1++;
                    p2++;
                    continue;
                }
                break;
            }
            p2 = 0;
        }
    }
    printf("#############################################################################\n");
}

static void GreenHouse_MsgRcvCallBack(char *payload)
{
    printf("PAYLOAD:%s\r\n", payload);
    char *target1 = "moisture_threshold";
    char *target2 = "lux_threshold";
    char *target3 = "temp_threshold";
    if (strstr(payload, Green_House_SetMoistureThreshold) != NULL)
    {
        moisture_threshold = GetThreshold(payload, target1);
        printf("moisture_threshold:%d\n", moisture_threshold);
    }
    else if (strstr(payload, Green_House_SetLuxThreshold) != NULL)
    {
        lux_threshold = GetThreshold(payload, target2);
        printf("lux_threshold:%f\n", lux_threshold);
    }
    else if (strstr(payload, Green_House_SetTempThreshold) != NULL)
    {
        temp_threshold = GetThreshold(payload, target3);
        printf("temp_threshold:%f\n", temp_threshold);
    }
    else
    {
        printf("匹配失败辣\n");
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
    // TrafficLightMsgRcvCallBack(payload);
    GreenHouse_MsgRcvCallBack(payload);
    tmp = strstr(topic, CN_COMMAND_INDEX);
    if (tmp != NULL)
    {
        // /< now you could deal your own works here --THE COMMAND FROM THE PLATFORM
        // /< now er roport the command execute result to the platform
        requesID = tmp + strlen(CN_COMMAND_INDEX);
        resp.requestID = requesID;
        resp.respName = NULL;
        resp.retCode = 0; ////< which means 0 success and others failed
        resp.paras = NULL;
        (void)IoTProfileCmdResp(CONFIG_DEVICE_PWD, &resp);
    }
}

static char *Int2String(int num, char *str) // 10进制
{
    int i = 0;   // 指示填充str
    if (num < 0) // 如果num为负数，将num变正
    {
        num = -num;
        str[i++] = '-';
    }
    // 转换
    do
    {
        str[i++] = num % 10 + 48; // 取num最低位 字符0~9的ASCII码是48~57；简单来说数字0+48=48，ASCII码对应字符'0'
        num /= 10;                // 去掉最低位
    } while (num);                // num不为0继续循环

    str[i] = '\0';

    // 确定开始调整的位置
    int j = 0;
    if (str[0] == '-') // 如果有负号，负号不用调整
    {
        j = 1; // 从第二位开始调整
        ++i;   // 由于有负号，所以交换的对称轴也要后移1位
    }
    // 对称交换
    for (; j < i / 2; j++)
    {
        // 对称交换两端的值 其实就是省下中间变量交换a+b的值：a=a+b;b=a-b;a=a-b;
        str[j] = str[j] + str[i - 1 - j];
        str[i - 1 - j] = str[j] - str[i - 1 - j];
        str[j] = str[j] - str[i - 1 - j];
    }

    return str; // 返回转换后的值
}
static void Double2String(double num, char *str)
{
    sprintf(str, "%f", num);
    printf("Double To String:%s\n", str);
}
static void Float2String(float num, char *str)
{
    // double tmp=(double)num;
    sprintf(str, "%f", num);
    printf("**********Float num:%f\n", num);
    printf("Float To String:%s\n", str);
}
void Greenhouse_IotPublish(void)
{
    IoTProfileService service1, service2, service3, service4;
    IoTProfileKV property1, property2, property3, property4;

    // printf("test:%d\n", test);
    // moisture_value = test;
    // temp_value = (double)test+0.123;
    // humidity_value = (double)test+0.456;
    // lux = (double)test+0.789;

    //************************************moisture_value**************************
    printf("Greenhouses:moisture_value\n");
    char str_moisture_value[16] = {0};
    Int2String(moisture_value, str_moisture_value);
    printf("str_moisture_value:%s\n", str_moisture_value);
    memset_s(&property1, sizeof(property1), 0, sizeof(property1));
    property1.type = EN_IOT_DATATYPE_STRING;
    property1.key = "moisture_value";
    property1.value = str_moisture_value;
    memset_s(&service1, sizeof(service1), 0, sizeof(service1));
    service1.serviceID = "Greenhouses";
    service1.serviceProperty = &property1;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service1);
    //************************************temp_value**************************
    printf("Greenhouses:temp_value%f\n",temp_value);
    char str_temp_value[32] = {0};
    Float2String(temp_value, str_temp_value);
    printf("str_temp_value:%s\n", str_temp_value);
    memset_s(&property2, sizeof(property2), 0, sizeof(property2));
    property2.type = EN_IOT_DATATYPE_STRING;
    property2.key = "temp_value";
    property2.value = str_temp_value;
    memset_s(&service2, sizeof(service2), 0, sizeof(service2));
    service2.serviceID = "Greenhouses";
    service2.serviceProperty = &property2;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service2);
    //************************************humidity_value**************************
    printf("Greenhouses:humidity_value\n");
    char str_humidity_value[32] = {0};
    Float2String(humidity_value, str_humidity_value);
    printf("str_humidity_value:%s\n", str_humidity_value);
    memset_s(&property3, sizeof(property3), 0, sizeof(property3));
    property3.type = EN_IOT_DATATYPE_STRING;
    property3.key = "humidity_value";
    property3.value = str_humidity_value;
    memset_s(&service3, sizeof(service3), 0, sizeof(service3));
    service3.serviceID = "Greenhouses";
    service3.serviceProperty = &property3;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service3);
    //************************************lux**************************
    printf("Greenhouses:lux\n");
    char str_lux[32] = {0};
    Float2String(lux, str_lux);
    printf("str_lux:%s\n", str_lux);
    memset_s(&property4, sizeof(property4), 0, sizeof(property4));
    property4.type = EN_IOT_DATATYPE_STRING;
    property4.key = "lux";
    property4.value = str_lux;
    memset_s(&service4, sizeof(service4), 0, sizeof(service4));
    service4.serviceID = "Greenhouses";
    service4.serviceProperty = &property4;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service4);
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
    if (g_lightStatus == 0)
    {
        property.value = "RED_LED_ON";
    }
    else
    {
        property.value = "RED_LED_OFF";
    }
    property.iValue = test;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
}
// /< this is the demo main task entry,here we will set the wifi/cjson/mqtt ready ,and
// /< wait if any work to do in the while
static void DemoEntry(void)
{
    ConnectToHotspot();
    //RedLedInit();
    CJsonInit();
    IoTMain();
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    TaskMsleep(30000); // 30000 = 3s连接华为云
                       /* 主动上报 */
    while (1)
    {
        // here you could add your own works here--we report the data to the IoTplatform
        TaskMsleep(TASK_SLEEP_1000MS);
        test = test + 1;
        if (test >= 100)
        {
            test = 0;
        }
        printf("test:%d\n", test);
        // know we report the data to the iot platform
        // IotPublishSample();
        Greenhouse_IotPublish();
    }
}

// This is the demo entry, we create a task here, and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE 0x1000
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

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL)
    {
        printf("[TrafficLight] Failed to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);