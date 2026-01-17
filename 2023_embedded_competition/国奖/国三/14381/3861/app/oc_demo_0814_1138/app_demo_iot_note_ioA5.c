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

/*
从这个开始都是连接 liyue 的华为云，之前那些没头部时间注释的都是连接我自己的华为云。
0617
    2327：
        应用侧 cloud 向平台发送数据，通过平台转发给设备侧，控制设备的 OLED 显示，联动成功。
        设备侧向 liyue 的华为云账号的 IoT 平台发送当前红绿灯状态，再由平台转发给应用侧 cloud ，联动成功。应用侧好像是1s收
        到1个数据，因为数据库上最快也是1s一个数据。设备侧的发送好像没有延时，但是从终端打印结果来看，也不是很快，可能就是发
        送需要近1s。
0618
    2000：
        实际上是更新数据的延时设置了1s，发送几乎不用时间的。
    2300:
        出现了一些问题，就是IO口可能重复初始化了，所以要把原先的都注释掉。但是又带来了 OLED 无法显示。
0619
    2200：
        找到原因了，就是因为IO口重复初始化导致绿灯状态不太对，一开始无法亮，需要平台下发命令后才亮。然后 OLED 无法显示是因
        为我注释了OLED 初始化。还原 OLED 初始化后发现连不上平台了，因为有一个循环被我注释了，导致 OLED 不停刷新，导致其
        任务（连接平台）失效。所以需要自己添加一个 while 循环，注意不能是空循环，里面写一个延时1s。 
0701
    2345：
        设置了 io 口输出控制继电器，进而控制红绿灯。
0703
    0100:
        引入了连接 taurus 并接受 taurus 发送的数据的功能。然后通过这个功能控制警示灯亮灭。不过云平台控制的代码还保留着，所以会出现
        对 ioA5 引脚的重复定义。
    0130：
        将 app_demo_iot.c 中云平台控制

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
#include "app_demo_config.h"
#include "wifi_connecter.h"

// my_led below
#include <stdio.h>
#include <unistd.h>
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "hi_io.h"
// my_led above

// app_demo_histreaming below
// #include <stdio.h>
#include <stdlib.h>
#include <memory.h>
#include <hi_pwm.h>
#include <hi_time.h>
/* Link Header Files */
#include <link_service.h>
#include <link_platform.h>
#include <hi_io.h>
#include <hi_early_debug.h>
#include <hi_gpio.h>
#include <hi_types_base.h>
#include <hi_stdlib.h>
// #include <hi_task.h>
// #include "ohos_init.h"
// #include "cmsis_os2.h"
#include "iot_gpio_ex.h"
// #include "wifi_connecter.h"

#include "app_demo_histreaming.h"
// app_demo_histreaming above

/* report traffic light count */
unsigned char ocBeepStatus = BEEP_OFF;
static int g_iState = 0;

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */
#define IO_FUNC_GPIO_OUT 0
#define TRAFFIC_LIGHT_CMD_PAYLOAD           "led_value"

#define TRAFFIC_LIGHT_CMD_CONTROL_MODE      "ControlModule"// 属性名称

#define TRAFFIC_LIGHT_CMD_AUTO_MODE         "AutoModule"
#define TRAFFIC_LIGHT_CMD_HUMAN_MODE        "HumanModule"

#define TRAFFIC_LIGHT_YELLOW_ON_PAYLOAD     "YELLOW_LED_ON"// 添加命令参数

#define TRAFFIC_LIGHT_RED_ON_PAYLOAD        "RED_LED_ON"
#define TRAFFIC_LIGHT_GREEN_ON_PAYLOAD      "GREEN_LED_ON"
#define TRAFFIC_LIGHT_SERVICE_ID_PAYLOAD    "TrafficLight"
#define TRAFFIC_LIGHT_BEEP_CONTROL          "BeepControl"
#define TRAFFIC_LIGHT_BEEP_ON               "BEEP_ON"
#define TRAFFIC_LIGHT_BEEP_ON_1111          "1111"

#define TRAFFIC_LIGHT_BEEP_OFF              "BEEP_OFF"
#define TRAFFIC_LIGHT_HUMAN_INTERVENTION_ON     "HUMAN_MODULE_ON"
#define TRAFFIC_LIGHT_HUMAN_INTERVENTION_OFF    "HUMAN_MODULE_OFF"

