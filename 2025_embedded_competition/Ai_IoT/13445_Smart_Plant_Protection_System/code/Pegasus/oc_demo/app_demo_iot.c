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
#include "app_demo_multi_sample.h"

#include "app_demo_traffic_sample.h"
#include "app_demo_i2c_oled.h"

// #include "app_demo_config.h"

#include "wifi_connecter.h"



#include <stdio.h>
#include <unistd.h>
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"


/*uart1 GPIO0_GPIO1_Init*/
#define UART_BUFF_SIZE 128
#define U_SLEEP_TIME   100000

void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 115200，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}
/****/ 


/* report traffic light count */
unsigned char ocBeepStatus = BEEP_OFF;
static int g_iState = 0;

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */
#define IO_FUNC_GPIO_OUT 0
#define IOT_GPIO_INDEX_10 10
#define IOT_GPIO_INDEX_11 11
#define IOT_GPIO_INDEX_12 12
#define TRAFFIC_LIGHT_CMD_PAYLOAD           "led_value"
#define TRAFFIC_LIGHT_CMD_CONTROL_MODE      "ControlModule"
#define TRAFFIC_LIGHT_CMD_AUTO_MODE         "AutoModule"
#define TRAFFIC_LIGHT_CMD_HUMAN_MODE        "HumanModule"
#define TRAFFIC_LIGHT_YELLOW_ON_PAYLOAD     "YELLOW_LED_ON"
#define TRAFFIC_LIGHT_RED_ON_PAYLOAD        "RED_LED_ON"
#define TRAFFIC_LIGHT_GREEN_ON_PAYLOAD      "GREEN_LED_ON"
#define TRAFFIC_LIGHT_SERVICE_ID_PAYLOAD    "TrafficLight"
#define TRAFFIC_LIGHT_BEEP_CONTROL          "BeepControl"
#define TRAFFIC_LIGHT_BEEP_ON               "BEEP_ON"
#define TRAFFIC_LIGHT_BEEP_OFF              "BEEP_OFF"
#define TRAFFIC_LIGHT_HUMAN_INTERVENTION_ON     "HUMAN_MODULE_ON"
#define TRAFFIC_LIGHT_HUMAN_INTERVENTION_OFF    "HUMAN_MODULE_OFF"

#define TASK_SLEEP_1000MS (1000)

void TrafficLightAppOption(HiTrafficLightMode appOptionMode, HiControlModeType appOptionType)
{
    unsigned char currentMode = 0;

    currentMode = SetKeyStatus(appOptionMode);
    switch (GetKeyStatus(CURRENT_MODE)) {
        case TRAFFIC_CONTROL_MODE:
            TrafficLightStatusReport(TRAFFIC_CONTROL_MODE, SetupTrflControlModule);
            break;
        // case TRAFFIC_AUTO_MODE:
        //     TrafficLightStatusReport(TRAFFIC_AUTO_MODE, SetupTrflAutoModule);
        //     break;
        // case TRAFFIC_HUMAN_MODE:
        //     TrafficLightStatusReport(TRAFFIC_HUMAN_MODE, SetupTrflHumanModule);
        //     break;
        default:
            break;
    }
}

