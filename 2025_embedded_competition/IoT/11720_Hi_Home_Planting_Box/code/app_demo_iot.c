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
#include "aht20.h"
#include "iot_pwm.h"

#define BEEP_PIN        9          // 蜂鸣器连接到GPIO 9
#define BEEP_PWM_PORT   0          // PWM端口0
#define BEEP_FREQ       4000       // 频率4000Hz
#define BEEP_DUTY       50         // 占空比50%
#define BEEP_ON_TIME    500        // 每次响500ms
#define BEEP_OFF_TIME   500        // 间隔500ms


#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX  0
#define GAS_ADC_CHAN 5

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMAND_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */
#define TRAFFIC_LIGHT_CMD_CONTROL_MODE      "led"

#define TRAFFIC_LIGHT_RED_ON_PAYLOAD        "led_ON"
#define TRAFFIC_LIGHT_RED_OFF_PAYLOAD        "led_OFF"

#define TASK_SLEEP_1000MS (1000)
int g_lightStatus = -1;
float temp;
float humi;
unsigned short adcVal = 0;
char tempStr[16] = {0};
char humiStr[16] = {0};
char adcValStr[16] = {0};

void RedLedInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    IoTGpioInit(IOT_IO_NAME_GPIO_2);
    // 设置GPIO9的管脚复用关系为GPIO
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_GPIO);
    
    // GPIO方向设置为输出
    IoTGpioSetDir(IOT_IO_NAME_GPIO_12, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_0, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_1, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_2, IOT_GPIO_DIR_OUT);
}

void RedLight(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_12, IOT_GPIO_VALUE1);
    g_lightStatus = 0;
}

void RedOff(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_12, IOT_GPIO_VALUE0);
    g_lightStatus = 1;
}

void shi_on(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, IOT_GPIO_VALUE1);
}

void shi_off(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, IOT_GPIO_VALUE0);
}

void bump_on(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, IOT_GPIO_VALUE1);
}

void bump_off(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, IOT_GPIO_VALUE0);
}

void fan_on(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, IOT_GPIO_VALUE0);
}

void fan_off(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, IOT_GPIO_VALUE1);
}