#define TASK_SLEEP_1000MS (1000)

// my_led below
// #define IOT_GPIO_IDX_10 10 // for hispark_pegasus 。 initial // 实测发现编号10对应的 D10 不行，好像二者不对应。

// 学长说的可以直接用外部连线，不用扩展板。而且确实不知道扩展板和
// 底板相对应的的原理图。学长说实测 A12 A11 A5 可用。已经测试过了，确实可用。 
#define IOT_GPIO_IDX_11 11 // redlight
#define IOT_GPIO_IDX_12 12 // greenlight
#define IOT_GPIO_IDX_5 5 // waringlight

// app_demo_histreaming below
#define HISTREAMING_DEMO_TASK_STAK_SIZE (1024*8)
#define HISTREAMING_DEMO_TASK_PRIORITY  25
#define REV_BUFF_LEN    512
// app_demo_histreaming above

static int red_state = 0;
static int green_state = 0;
// my_led above

// waring_flag
static int waring_light_falg = 0;
// waring_flag

// app_demo_histreaming below
char rev_buff[512] = {0};
unsigned char hex_buff[512] = {0};
unsigned int hex_len = 0;

UartDefConfig uartDefConfig = {0};
// app_demo_histreaming above

// ======================================== my_led below
static void *LedCntrolDemo(const char *arg)
{
    (void)arg;
    hi_sleep(1000*3);
    printf("先延时3s， LedTask start\r\n");
    // 配置GPIO引脚号和输出值
    while (1)
    {
        // // 分别控制一红一绿两个 LED灯
        // IoTGpioSetOutputVal(IOT_GPIO_IDX_11, IOT_GPIO_VALUE1);
        // IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE0);
        // red_state = 1;green_state = 0;
        // // IoTGpioSetOutputVal(IOT_GPIO_IDX_5, IOT_GPIO_VALUE1);// 经测试，A5 可以

        // hi_sleep(1000*15);
        // IoTGpioSetOutputVal(IOT_GPIO_IDX_11, IOT_GPIO_VALUE0);
        // IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE1);
        // red_state = 0;green_state = 1;
        // hi_sleep(1000*7);

        // for(int i = 0; i < 5; i++) {
        //     IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE0);
        //     hi_sleep(800);
        //     IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE1);
        //     hi_sleep(800);
        // }
        // // 分别控制一红一绿两个 LED灯
        
        // // 用两个继电器，为了实现红绿灯闪烁
        IoTGpioSetOutputVal(IOT_GPIO_IDX_11, IOT_GPIO_VALUE1);// 输出高电平，常开继电器断开，红灯灭
        IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE0);// 输出低电平，常开继电器导通，绿灯亮
        red_state = 0;green_state = 1;

        hi_sleep(1000*6);
        for(int i = 0; i < 2; i++) {
            IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE1);
            hi_sleep(1000);
            IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE0);
            hi_sleep(1000);
        }

        IoTGpioSetOutputVal(IOT_GPIO_IDX_11, IOT_GPIO_VALUE0);
        IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE1);
        red_state = 1;green_state = 0;
        hi_sleep(1000*15);
        // // 用两个继电器，为了实现红绿灯闪烁     
    }
    return NULL;
}

static void *WarningLightCntrolDemo(const char *arg)
{
    (void)arg;
    hi_sleep(1000*5);
    printf("先延时5s， WarningLightCntrolTask start\r\n");
    // 配置GPIO引脚号和输出值
    while (1)
    {
        IoTGpioSetOutputVal(IOT_GPIO_IDX_5, IOT_GPIO_VALUE1);// 警示灯熄灭
        if(waring_light_falg == 1){
            waring_light_falg = 0;
            IoTGpioSetOutputVal(IOT_GPIO_IDX_5, IOT_GPIO_VALUE0);// 低电平触发继电器，警示灯高亮
            hi_sleep(1000*5);
            IoTGpioSetOutputVal(IOT_GPIO_IDX_5, IOT_GPIO_VALUE1);// 警示灯熄灭
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Waring Light off",
                OLED_DISPLAY_STRING_TYPE_1);
        }
        hi_sleep(10);
    }
    return NULL;
}