static void TrafficLightMsgRcvCallBack(char *payload)
{
    unsigned char currentMode = 0;
    unsigned char currentType = 0;
    IOT_LOG_DEBUG("PAYLOAD:%s\r\n", payload);
    if (strstr(payload, TRAFFIC_LIGHT_CMD_CONTROL_MODE) != NULL) {
        currentMode = SetKeyStatus(TRAFFIC_CONTROL_MODE);
        if (strstr(payload, TRAFFIC_LIGHT_YELLOW_ON_PAYLOAD) != NULL) { // YELLOW LED
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "2.Yellow On     ",
                        OLED_DISPLAY_STRING_TYPE_1); /* 0, 7, xx, 1 */
            GpioControl(IOT_GPIO_INDEX_10, IOT_GPIO_INDEX_10,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_12, IOT_GPIO_INDEX_12,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE1, IO_FUNC_GPIO_OUT);
        } else if (strstr(payload, TRAFFIC_LIGHT_RED_ON_PAYLOAD) != NULL) { // RED LED
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "1.Red On       ",
                        OLED_DISPLAY_STRING_TYPE_1);  /* 0, 7, xx, 1 */
            GpioControl(IOT_GPIO_INDEX_10, IOT_GPIO_INDEX_10,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE1, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_11, IOT_GPIO_INDEX_11,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
        } else if (strstr(payload, TRAFFIC_LIGHT_GREEN_ON_PAYLOAD) != NULL) { // GREEN LED
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "3.Green On      ",
                        OLED_DISPLAY_STRING_TYPE_1); /* 0, 7, xx, 1 */
            GpioControl(IOT_GPIO_INDEX_12, IOT_GPIO_INDEX_12,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_11, IOT_GPIO_INDEX_11,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE1, IO_FUNC_GPIO_OUT);
        }
        TrafficLightAppOption(currentMode, currentType);
    } else if (strstr(payload, TRAFFIC_LIGHT_CMD_AUTO_MODE) != NULL) { // Auto module
        currentMode = SetKeyStatus(TRAFFIC_AUTO_MODE);
        TrafficLightAppOption(currentMode, currentType);
    } else if (strstr(payload, TRAFFIC_LIGHT_CMD_HUMAN_MODE) != NULL) { // Human module
        currentMode = SetKeyStatus(TRAFFIC_HUMAN_MODE);
        if (strstr(payload, TRAFFIC_LIGHT_HUMAN_INTERVENTION_ON) != NULL) {
            currentType = SetKeyType(TRAFFIC_HUMAN_TYPE);
        } else if (strstr(payload, TRAFFIC_LIGHT_HUMAN_INTERVENTION_OFF)) {
            currentType = SetKeyType(TRAFFIC_NORMAL_TYPE);
        }
        TrafficLightAppOption(currentMode, currentType);
    } else if (strstr(payload, TRAFFIC_LIGHT_BEEP_CONTROL) != NULL) { // BEEP option
        if (strstr(payload, TRAFFIC_LIGHT_BEEP_ON) != NULL) { // BEEP ON
            ocBeepStatus = BEEP_ON;
        } else if (strstr(payload, TRAFFIC_LIGHT_BEEP_OFF) != NULL) { // BEEP OFF
            ocBeepStatus = BEEP_OFF;
        }
    }
}