static void TrafficLightMsgRcvCallBack(char *payload)
{
    printf("One PAYLOAD:%s\r\n", payload);
    if (strstr(payload, TRAFFIC_LIGHT_CMD_CONTROL_MODE) != NULL) {
        printf("One okok\r\n");
        if (strstr(payload, TRAFFIC_LIGHT_RED_ON_PAYLOAD) != NULL) { // RED LED
            RedLight();
            printf("RedLight_OK\r\n");
        } else if (strstr(payload, TRAFFIC_LIGHT_RED_OFF_PAYLOAD) != NULL) {
            RedOff();
            printf("RedOff_OK\r\n");
        }
    }


    if(strstr(payload,"shi") != NULL){
        if (strstr(payload,"shi_ON") != NULL) { // RED LED
            shi_on();
            printf("shi_ON_OK");
        } else if (strstr(payload,"shi_OFF") != NULL) {
            shi_off();
            printf("shi_OFF_OK");
        }
    }


    if(strstr(payload,"bump") != NULL){
        if (strstr(payload,"bump_ON") != NULL) { // RED LED
            bump_on();
            printf("bump_ON_OK");
        } else if (strstr(payload,"bump_OFF") != NULL) {
            bump_off();
            printf("bump_OFF_OK");
        }
    }


    if(strstr(payload,"fan") != NULL){
        if (strstr(payload,"fan_ON") != NULL) { // RED LED
            fan_on();
            printf("fan_ON_OK");
        } else if (strstr(payload,"fan_OFF") != NULL) {
            fan_off();
            printf("fan_OFF_OK");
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
    IoTProfileService service_temp;
    IoTProfileService service_hump;
    IoTProfileService service_adcVal;
    IoTProfileKV property;
    // char tempStr[16] = {0};
    // char humpStr[16] = {0};
    
    // 格式化温度和湿度
    snprintf(tempStr, sizeof(tempStr), "%.1f", temp);
    snprintf(humiStr, sizeof(humiStr), "%.1f", humi);
    snprintf(adcValStr, sizeof(adcValStr), "%d", adcVal);
    // 上报温度属性
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "temp";
    property.value = tempStr;
    
    memset_s(&service_temp, sizeof(service_temp), 0, sizeof(service_temp));
    service_temp.serviceID = "fan_server";
    service_temp.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service_temp);
    
    // 上报湿度属性
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "hump";
    property.value = humiStr;
    
    memset_s(&service_hump, sizeof(service_hump), 0, sizeof(service_hump));
    service_hump.serviceID = "fan_server";
    service_hump.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service_hump);

     // 上报烟雾属性
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "smoke";
    property.value = adcValStr;
    
    memset_s(&service_adcVal, sizeof(service_adcVal), 0, sizeof(service_adcVal));
    service_adcVal.serviceID = "fan_server";
    service_adcVal.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service_adcVal);

    // IoTProfileService service;
    // IoTProfileKV property;
    // printf("traffic light:control module\r\n");
    // memset_s(&property, sizeof(property), 0, sizeof(property));
    // property.type = EN_IOT_DATATYPE_STRING;
    // // property.type = EN_IOT_DATATYPE_FLOAT;
    // property.key = "temp";
    // // property.LedValue  = temp;
    // sprintf(tempStr,"%0.1f",temp++);
    // property.value = tempStr;
    // // if (g_lightStatus == 0) {
    // //     property.value = "RED_LED_ON";
    // // } else {
    // //     property.value = "RED_LED_OFF";
    // // }
    // memset_s(&service, sizeof(service), 0, sizeof(service));
    // service.serviceID = "fan_server";
    // service.serviceProperty = &property;
    // IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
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
    IoTI2cInit(AHT20_I2C_IDX, AHT20_BAUDRATE);
    // 初始化蜂鸣器引脚和PWM
    IoTGpioInit(BEEP_PIN);
    hi_io_set_func(BEEP_PIN, 5);   // 设置为PWM功能
    IoTPwmInit(BEEP_PWM_PORT);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_2, IOT_GPIO_VALUE1);
    OledInit();
    OledFillScreen(0);
    char tempBuffer[10];
    char humiBuffer[10];
    char smokeBuffer[10]; 
    TaskMsleep(30000); // 30000 = 3s连接华为云
/* 主动上报 */
    while (1) {

        // here you could add your own works here--we report the data to the IoTplatform
        // TaskMsleep(TASK_SLEEP_1000MS);
        TaskMsleep(3000);

        AHT20_StartMeasure();
        AHT20_GetMeasureResult(&temp, &humi);
        hi_adc_read(GAS_ADC_CHAN, &adcVal, 0, 0, 0);

        sprintf(tempBuffer, "temp: %.1f", temp);  // 格式化温度值为字符串
        OledShowString(0, 0, tempBuffer, 1);  // 在第1行显示
        
        // 3. 显示湿度（从第3行开始，因为每行高度为2个单位）
        sprintf(humiBuffer, "humi: %.1f", humi);  // 格式化湿度值为字符串
        OledShowString(0, 2, humiBuffer, 1);  // 在第3行显示
        
        // 4. 显示烟雾浓度（从第5行开始）
        sprintf(smokeBuffer, "smoke: %d", adcVal);  // 格式化烟雾值为字符串
        OledShowString(0, 4, smokeBuffer, 1);

        if(temp > 30.0){
            IoTPwmStart(BEEP_PWM_PORT, BEEP_DUTY, BEEP_FREQ);
        }
        else{
            IoTPwmStop(BEEP_PWM_PORT);
        }
        if(adcVal > 220){
            IoTPwmStart(BEEP_PWM_PORT, BEEP_DUTY, BEEP_FREQ);
        }
        else
        {
            IoTPwmStop(BEEP_PWM_PORT);
        }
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