static void LedControlTask(void)
{
    osThreadAttr_t attr;
    osThreadAttr_t attr1;
    // 初始化GPIO
    IoTGpioInit(IOT_GPIO_IDX_11);// redlight
    IoTGpioInit(IOT_GPIO_IDX_12);// greenlight
    // IoTGpioInit(IOT_GPIO_IDX_5);// greenlight
    // 设置GPIO为输出方向
    IoTGpioSetDir(IOT_GPIO_IDX_11, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_GPIO_IDX_12, IOT_GPIO_DIR_OUT);
    // IoTGpioSetDir(IOT_GPIO_IDX_5, IOT_GPIO_DIR_OUT);

    attr.name = "LedCntrolDemo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 1024; /* 堆栈大小为1024 */
    attr.priority = osPriorityNormal;
    if (osThreadNew((osThreadFunc_t)LedCntrolDemo, NULL, &attr) == NULL) {
        printf("[LedExample] Failed to create LedTask!\n");
    }

    // ================================================================= 云平台控制警示灯如下
    // // 因为直接使用了 hisignalling_protocol.c 中的 taurus 发送的指令控制警示灯，所以把这个线程注释掉。
    // attr1.name = "WarningLightCntrolDemo";
    // attr1.attr_bits = 0U;
    // attr1.cb_mem = NULL;
    // attr1.cb_size = 0U;
    // attr1.stack_mem = NULL;
    // attr1.stack_size = 1024; /* 堆栈大小为1024 */
    // attr1.priority = osPriorityNormal;
    // if (osThreadNew((osThreadFunc_t)WarningLightCntrolDemo, NULL, &attr1) == NULL) {
    //     printf("[LedExample] Failed to create WarningLightCntrolTask!\n");
    // }
    // ================================================================= 云平台控制警示灯如上
}
// ======================================== my_led above

void TrafficLightAppOption(HiTrafficLightMode appOptionMode, HiControlModeType appOptionType)
{
    unsigned char currentMode = 0;

    currentMode = SetKeyStatus(appOptionMode);// 将更新后的 appOptionMode = 0 作为输入参数，赋值给 app_demo_multi_sample.c 
    // 中的全局变量 globalStaType.g_currentMode 
    switch (GetKeyStatus(CURRENT_MODE)) {// CURRENT_MODE = 2 ，使 GetKeyStatus() 函数返回值为 globalStaType.g_currentMode;
    // 因为上一个函数 SetKeyStatus 刚刚把该值置0，所以现在 GetKeyStatus ，必选下面第一个 case 。
        case TRAFFIC_CONTROL_MODE:// TRAFFIC_CONTROL_MODE = 0
            TrafficLightStatusReport(TRAFFIC_CONTROL_MODE, SetupTrflControlModule);
            // SetupTrflControlModule 是一个函数，但是这里作为输入参数，该函数的输入参数是(TRAFFIC_CONTROL_MODE, NULL)。
            // SetupTrflControlModule() 在202
            break;
        case TRAFFIC_AUTO_MODE:
            TrafficLightStatusReport(TRAFFIC_AUTO_MODE, SetupTrflAutoModule);
            break;
        case TRAFFIC_HUMAN_MODE:
            TrafficLightStatusReport(TRAFFIC_HUMAN_MODE, SetupTrflHumanModule);
            break;
        default:
            break;
    }
}