// /< this is the callback function, set to the mqtt, and if any messages come, it will be called
// /< The payload here is the json string
static void DemoMsgRcvCallBack(int qos, const char *topic, char *payload)
{
    const char *requesID;
    char *tmp;
    IoTCmdResp resp;
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* app 下发的操作 */
    TrafficLightMsgRcvCallBack(payload);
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

void SetupCleanTrflStatus(HiTrafficLightMode earlyMode)
{
    IoTProfileService service;
    IoTProfileKV property;
    if (earlyMode == TRAFFIC_CONTROL_MODE) {
        memset_s(&property, sizeof(property), 0, sizeof(property));
        property.type = EN_IOT_DATATYPE_STRING;
        property.key = "HumanModule";
        property.value = "OFF";
        memset_s(&service, sizeof(service), 0, sizeof(service));
        service.serviceID = "TrafficLight";
        service.serviceProperty = &property;
        IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    } else if (earlyMode == TRAFFIC_AUTO_MODE) {
        memset_s(&property, sizeof(property), 0, sizeof(property));
        property.type = EN_IOT_DATATYPE_STRING;
        property.key = "ControlModule";
        property.value = "OFF";
        memset_s(&service, sizeof(service), 0, sizeof(service));
        service.serviceID = "TrafficLight";
        service.serviceProperty = &property;
        IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    } else if (earlyMode == TRAFFIC_HUMAN_MODE) {
        memset_s(&property, sizeof(property), 0, sizeof(property));
        property.type = EN_IOT_DATATYPE_STRING;
        property.key = "AutoModule";
        property.value = "OFF";
        memset_s(&service, sizeof(service), 0, sizeof(service));
        service.serviceID = "TrafficLight";
        service.serviceProperty = &property;
        IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    }
}




/* traffic light:1.control module */
void SetupTrflControlModule(HiTrafficLightMode currentMode, HiControlModeType currentType)
{
    IoTProfileService service;
    IoTProfileKV property;
    unsigned char status = 0;
    unsigned short combustibleMainMenuGasValueStr[10];
    unsigned short temperatureStr[6];
    unsigned short humidityStr[6];

 
char uartReadBuff[UART_BUFF_SIZE];
char displayBuff[UART_BUFF_SIZE]; // 新增独立显示缓冲区

// unsigned short uartReadBuff[UART_BUFF_SIZE];


    (void)GetAht20SensorData();
        Mq2GetData();
        (void*)FlaotToString(GetAhtSensorValue(AHT_TEMPERATURE), temperatureStr);
        (void*)FlaotToString(GetAhtSensorValue(AHT_HUMIDITY), humidityStr);
        (void*)FlaotToString(GetCombuSensorValue(), combustibleMainMenuGasValueStr);
    /*uart1_recv msg from 3516*/

    const char *data = "Hello OpenHarmony !!!\n";
    uint32_t count = 0;
    uint32_t len = 0;

    usleep(10);
     Uart1GpioInit();
    Uart1Config();

    // IoTUartWrite(HI_UART_IDX_1, (unsigned char*)data, strlen(data));//send msg

    len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0) {

       // 查找换行符位置（假设使用 '\n' 作为结束符）
    char* newline = strchr(uartReadBuff, '\n');
    if (newline != NULL) {
        // 截断字符串并在换行符后插入字符串结束符
        *newline = '\0'; 
        // 复制有效数据到显示缓冲区
        strncpy(displayBuff, uartReadBuff, sizeof(displayBuff)-1);
        displayBuff[sizeof(displayBuff)-1] = '\0'; // 确保安全
        
        // 仅显示有效数据
        printf("Uart Read Data: [%d] %s\r\n", count, displayBuff);
        OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, displayBuff, OLED_DISPLAY_STRING_TYPE_1);
    }

          
        }
        // else {
        //      OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "rsv errorr",
        //                 OLED_DISPLAY_STRING_TYPE_1);
        // }
        // usleep(U_SLEEP_TIME);
        count++;

        // const char test[10] = "test uart1";
        // memcpy(uartReadBuff,test,strlen(test));

    /***/


    // printf("traffic light:control module1\r\n");
    if (currentMode != TRAFFIC_CONTROL_MODE && currentType != RED_ON) {
        printf("button to report...\r\n");
        return HI_NULL;
    }
    status = SetKeyStatus(TRAFFIC_CONTROL_MODE);


    //开始上报****
    double temperature = 67.0 ;//环境检测获取到的温度数据
    char tem[10] ;
    sprintf(tem,"%f",temperature);//double转字符串
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;//上报的数据类型是string字符串，可更改
    property.key = "Temperature";//属性名
    property.value = temperatureStr; 
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "Agriculture";//产品服务ID
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    /* report Humidity *///第二个消息
    double humidity = 68.0 ;
    char humi[10] ;
    sprintf(humi,"%f",humidity);
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "Humidity";
    property.value = humidityStr;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "Agriculture";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

        /* report Gas*///第三个消息
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "Gas";
    property.value = combustibleMainMenuGasValueStr;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "Agriculture";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

        /* report disease1 *///第四个消息
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "Disease1";
    property.value = displayBuff;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "Agriculture";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);  



}

//结束上报****