static void TrafficLightMsgRcvCallBack(char *payload)// 输入参数 payload 存储着云端下发的数据
{// 下面一共分为4类，第一类是云端属性 ControlModule 控制，第二类是整个系统自动控制，第三类是手动控制系统（可能是按按键等），
// 最后一类是云端属性 BeepControl 控制蜂鸣器动作。
    unsigned char currentMode = 0;
    unsigned char currentType = 0;
    // printf("打印 payload ，打印 payload ，打印 payload ，打印 payload ，打印 payload ， \n");
    IOT_LOG_DEBUG("PAYLOAD:%s\r\n", payload);
    // printf("打印 payload ，打印 payload ，打印 payload ，打印 payload ，打印 payload ， \n");
    if (strstr(payload, TRAFFIC_LIGHT_CMD_CONTROL_MODE) != NULL) {// 通过属性 ControlModule 下发命令
        currentMode = SetKeyStatus(TRAFFIC_CONTROL_MODE);// TRAFFIC_CONTROL_MODE = 0，
        // 输入模式0，赋给 app_demo_multi_sample.c 中的全局变量 globalStaType.g_currentMode ，再返回并赋值给 currentMode 。
        if (strstr(payload, TRAFFIC_LIGHT_YELLOW_ON_PAYLOAD) != NULL) { // YELLOW_LED_ON
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "2.Yellow On     ",
                        OLED_DISPLAY_STRING_TYPE_1); /* 0, 7, xx, 1 */
        } else if (strstr(payload, TRAFFIC_LIGHT_RED_ON_PAYLOAD) != NULL) { // RED_LED_ON
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "1.Red On        ",
                        OLED_DISPLAY_STRING_TYPE_1);  /* 0, 7, xx, 1 */
            GpioControl(IOT_GPIO_IDX_11, IOT_GPIO_IDX_11,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE1, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_IDX_11, IOT_GPIO_IDX_12,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
        } else if (strstr(payload, TRAFFIC_LIGHT_GREEN_ON_PAYLOAD) != NULL) { // GREEN_LED_ON
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "3.Green On      ",
                        OLED_DISPLAY_STRING_TYPE_1); /* 0, 7, xx, 1 */
            GpioControl(IOT_GPIO_IDX_11, IOT_GPIO_IDX_11,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_IDX_12, IOT_GPIO_IDX_12,
                        IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE1, IO_FUNC_GPIO_OUT);

        }
        TrafficLightAppOption(currentMode, currentType);// 受平台控制， currentMode 变化了，所以作为输入，在下层函数更新 Mode。
        // 但是统一传入 currentType = 0
    } else if (strstr(payload, TRAFFIC_LIGHT_CMD_AUTO_MODE) != NULL) { // AutoModule
        currentMode = SetKeyStatus(TRAFFIC_AUTO_MODE);
        TrafficLightAppOption(currentMode, currentType);
    } else if (strstr(payload, TRAFFIC_LIGHT_CMD_HUMAN_MODE) != NULL) { // HumanModule
        currentMode = SetKeyStatus(TRAFFIC_HUMAN_MODE);
        if (strstr(payload, TRAFFIC_LIGHT_HUMAN_INTERVENTION_ON) != NULL) {
            currentType = SetKeyType(TRAFFIC_HUMAN_TYPE);
        } else if (strstr(payload, TRAFFIC_LIGHT_HUMAN_INTERVENTION_OFF)) {
            currentType = SetKeyType(TRAFFIC_NORMAL_TYPE);
        }
        TrafficLightAppOption(currentMode, currentType);
    } else if (strstr(payload, TRAFFIC_LIGHT_BEEP_CONTROL) != NULL) { // BeepControl
    // 将平台控制蜂鸣器修改为平台控制警示灯 waring_light_flag 
        // if (strstr(payload, TRAFFIC_LIGHT_BEEP_ON) != NULL) { // BEEP_ON
        // if (strstr(payload, TRAFFIC_LIGHT_BEEP_ON_1111) != NULL) { // BEEP_ON
        if ( (strstr(payload, TRAFFIC_LIGHT_BEEP_ON) != NULL) && 
            (strstr(payload, TRAFFIC_LIGHT_BEEP_ON_1111) != NULL) ){
            ocBeepStatus = BEEP_ON;
            // OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "4.BEEP On      ",
            //     OLED_DISPLAY_STRING_TYPE_1);
                
            waring_light_falg = 1;
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Waring Light on ",
                OLED_DISPLAY_STRING_TYPE_1);

        } else if (strstr(payload, TRAFFIC_LIGHT_BEEP_OFF) != NULL) { // BEEP_OFF
            ocBeepStatus = BEEP_OFF;
            // OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "5.BEEP Off     ",
            //     OLED_DISPLAY_STRING_TYPE_1);

            waring_light_falg = 0;
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Waring Light off",
                OLED_DISPLAY_STRING_TYPE_1);
        }
    }
}