// /* report light time count */
// void ReportLedLightTimeCount(void)
// {
//     IoTProfileService service;
//     IoTProfileKV property;
//     /* report red led light time count */
//     memset_s(&property, sizeof(property), 0, sizeof(property));
//     property.type = EN_IOT_DATATYPE_INT;
//     property.key = "AutoModuleRLedTChjp1";
//     property.iValue = GetLedStatus(RED_LED_AUTOMODE_TIMECOUNT);
//     memset_s(&service, sizeof(service), 0, sizeof(service));
//     service.serviceID = "TrafficLight1";
//     service.serviceProperty = &property;
//     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
//     /* report yellow led light time count */
//     memset_s(&property, sizeof(property), 0, sizeof(property));
//     property.type = EN_IOT_DATATYPE_INT;
//     property.key = "AutoModuleYLedTChjp2";
//     property.iValue = GetLedStatus(YELLOW_LED_AUTOMODE_TIMECOUNT) ;
//     memset_s(&service, sizeof(service), 0, sizeof(service));
//     service.serviceID = "TrafficLight1";
//     service.serviceProperty = &property;
//     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
//     /* report green led light time count */
//     memset_s(&property, sizeof(property), 0, sizeof(property));
//     property.type = EN_IOT_DATATYPE_INT;
//     property.key = "AutoModuleGLedTChjp3";
//     property.iValue = GetLedStatus(GREEN_LED_AUTOMODE_TIMECOUNT);
//     memset_s(&service, sizeof(service), 0, sizeof(service));
//     service.serviceID = "TrafficLight1";
//     service.serviceProperty = &property;
//     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
// }
// /* traffic light:2.auto module */
// void SetupTrflAutoModule(HiTrafficLightMode currentMode, HiControlModeType currentType)
// {
//     IoTProfileService service;
//     IoTProfileKV property;
//     unsigned char status = 0;

//     printf("traffic light:auto module\r\n");
//     if (currentMode != TRAFFIC_AUTO_MODE) {
//         printf("select current module is not the CONTROL_MODE\r\n");
//         return HI_NULL;
//     }
//     /* report beep status */
//     status = SetKeyStatus(TRAFFIC_AUTO_MODE);
//     memset_s(&property, sizeof(property), 0, sizeof(property));
//     property.type = EN_IOT_DATATYPE_STRING;
//     property.key = "AutoModule";
//     if (ocBeepStatus == BEEP_ON) {
//         property.value = "BEEP_ON";
//     } else {
//         property.value = "BEEP_OFF";
//     }
//     memset_s(&service, sizeof(service), 0, sizeof(service));
//     service.serviceID = "TrafficLight";
//     service.serviceProperty = &property;
//     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
//     /* report light time count */
//     ReportLedLightTimeCount();
// }

// /* traffic light:3.human module */
// void SetupTrflHumanModule(HiTrafficLightMode currentMode, HiControlModeType currentType)
// {
//     IoTProfileService service;
//     IoTProfileKV property;
//     unsigned char status = 0;

//     printf("traffic light:human module\r\n");
//     if (currentMode != TRAFFIC_HUMAN_MODE) {
//         printf("select current module is not the CONTROL_MODE\r\n");
//         return HI_NULL;
//     }
//     status = GetKeyStatus(TRAFFIC_HUMAN_MODE);
//     memset_s(&property, sizeof(property), 0, sizeof(property));
//     property.type = EN_IOT_DATATYPE_STRING;
//     property.key = "HumanModule";
//     if (ocBeepStatus == BEEP_ON) {
//         property.value = "BEEP_ON";
//     } else {
//         property.value = "BEEP_OFF";
//     }
//     memset_s(&service, sizeof(service), 0, sizeof(service));
//     service.serviceID = "TrafficLight";
//     service.serviceProperty = &property;
//     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