// /< this is the callback function, set to the mqtt, and if any messages come, it will be called
// /< The payload here is the json string
static void DemoMsgRcvCallBack(int qos, const char *topic, char *payload)
{// 逐步检索分析云平台下发数据
    const char *requesID;
    char *tmp;
    IoTCmdResp resp;
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* app 下发的操作 */   
    TrafficLightMsgRcvCallBack(payload);// 在85。/* 解析平台下发的数据 */
    tmp = strstr(topic, CN_COMMADN_INDEX);// 接收平台下发数据后。可以获取 request_id ，这是设备响应平台下发命令时的返回值之一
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

// ================================================================= currentType 感觉有问题，没懂
/* traffic light:1.control module */
void SetupTrflControlModule(HiTrafficLightMode currentMode, HiControlModeType currentType)
{// 输入参数是(TRAFFIC_CONTROL_MODE, NULL) ，所以 currentMode = 0, currentType = NULL 。 NULL 可能等于0？
/*
    typedef enum {
        RED_ON = 0,
        YELLOW_ON,
        GREEN_ON
    } HiControlModeType;
*/
    IoTProfileService service;
    IoTProfileKV property;
    unsigned char status = 0;

    printf("traffic light:control module\r\n");
    if (currentMode != TRAFFIC_CONTROL_MODE && currentType != RED_ON) {// 初始 currentMode = TRAFFIC_CONTROL_MODE
        printf("select current module is not the TRAFFIC_CONTROL_MODE\r\n");
        return HI_NULL;
    }
    status = SetKeyStatus(TRAFFIC_CONTROL_MODE);// TRAFFIC_CONTROL_MODE = 0
    // 在 app_demo_multi_sample.c 中设置全局变量 globalStaType.g_currentType = TRAFFIC_CONTROL_MODE = 0

    ////////////////////////////////////////////////////////////////
    /* report Traffic_LED status */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;///< must be ended with '\0'
    property.key = "ControlModule";
    if (currentType == RED_ON) {// 默认是 currentType = RED_ON ，但是不知道为什么，明明前面的输入是 NULL ，也没有赋值过。
            property.value = "RED_LED_ON";
    } else if (currentType == YELLOW_ON) {
            property.value = "YELLOW_LED_ON";
    } else if (currentType == GREEN_ON) {
            property.value = "GREEN_LED_ON";
    }
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);// 在 iot_profile.c ，293。
    // 向特定设备的设定属性上报数值 RED_LED_ON ，实际上该函数下还有好多层函数。
    // 在云端确实也看到对应属性下有数据“ RED_LED_ON ”
    /*
        service 下有 
        {
            serviceID
            serviceProperty=&property
            {
                property.type = EN_IOT_DATATYPE_STRING;///< must be ended with '\0'
                property.key = "ControlModule";
                property.value = "RED_LED_ON"
            }
        }
    */
    ////////////////////////////////////////////////////////////////

    ////////////////////////////////////////////////////////////////
    /* report beep status */ // 将平台控制蜂鸣器修改为平台控制警示灯 waring_light_flag 
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "waring_light_flag";
    if (ocBeepStatus == BEEP_ON) {// 初始化为 BEEP_OFF
        property.value = "Waring_Light_ON";
    } else {
        property.value = "Waring_Light_OFF";
    }
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    ////////////////////////////////////////////////////////////////
}
// ================================================================= currentType 感觉有问题，没懂

/* report light time count */
void ReportLedLightTimeCount(void)
{
    IoTProfileService service;
    IoTProfileKV property;
    /* report red led light time count */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "AutoModuleRLedTC";
    property.iValue = GetLedStatus(RED_LED_AUTOMODE_TIMECOUNT);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    /* report yellow led light time count */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "AutoModuleYLedTC";
    property.iValue = GetLedStatus(YELLOW_LED_AUTOMODE_TIMECOUNT) ;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    /* report green led light time count */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "AutoModuleGLedTC";
    property.iValue = GetLedStatus(GREEN_LED_AUTOMODE_TIMECOUNT);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}
/* traffic light:2.auto module */
void SetupTrflAutoModule(HiTrafficLightMode currentMode, HiControlModeType currentType)
{
    IoTProfileService service;
    IoTProfileKV property;
    unsigned char status = 0;

    printf("traffic light:auto module\r\n");
    if (currentMode != TRAFFIC_AUTO_MODE) {
        printf("select current module is not the CONTROL_MODE\r\n");
        return HI_NULL;
    }
    /* report beep status */
    status = SetKeyStatus(TRAFFIC_AUTO_MODE);
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "AutoModule";
    if (ocBeepStatus == BEEP_ON) {
        property.value = "BEEP_ON";
    } else {
        property.value = "BEEP_OFF";
    }
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    /* report light time count */
    ReportLedLightTimeCount();
}

/* traffic light:3.human module */
void SetupTrflHumanModule(HiTrafficLightMode currentMode, HiControlModeType currentType)
{
    IoTProfileService service;
    IoTProfileKV property;
    unsigned char status = 0;

    printf("traffic light:human module\r\n");
    if (currentMode != TRAFFIC_HUMAN_MODE) {
        printf("select current module is not the CONTROL_MODE\r\n");
        return HI_NULL;
    }
    status = GetKeyStatus(TRAFFIC_HUMAN_MODE);
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "HumanModule";
    if (ocBeepStatus == BEEP_ON) {
        property.value = "BEEP_ON";
    } else {
        property.value = "BEEP_OFF";
    }
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    /* red led light time count */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "HumanModuleRledTC";
    property.iValue = GetLedStatus(RED_LED_HUMANMODE_TIMECOUNT);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    /* yellow led light time count */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "HumanModuleYledTC";
    property.iValue = GetLedStatus(YELLOW_LED_HUMANMODE_TIMECOUNT);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    /* green led light time count */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "HumanModuleGledTC";
    property.iValue = GetLedStatus(GREEN_LED_HUMANMODE_TIMECOUNT);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}

void TrafficLightStatusReport(HiTrafficLightMode currentMode, const TrflCallBackFunc msgReport)
{
    printf("tarffic light: reporting status...\r\n");
    switch (currentMode) {// currentMode = TRAFFIC_CONTROL_MODE = 0
        case TRAFFIC_CONTROL_MODE:
            // msgReport(TRAFFIC_CONTROL_MODE, NULL);// 输入 NULL ，默认就是"RED_ON"。
            if(red_state == 1 && green_state == 0){
                msgReport(TRAFFIC_CONTROL_MODE, RED_ON);
            }
            else if (red_state == 0 && green_state == 1)
            {
                msgReport(TRAFFIC_CONTROL_MODE, GREEN_ON);
            }
            break;
        case TRAFFIC_AUTO_MODE:
            msgReport(TRAFFIC_AUTO_MODE, NULL);
            break;
        case TRAFFIC_HUMAN_MODE:
            msgReport(TRAFFIC_HUMAN_MODE, NULL);
            break;
        default:
            break;
    }
    return HI_NULL;
}

static void ReportTrafficLightMsg(void)
{
    switch (GetKeyStatus(CURRENT_MODE)) {// 先获取 app_demo_multi_sample.c 中的全局变量 globalStaType.g_currentMode ，
    // 初始情况下默认返回0，所以必选第一个 case 
        case TRAFFIC_CONTROL_MODE:// TRAFFIC_CONTROL_MODE = 0
            TrafficLightStatusReport(TRAFFIC_CONTROL_MODE, SetupTrflControlModule);
            // SetupTrflControlModule 是一个函数，但是这里作为输入参数，该函数的输入参数是(TRAFFIC_CONTROL_MODE, NULL)。
            break;
        case TRAFFIC_AUTO_MODE:
            TrafficLightStatusReport(TRAFFIC_AUTO_MODE, SetupTrflAutoModule);
            break;
        case TRAFFIC_HUMAN_MODE:
            TrafficLightStatusReport(TRAFFIC_HUMAN_MODE, SetupTrflHumanModule);
            break;
        default:
            break;
    }
}

// ========================================================================= app_demo_histreaming above
// 以下连接 taurus 。

int SetUartRecvFlag(UartRecvDef def)
{
    if (def == UART_RECV_TRUE) {
        uartDefConfig.g_uartReceiveFlag = HI_TRUE;
    } else {
        uartDefConfig.g_uartReceiveFlag = HI_FALSE;
    }
    
    return uartDefConfig.g_uartReceiveFlag;
}

int GetUartConfig(UartDefType type)
{
    int receive = 0;

    switch (type) {
        case UART_RECEIVE_FLAG:
            receive = uartDefConfig.g_uartReceiveFlag;
            break;
        case UART_RECVIVE_LEN:
            receive = uartDefConfig.g_uartLen;
            break;
        default:
            break;
    }
    return receive;
}

void ResetUartReceiveMsg(void)
{
    (void)memset_s(uartDefConfig.g_receiveUartBuff, sizeof(uartDefConfig.g_receiveUartBuff),
        0x0, sizeof(uartDefConfig.g_receiveUartBuff));
}