//     /* red led light time count */
//     memset_s(&property, sizeof(property), 0, sizeof(property));
//     property.type = EN_IOT_DATATYPE_INT;
//     property.key = "HumanModuleRledTC";
//     property.iValue = GetLedStatus(RED_LED_HUMANMODE_TIMECOUNT);
//     memset_s(&service, sizeof(service), 0, sizeof(service));
//     service.serviceID = "TrafficLight";
//     service.serviceProperty = &property;
//     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
//     /* yellow led light time count */
//     memset_s(&property, sizeof(property), 0, sizeof(property));
//     property.type = EN_IOT_DATATYPE_INT;
//     property.key = "HumanModuleYledTC";
//     property.iValue = GetLedStatus(YELLOW_LED_HUMANMODE_TIMECOUNT);
//     memset_s(&service, sizeof(service), 0, sizeof(service));
//     service.serviceID = "TrafficLight";
//     service.serviceProperty = &property;
//     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
//     /* green led light time count */
//     memset_s(&property, sizeof(property), 0, sizeof(property));
//     property.type = EN_IOT_DATATYPE_INT;
//     property.key = "HumanModuleGledTC";
//     property.iValue = GetLedStatus(GREEN_LED_HUMANMODE_TIMECOUNT);
//     memset_s(&service, sizeof(service), 0, sizeof(service));
//     service.serviceID = "TrafficLight";
//     service.serviceProperty = &property;
//     IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
// }

void TrafficLightStatusReport(HiTrafficLightMode currentMode, const TrflCallBackFunc msgReport)
{
    printf("Agriculture: reporting data...\r\n");
    switch (currentMode) {
        case TRAFFIC_CONTROL_MODE:
            msgReport(TRAFFIC_CONTROL_MODE, NULL);
            break;
        // case TRAFFIC_AUTO_MODE:
        //     msgReport(TRAFFIC_AUTO_MODE, NULL);
        //     break;
        // case TRAFFIC_HUMAN_MODE:
        //     msgReport(TRAFFIC_HUMAN_MODE, NULL);
        //     break;
        default:
            break;
    }
    return HI_NULL;
}

static void ReportTrafficLightMsg(void)
{
    // switch (GetKeyStatus(CURRENT_MODE)) {
    //     case TRAFFIC_CONTROL_MODE:

            TrafficLightStatusReport(TRAFFIC_CONTROL_MODE, SetupTrflControlModule);//跳转**重要***


            // break;
        // case TRAFFIC_AUTO_MODE:
        //     TrafficLightStatusReport(TRAFFIC_AUTO_MODE, SetupTrflAutoModule);
        //     break;
        // case TRAFFIC_HUMAN_MODE:
        //     TrafficLightStatusReport(TRAFFIC_HUMAN_MODE, SetupTrflHumanModule);
        //     break;
    //     default:
    //         break;
    // }


}
///< this is the demo main task entry,here we will set the wifi/cjson/mqtt ready ,and
///< wait if any work to do in the while
static void *DemoEntry(const char *arg)//主函数2
{
    hi_watchdog_disable();
    WifiStaReadyWait();
    CJsonInit();
    printf("cJsonInit init \r\n");
    IoTMain();//主函数3
    //IoTSetMsgCallback(DemoMsgRcvCallBack);//主函数6-接收数据
/* 主动上报 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) {
        // /< here you could add your own works here--we report the data to the IoTplatform
        hi_sleep(TASK_SLEEP_1000MS);
        // /< now we report the data to the iot platform
        ReportTrafficLightMsg();//发送数据***重要***
        if (g_iState == 0xffff) {
            g_iState = 0;
            break;
        }
    }
#endif
}

///< This is the demo entry, we create a task here, and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 28
#define CN_IOT_TASK_NAME "IOTDEMO"
static void AppDemoIot(void)//主函数0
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
        printf("[TrafficLight] Falied to create IOTDEMO!\n");//跳转
    }
}

SYS_RUN(AppDemoIot);