unsigned char *GetUartReceiveMsg(void)
{
    return uartDefConfig.g_receiveUartBuff;
}

int StringToHex(char *str, unsigned char *out, unsigned int *outlen)
{
    char *p = str;
    char high = 0, low = 0;
    int tmplen = strlen(p), cnt = 0;
    tmplen = strlen(p);
    while (cnt < (tmplen / HIGH_NUM)) {
        high = ((*p > HIGH_ASCII) && ((*p <= 'F') || (*p <= 'f'))) ? *p - HIGH_NUM2 - HIGH_NUM3 : *p - HIGH_NUM2;
        low = (*(++ p) > HIGH_ASCII && ((*p <= 'F') || (*p <= 'f'))) ? *(p) - HIGH_NUM2 - HIGH_NUM3 : *(p) - HIGH_NUM2;
        out[cnt] = (((high & 0x0f) << HIGH_NUM4) | (low & 0x0f));
        p ++;
        cnt ++;
    }
    if (tmplen % HIGH_NUM != 0) {
        out[cnt] = ((*p > HIGH_ASCII) && ((*p <= 'F') || (*p <= 'f'))) ? *p - HIGH_NUM2 - HIGH_NUM3 : *p - HIGH_NUM2;
    }
    if (outlen != NULL) {
        *outlen = tmplen / HIGH_NUM + tmplen % HIGH_NUM;
    }
    return tmplen / HIGH_NUM + tmplen % HIGH_NUM;
}

/**
 * @berf The device side sends the characteristic value to the app side
 * @param struct LinkService* ar: histreaming LinkServer structural morphology
 * @param const char* property: characteristic value
 * @param char* value: send value to apps
 * @param int len: send value length
 */
static int GetStatusValue(struct LinkService* ar, const char* property, char* value, int len)
{
    (void)(ar);
    if (strcmp(property, "Status") == 0) {
    }
/*
 * if Ok return 0,
 * Otherwise, any error, return StatusFailure
 */
    return 0;
}
/**
 * @berf recv from app cmd
 * @berf Receive the message sent by the app, and operate the hi3861 device side accordingly
 * @param struct LinkService* ar: histreaming LinkServer structural morphology
 * @param const char* property: Eigenvalues sent by app
 * @param char* value: Value sent by app
 * @param int len: Length of APP sent
 */
static int ModifyStatus(struct LinkService* ar, const char* property, char* value, int len)
{
    (void)(ar);
    printf("Receive property: %s(value=%s, [%d])\n", property, value, len);
    if (property == NULL || value == NULL) {
        return -1;
    }
    if (memcpy_s(rev_buff, REV_BUFF_LEN, value, len) != 0) {
        return 0;
    }
    /* modify status property */
    /* colorful light module */
    printf("%s, %d\r\n",  rev_buff, len);

    StringToHex(rev_buff, hex_buff, &hex_len);
    uartDefConfig.g_uartLen = hex_len;
    (void)memcpy_s(uartDefConfig.g_receiveUartBuff, uartDefConfig.g_uartLen, hex_buff, uartDefConfig.g_uartLen);

    for (int i = 0; i < hex_len; i++) {
        printf("0x%x ", hex_buff[i]);
    }
    printf("\r\n");
    (void)SetUartRecvFlag(UART_RECV_TRUE);// UART_RECV_TRUE=0
/*
 * if Ok return 0,
 * Otherwise, any error, return StatusFailure
 */
    return 0;
}

/*
 * It is a Wifi IoT device
 */
static const char* g_wifiStaType = "Pegasus:Hi3861";
static const char* GetDeviceType(const struct LinkService* ar)
{
    (void)(ar);

    return g_wifiStaType;
}

static void *g_linkPlatform = NULL;

void* HistreamingOpen(void)
{
    LinkService* wifiIot = 0;
    LinkPlatform* link = 0;

    wifiIot = (LinkService*)malloc(sizeof(LinkService));
    if (!wifiIot) {
        printf("malloc wifiIot failure\n");
        return NULL;
    }
    wifiIot->get    = GetStatusValue;
    wifiIot->modify = ModifyStatus;
    wifiIot->type = GetDeviceType;

    link = LinkPlatformGet();
    if (!link) {
        printf("get link failure\n");
    }

    if (link->addLinkService(link, wifiIot, 1) != 0) {
        HistreamingClose(link);
        return NULL;
    }
    if (link->open(link) != 0) {
        HistreamingClose(link);
        return NULL;
    }
    /* cache link ptr */
    g_linkPlatform = (void*)(link);
    hi_free(0, wifiIot);
    return (void*)link;
}

void HistreamingClose(const char *link)
{
    LinkPlatform *linkPlatform = (LinkPlatform*)(link);
    if (!linkPlatform) {
        return;
    }

    linkPlatform->close(linkPlatform);

    if (linkPlatform != NULL) {
        LinkPlatformFree(linkPlatform);
    }
}

// 以上连接 taurus 。
// ========================================================================= app_demo_histreaming above



//////////////////////////////////////////////////////////////////////// 主线程如下

///< this is the demo main task entry, here we will set the wifi/cjson/mqtt ready ,and
///< wait if any work to do in the while
static void *DemoEntry(const char *arg)
{
    hi_watchdog_disable();
    WifiStaReadyWait();

    // 连接上 wifi 后就创建一个线程连接 taurus 如下
    osThreadAttr_t histreaming = {0};
    histreaming.stack_size = HISTREAMING_DEMO_TASK_STAK_SIZE;
    histreaming.priority = HISTREAMING_DEMO_TASK_PRIORITY;
    histreaming.name = (hi_char*)"histreaming_demo";
    if (osThreadNew((osThreadFunc_t)HistreamingOpen, NULL, &histreaming) == NULL) {
        printf("Failed to create histreaming task\r\n");
    }
    // 连接上 wifi 后就创建一个线程连接 taurus 如上

    CJsonInit();
    printf("cJsonInit init \r\n");
    IoTMain();// 在 iot_main.c 中，281。初始化 mqtt 参数并使用 mqtt 连接云平台。然后在一个循环中从全局
    // 变量 g_ioTAppCb.queueID 中获取上报属性数值的完整信息并存储在局部变量 msg 中。然后根据 msg 类型进行发布或者接收命令。
    IoTSetMsgCallback(DemoMsgRcvCallBack);// 在 iot_main.c 中，297。 启用 逐步检索分析云平台下发数据 的功能。
    // DemoMsgRcvCallBack 是一个函数，在146。把一个函数作为参数输入到 IoTSetMsgCallback ，并赋值给 iot_main.c 的全局
    // 结构体变量 g_ioTAppCb ，这样就可以在 iot_main.c 用 DemoMsgRcvCallBack 函数了。
    // 具体是在 iot_main.c 中，130的 IoTMsgProces() 函数中，当 msg 类型是 EN_IOT_MSG_RECV 时使用。
    /*
        int IoTSetMsgCallback(FnMsgCallBack msgCallback)
        {
            g_ioTAppCb.msgCallBack = msgCallback;
            return 0;
        }
    */

    // ======================================== my_led below
    LedControlTask();
    int send_times = 0;
    // ======================================== my_led above
    

/* 主动上报 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) {
        // /< here you could add your own works here--we report the data to the IoTplatform
        // hi_sleep(TASK_SLEEP_1000MS);// 延时1s
        // hi_sleep(3000);// 这个延时有用，控制了更新一次 msg 的频率，进而控制向平台上发数据的频率。

// ================================================================= 决定给平台发送数据的频率
        hi_sleep(1000);
// ================================================================= 决定给平台发送数据的频率

        // /< now we report the data to the iot platform
        // ReportTrafficLightMsg();// 566
        /*
            可能只是把需要发送的信息 payload （包括服务id，属性名称，属性数值）以及 qos ， topic 
            等和上报数据相关的信息都放到了 msg 里面，再统一存储到 iot_main.c 的 g_ioTAppCb.queueID 中，
            所以只是初始化或者更新，还没发送。iot_main.c 中有一个 osMessageQueueGet() 就是从
            全局变量 g_ioTAppCb.queueID 中获取上报属性数值的完整信息并存储在局部变量 msg 中。
        */

        if( (red_state==1 || green_state==1) && send_times == 0 ){// 这里用定时器中断控制可能更好
            ReportTrafficLightMsg();// 调用一次，才会更新一次 msg ，使用相关函数才能向平台发送数据。因为调用一次发送
        // 函数 IoTMsgProces 就会使用 hi_free(0, msg) ，所以 msg 就被释放了。
        }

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
        printf("[TrafficLight] Falied to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);