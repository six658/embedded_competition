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
0617：
    2327：
        应用侧 cloud 向平台发送数据，通过平台转发给设备侧，控制设备的 OLED 显示，联动成功。
        设备侧向 liyue 的华为云账号的 IoT 平台发送当前红绿灯状态，再由平台转发给应用侧 cloud ，联动成功。应用侧好像是1s收
        到1个数据，因为数据库上最快也是1s一个数据。设备侧的发送好像没有延时，但是从终端打印结果来看，也不是很快，可能就是发
        送需要近1s。
0618：
    2000：
        实际上是更新数据的延时设置了1s，发送几乎不用时间的。
    2300：
        出现了一些问题，就是IO口可能重复初始化了，所以要把原先的都注释掉。但是又带来了 OLED 无法显示。
0619：
    2200：
        找到原因了，就是因为IO口重复初始化导致绿灯状态不太对，一开始无法亮，需要平台下发命令后才亮。然后 OLED 无法显示是因
        为我注释了OLED 初始化。还原 OLED 初始化后发现连不上平台了，因为有一个循环被我注释了，导致 OLED 不停刷新，导致其任
        务（连接平台）失效。所以需要自己添加一个 while 循环，注意不能是空循环，里面写一个延时1s。 
0701：
    2345：
        设置了 io 口输出控制继电器，进而控制红绿灯。
0703：
    0100：
        参考例程 histreaming_client_demo ，引入了连接 taurus 并接收 taurus 发送的数据的功能。然后通过这个功能控制警示灯
        亮灭。不过云平台控制的代码还保留着，所以会出现对 ioA5 引脚的重复初始化及其其他配置。现在已经将 app_demo_iot.c 中
        云平台对警示灯的控制注释了，主要就是 io 口的初始化和 WarningLightCntrolDemo() 函数。改为
        在 hisignalling_protocol.c 中，246的 HisignallingMsgHandle() 线程中根据 taurus 传来的数据实现对警示灯的控制。

0710：
    1913：
        之前引入了 taurus_pegasus 互联通信，但是只能 taurus 向 pegasus 发送， pegasus 接收。因为 taurus 没有接收相关的
        函数，所以不能接收 pegasus 发送的信息。所以 taurus 向 pegasus 发送暂时使用例程的方法实现， pegasus 向 taurus 发
        送使用 socket 的方法实现。
0711：
    0159：
        把 wifi 通信的例程全部删除，都用 socket 实现。
0714：
    1030：
        新增了向云平台发送警示灯实时状态，云平台直接控制警示灯这两个功能。云平台直接控制警示灯是在
        设备 3861_TrafficLight_1 中的服务ID TrafficLight 中的命令名称 BeepControl 的下发参数 BEEP_ON 中
        输入“2222”。但是云平台直接控制警示灯时板端不会把这个状态反馈给云平台。
0716：
    1606：
        新增了云平台直接控制警示灯时板端能将这个状态反馈给云平台。这里为了能看到云平台网页端的警示灯状态变化，云平台直接
        控制的时间改为5s。时间太短好像不会变。
0717：
    2247：
        尝试加入获取天气的代码。没成功，所以放弃了。
0722：
    0854：
        1、
        修改了原来的属性上报的具体属性值，下发命令以及具体的具体参数，并同步更新了云平台上面的设置。
        
        2、
        新增了云平台直接控制3861，进而控制3516音频播放的功能。云平台在下发命令中的 Audio_Control 中的下发参
        数 WARNING_AUDIO_ON 中下发“3333”，那么3861向3516发送播放“请佩戴头盔”；在 WARNING_AUDIO_ON 中下
        发“4444”，那么3861向3516发送播放“请不要闯红灯”。
        通过线程控制的，不过没有新增线程，因为板子带不动。发现创建4个 socket 线程会导致第4个无法创建。创建3个也会导致
        一些其他功能失效。所以目前就两个 socket 线程，一个收一个发。

        3、
        完善了 OLED 显示问题，字符数组长度最大为17，不能超过！！！修改了之前代码中的 "warnning" 拼写错误。

        问题：
        1、
        也设置了实时向云平台发送当前红绿灯状态、警示灯状态、音频状态。但是因为网页端显示延迟等原因，如果只某个状态信息
        只发送一次，那么是不会显示的。这个 bug 没解决。不过红绿灯的状态信息是有切换的，可能就是因为多次发送。不过存在
        2~3秒的显示延迟。
0723：
    1103：
        1、
        新增了云平台下发命令控制红绿灯延时时间或者常亮。具体如下：
        命令：Red_Green_Light_Control
        下发参数：GREEN_TIME RED_TIME
        控制绿灯时间的具体数值必须是大于6秒的整数才起作用，控制红灯时间的具体数值必须是大于10秒的整数才起作用。任意数字都可以。
        红绿灯常亮的具体数值都是“keep on”。

        2、
        通过控制更新向云平台发送状态信息的频率，实现了云平台网页端可以显示控制结果。不过存在几秒延时才显示。
0724：
    2306：
        修复了云平台控制绿灯常亮后云平台无法控制红绿灯的错误，以及云平台控制红绿灯常亮后板端没有向云平台发送正确的红绿灯状态。

在 iot_config 中修改 wifi 账号密码，在当前文件中修改客户端 3861 连接服务端 3516 的 ip 。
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

// wifi_tcp_socket 如下
#include <stdint.h>
// #include <stdio.h>
// #include <unistd.h>
#include <netdb.h>
// #include <stdlib.h>
// #include <string.h>

// #include "cmsis_os2.h"
// #include "ohos_init.h"
#include "lwip/api_shell.h"
#include "lwip/netifapi.h"
#include "lwip/sockets.h"
#include "wifi_device.h"
// #include "hi_gpio.h"
// #include "hi_io.h"
// #include "iot_gpio.h"
#include "hi_adc.h"
#include "hi_errno.h"
// wifi_tcp_socket 如上

#include<math.h>

/* report traffic light count */
unsigned char ocBeepStatus = BEEP_OFF;
static int g_iState = 0;

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */
#define IO_FUNC_GPIO_OUT 0

#define TRAFFIC_LIGHT_CMD_CONTROL_MODE      "ControlModule"// 属性名称

#define TRAFFIC_LIGHT_YELLOW_ON_PAYLOAD     "YELLOW_LED_ON"// 命令参数
#define TRAFFIC_LIGHT_RED_ON_PAYLOAD        "RED_LED_ON"
#define TRAFFIC_LIGHT_GREEN_ON_PAYLOAD      "GREEN_LED_ON"

#define WARNING_LIGHT_CONTROL               "Warning_Light_Control"
#define WARNING_LIGHT_ON                    "WARNING_LIGHT_ON"
#define WARNING_LIGHT_OFF                   "WARNING_LIGHT_OFF"
#define WARNING_LIGHT_ON_1111               "1111"
#define WARNING_LIGHT_ON_2222               "2222"

#define AUDIO_CONTROL                       "Audio_Control"
#define WARNING_AUDIO_ON                    "WARNING_AUDIO_ON"
#define PROPOGATE_AUDIO_ON                  "PROPOGATE_AUDIO_ON"
#define WARNING_AUDIO_OFF                   "WARNING_AUDIO_OFF"
#define WARNING_AUDIO_ON_3333               "3333"
#define WARNING_AUDIO_ON_4444               "4444"

#define RED_GREEN_LIGHT_CONTROL             "Red_Green_Light_Control"
#define GREEN_TIME                          "GREEN_TIME"
#define RED_TIME                            "RED_TIME"
#define GREEN_LIGHT_ALWAYS_ON               "keep on"
#define RED_LIGHT_ALWAYS_ON                 "keep on"

#define TASK_SLEEP_1000MS (1000)

// my_led below
// #define IOT_GPIO_IDX_10 10 // for hispark_pegasus 。 initial // 实测发现编号10对应的 D10 不行，好像二者不对应。

// 学长说的可以直接用外部连线，不用扩展板。而且确实不知道扩展板和
// 底板相对应的的原理图。学长说实测 A12 A11 A5 可用。已经测试过了，确实可用。 
#define IOT_GPIO_IDX_11 11 // redlight
#define IOT_GPIO_IDX_12 12 // greenlight
#define IOT_GPIO_IDX_5 5 // warninglight

// wifi_tcp_socket 如下
// #define TCP_SERVER_ADRESS  "192.168.43.51"// 要连接TCP服务器地址。这个是我的电脑连接我的手机热点后的 ip
// #define TCP_SERVER_ADRESS  "192.168.43.181"// 这个是散板连接我的手机热点后的 ip
// #define TCP_SERVER_ADRESS  "192.168.137.79"// 这个是完全板连接金晨手机热点后的 ip
// #define TCP_SERVER_ADRESS  "192.168.43.95"// 这个是完全板连接我的手机热点后的 ip
// #define TCP_SERVER_ADRESS  "192.168.43.216"// 这个是最新板板连接我的手机热点后的 ip
#define TCP_SERVER_ADRESS  "192.168.199.247"// 这个是最新板板连接金晨手机热点后的 ip 
#define TCP_PORT1 8888                    // 要连接 3516 TCP服务器的端口号，用于发送
#define TCP_PORT2 9999                    // 要连接 3516 TCP服务器的端口号，用于接收
#define TCP_PORT3 8899                    // 要连接 3516 TCP服务器的端口号，用于发送
#define TCP_PORT4 9988                    // 要连接 3516 TCP服务器的端口号，用于接收
// wifi_tcp_socket 如上

static int red_state = 0;
static int green_state = 0;
// my_led above

// Warning_flag
static int warning_light_flag_1 = 0;// 用于 wifi_tcp_socket 控制警示灯
static int warning_light_flag_2 = 0;// 用于向云平台发送警示灯实时状态
static int warning_light_flag_3 = 0;// 用于云平台直接控制警示灯
static int warning_light_flag_4 = 0;// 用于云平台直接控制警示灯状态后板端向云平台上报控制结果
static int warning_light_flag_5 = 0;// 用于控制更新向云平台上报当前红绿灯工作状态的频率

static int warning_audio_flag_0 = 0;// 用于云平台控制音频播放“请佩戴头盔”
static int warning_audio_flag_1 = 0;// 用于云平台控制音频播放“请不要闯红灯”
static int warning_audio_flag_2 = 0;// 用于把3861实时接收3516发送的音频状态上报给云平台
static int warning_audio_flag_3 = 0;// 用于云平台通过控制3861间接控制3516音频播放后，3861板端向云平台上报音频当前状态
static int warning_audio_flag_4 = 0;// 用于控制更新向云平台上报当前音频工作状态的频率，为了能在云平台的网页显示，一个状态需要
// 保存几秒，所以这里当 warning_audio_flag_2 = 1 后3秒保持上报状态，不更新。
// Warning_flag

// wifi_tcp_socket 如下
int sock_fd1;
int sock_fd2;
int sock_fd3;
int sock_fd4;
int addr_length;
char strbuff_light_state[32];
char strbuff_audio_state[32];
// wifi_tcp_socket 如上

// 云平台控制红绿灯时长如下
static int green_time = 11;
static int red_time = 15;
// 云平台控制红绿灯时长如上

// ======================================== my_led below
static void *LedCntrolDemo(const char *arg)
{
    (void)arg;
    hi_sleep(1000*3);
    printf("先延时3s， LedTask start\r\n");
    // 配置GPIO引脚号和输出值
    while (1)
    {
        // // 分别控制一红一绿两个 LED灯，用面包板模拟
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
        // // 分别控制一红一绿两个 LED灯，用面包板模拟
        
        // // 用两个继电器，为了实现红绿灯闪烁
        if(green_time == 1){
            IoTGpioSetOutputVal(IOT_GPIO_IDX_11, IOT_GPIO_VALUE1);// 输出高电平，常开继电器断开，红灯灭
            IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE0);// 输出低电平，常开继电器导通，绿灯亮
            red_state = 0;green_state = 1;
            hi_sleep(1000); 
        } else if(red_time > 10 && green_time > 6){
            IoTGpioSetOutputVal(IOT_GPIO_IDX_11, IOT_GPIO_VALUE1);// 输出高电平，常开继电器断开，红灯灭
            IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE0);// 输出低电平，常开继电器导通，绿灯亮
            red_state = 0;green_state = 1;
            hi_sleep(1000*green_time);
            for(int i = 0; i < 2; i++) {
                IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE1);
                hi_sleep(1000);
                IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE0);
                hi_sleep(1000);
            }

            IoTGpioSetOutputVal(IOT_GPIO_IDX_11, IOT_GPIO_VALUE0);
            IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE1);
            red_state = 1;green_state = 0;
            hi_sleep(1000*red_time);
        } else {// if(red_time == 1)
            IoTGpioSetOutputVal(IOT_GPIO_IDX_11, IOT_GPIO_VALUE0);
            IoTGpioSetOutputVal(IOT_GPIO_IDX_12, IOT_GPIO_VALUE1);
            red_state = 1;green_state = 0;
            hi_sleep(1000);
        }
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
        if(warning_light_flag_1 == 1 || warning_light_flag_3 == 1){
            IoTGpioSetOutputVal(IOT_GPIO_IDX_5, IOT_GPIO_VALUE0);// 低电平触发继电器，警示灯高亮
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Warning Light on",
                OLED_DISPLAY_STRING_TYPE_1);

            if(warning_light_flag_1 == 1) hi_sleep(1000*2);
            else if(warning_light_flag_3 == 1) hi_sleep(1000*5);

            IoTGpioSetOutputVal(IOT_GPIO_IDX_5, IOT_GPIO_VALUE1);// 警示灯熄灭
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "WarningLight off",
                OLED_DISPLAY_STRING_TYPE_1);

            if(warning_light_flag_1 == 1) warning_light_flag_1 = 0;
            if(warning_light_flag_3 == 1) warning_light_flag_3 = 0;
        }
        hi_sleep(10);// 10ms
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
    IoTGpioInit(IOT_GPIO_IDX_5);// 警示灯
    // 设置GPIO为输出方向
    IoTGpioSetDir(IOT_GPIO_IDX_11, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_GPIO_IDX_12, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(IOT_GPIO_IDX_5, IOT_GPIO_DIR_OUT);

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

    // ================================================================= 警示灯控制线程如下
    // // 因为直接使用了 hisignalling_protocol.c 中的接收 taurus 发送的指令控制警示灯，所以把这个线程注释掉。
    // // 现在修改为 app_demo_iot.c 中接收 taurus socket 发送的指令控制警示灯，所以启用这个线程。
    attr1.name = "WarningLightCntrolDemo";
    attr1.attr_bits = 0U;
    attr1.cb_mem = NULL;
    attr1.cb_size = 0U;
    attr1.stack_mem = NULL;
    attr1.stack_size = 1024; /* 堆栈大小为1024 */
    attr1.priority = osPriorityNormal;
    if (osThreadNew((osThreadFunc_t)WarningLightCntrolDemo, NULL, &attr1) == NULL) {
        printf("[LedExample] Failed to create WarningLightCntrolTask!\n");
    }
    // ================================================================= 警示灯控制线程如上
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
    printf("打印接收到的 payload ，打印接收到的 payload ，打印接收到的 payload \n");
    IOT_LOG_DEBUG("PAYLOAD:%s\r\n", payload);
    printf("打印接收到的 payload ，打印接收到的 payload ，打印接收到的 payload \n");
    /*
    云平台下发命令的完整数据：
    {"paras":{"RED_TIME":"1"},"service_id":"TrafficLight","command_name":"Red_Green_Light_Control"}
    
    {"paras":{"RED_TIME":" 到这里长度22。
    
    [DEBUG][TrafficLightMsgRcvCallBack] 
    PAYLOAD:{
        "paras":{"RED_TIME":"1"},"service_id":"TrafficLight","command_name":"Red_Green_Light_Control"
    }

    */ 
    if (strstr(payload, TRAFFIC_LIGHT_CMD_CONTROL_MODE) != NULL) {// 通过属性 ControlModule 下发命令
        currentMode = SetKeyStatus(TRAFFIC_CONTROL_MODE);// TRAFFIC_CONTROL_MODE = 0，
        // 输入模式0，赋给 app_demo_multi_sample.c 中的全局变量 globalStaType.g_currentMode ，再返回并赋值给 currentMode 。
        if (strstr(payload, TRAFFIC_LIGHT_YELLOW_ON_PAYLOAD) != NULL) { // YELLOW_LED_ON
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "2.Yellow On     ",
                        OLED_DISPLAY_STRING_TYPE_1); /* 0, 7, xx, 1 */
        } else if (strstr(payload, TRAFFIC_LIGHT_RED_ON_PAYLOAD) != NULL) { // RED_LED_ON
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "1.Red On        ",
                        OLED_DISPLAY_STRING_TYPE_1);  /* 0, 7, xx, 1 */
        } else if (strstr(payload, TRAFFIC_LIGHT_GREEN_ON_PAYLOAD) != NULL) { // GREEN_LED_ON
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "3.Green On      ",
                        OLED_DISPLAY_STRING_TYPE_1); /* 0, 7, xx, 1 */
        }
        TrafficLightAppOption(currentMode, currentType);// 受平台控制， currentMode 变化了，所以作为输入，在下层函数更新 Mode。
        // 但是统一传入 currentType = 0
    } else if (strstr(payload, WARNING_LIGHT_CONTROL) != NULL) { // Warning_Light_Control
        if (strstr(payload, WARNING_LIGHT_ON) != NULL){
            if((strstr(payload, WARNING_LIGHT_ON_1111) != NULL)){
                // warning_light_flag = 1;// 停用服务器通过云平台控制警示灯的功能。
                OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Warning Light on",
                    OLED_DISPLAY_STRING_TYPE_1);
            } else if((strstr(payload, WARNING_LIGHT_ON_2222) != NULL)){
                
                warning_light_flag_3 = 1;// 再设置一个变量，启用云平台直接控制警示灯的功能。和 wifi_tcp_socket 控制是并行的。
                warning_light_flag_4 = 1;// 用于云平台直接控制警示灯状态后板端向云平台上报控制结果
                // warning_light_flag_5 = 5;// 可以显示，但是消失时间有点长
                warning_light_flag_5 = 4;// 可以显示
                // warning_light_flag_5 = 3;// 不能显示

                OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Warning Light on",
                    OLED_DISPLAY_STRING_TYPE_1);
            }
        } else if (strstr(payload, WARNING_LIGHT_OFF) != NULL) {
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "WarningLight off",
                OLED_DISPLAY_STRING_TYPE_1);
        }
    } else if (strstr(payload, AUDIO_CONTROL) != NULL) { // Audio_Control 
        if (strstr(payload, WARNING_AUDIO_ON) != NULL){// 控制播放警示音频
            if((strstr(payload, WARNING_AUDIO_ON_3333) != NULL)){// 请佩戴头盔
                warning_audio_flag_0 = 1;// 用于云平台控制音频播放“请佩戴头盔”
                warning_audio_flag_3 = 1;
                // warning_audio_flag_4 = 8;// 可以显示，但是消失时间有点长
                warning_audio_flag_4 = 6;// 可以显示，消失时间还行
                // warning_audio_flag_4 = 5;// 不能显示
                OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "note3516audio1on",
                    OLED_DISPLAY_STRING_TYPE_1);    
            }
            if((strstr(payload, WARNING_AUDIO_ON_4444) != NULL)){// 请不要闯红灯
                warning_audio_flag_1 = 1;// 用于云平台控制音频播放“请不要闯红灯”
                warning_audio_flag_3 = 1;
                warning_audio_flag_4 = 6;
                OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "note3516audio2on",
                    OLED_DISPLAY_STRING_TYPE_1);
            }
        } else if (strstr(payload, PROPOGATE_AUDIO_ON) != NULL) {// 控制播放具体那种宣传音频
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "PropogateAudioon",
                OLED_DISPLAY_STRING_TYPE_1);
        }
    } else if (strstr(payload, RED_GREEN_LIGHT_CONTROL) != NULL) { // Audio_Control 

        // ////////////////////////////////// 以下获取具体数值
        int len = 30, i = 0, j = 0, count = 0, wei[20] = {0}, num[20] = {0}, times = 0;
        int ctoi = 0, befctoi = 0;
        // printf(" \t *** %s *** \t\n", payload[i + 53]);// error
        // printf(" \t *** %s *** \t\n", *(payload + i + 53));// error
        // for(i = 0; i < len + 1; i ++)
        // {
        //     // printf(" \t *** %c *** \t\n", payload[i + 53]);// right，从 t 开始打印
        //     printf(" \t *** %c *** \t\n", *(payload + i));// right，从 { 开始打印
        // }
        for(i = 0; i < len + 1; i ++)
        {
            if(payload[i] >= '0' && payload[i] <= '9') {
                ctoi = 1; printf(" \t *** %d *** \t\n", ctoi);
            } else {
                ctoi = 0;
            } 
            if(befctoi == 0 && ctoi == 1) {// 上升沿 
                wei[count] = payload[i] - '0';
                printf(" \t *** wei[%d] = %d *** \t\n", count, wei[count]);
                befctoi = 1;
                count ++;
            } else if(befctoi == 1 && ctoi == 1) {// 高位
                wei[count] = payload[i] - '0';
                count ++;
            } else if(befctoi == 1 && ctoi == 0) {// 下降沿
                printf(" \t *** count = %d *** \t\n", count);
                for(j = 0; j < count; j ++)
                {
                    // num[times] += wei[j] * (10 ^ (count - j - 1));// 结果不对，比如本来是8，结果得到80， count 是对的
                    num[times] += wei[j] * pow(10, count - j - 1);// right
                    printf(" \t *** num[%d] = %d *** \t\n", count, num[times]);
                }
                times ++;
                befctoi = 0;
                count = 0;
            }
        }

        printf("检测到 %d 个数字 \n", times);
        for(i = 0; i < times; i ++)
        {
            printf("num[%d] = %d \n", i, num[i]);
        }
        // ////////////////////////////////// 以上获取具体数值

        if (strstr(payload, GREEN_TIME) != NULL){// 控制绿灯时间
            if((strstr(payload, GREEN_LIGHT_ALWAYS_ON) != NULL)){// 绿灯常亮
                green_time = 1;red_time = 0;
                OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "green light long",
                    OLED_DISPLAY_STRING_TYPE_1);
            } else if(num[0] > 6){
                green_time = num[0];
                OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "green light vary",
                    OLED_DISPLAY_STRING_TYPE_1);
            }
        } else if (strstr(payload, RED_TIME) != NULL) {// 控制红灯时间
            if((strstr(payload, RED_LIGHT_ALWAYS_ON) != NULL)){// 红灯常亮
                red_time = 1;green_time = 0;
                OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "red light long  ",
                    OLED_DISPLAY_STRING_TYPE_1);
            } else if(num[0] > 10){
                red_time = num[0];
                OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "red light vary  ",
                    OLED_DISPLAY_STRING_TYPE_1);
            }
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
        GREEN_ON,
        WARNING_LIGHT_ON,
        WARNING_LIGHT_OFF
    } HiControlModeType;
*/
    IoTProfileService service;
    IoTProfileKV property;
    unsigned char status = 0;

    printf("traffic light:control module\r\n");
    if (currentMode != TRAFFIC_CONTROL_MODE) {// 初始 currentMode = TRAFFIC_CONTROL_MODE
        printf("select current module is not the TRAFFIC_CONTROL_MODE\r\n");
        return HI_NULL;
    }
    status = SetKeyStatus(TRAFFIC_CONTROL_MODE);// TRAFFIC_CONTROL_MODE = 0
    // 在 app_demo_multi_sample.c 中设置全局变量 globalStaType.g_currentType = TRAFFIC_CONTROL_MODE = 0

    ////////////////////////////////////////////////////////////////
    /* report Traffic_LED status */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;// < must be ended with '\0'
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
    /* report Warning_light status */ // 将向云平台发送蜂鸣器实时状态修改为发送警示灯实时状态。在云平台新增属性 Warning_light 。
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "warning_light";
    if (warning_light_flag_2 == 1 || warning_light_flag_4 == 1) {
        for(int i = 0; i < 1; i ++) {
            printf(" ********* warning_light_flag_2 = %d ********* \n", warning_light_flag_2);
            printf(" ********* warning_light_flag_4 = %d ********* \n", warning_light_flag_4);
        }
        property.value = "ON";// "WARNING_LIGHT_ON" 是发送内容，太长了网页端显示不全，所以短点就行了
        if(warning_light_flag_5 <= 0){
            if(warning_light_flag_2 == 1) warning_light_flag_2 = 0;
            if(warning_light_flag_4 == 1) warning_light_flag_4 = 0;
        }
    } 
    else if (warning_light_flag_2 == 0) {
        property.value = "OFF";
    }
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    ////////////////////////////////////////////////////////////////

    ////////////////////////////////////////////////////////////////
    /* report audio status */ // 向云平台发送音频实时状态。在云平台新增属性 audio 。
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "audio";
    if (warning_audio_flag_2 == 1 || warning_audio_flag_3 == 1) {
        for(int i = 0; i < 1; i ++) {
            printf(" ********* warning_audio_flag_2 = %d ********* \n", warning_audio_flag_2);
            printf(" ********* warning_audio_flag_3 = %d ********* \n", warning_audio_flag_3);
            printf(" ********* warning_audio_flag_4 = %d ********* \n", warning_audio_flag_4);
        }
        property.value = "AUDIO_ON";
        if(warning_audio_flag_4 <= 0){
            if(warning_audio_flag_2 == 1) warning_audio_flag_2 = 0;
            if(warning_audio_flag_3 == 1) warning_audio_flag_3 = 0;
        }
    }
    else if (warning_audio_flag_2 == 0) {
        property.value = "AUDIO_OFF";
    }
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    ////////////////////////////////////////////////////////////////

}
// ================================================================= currentType 感觉有问题，没懂

/* report light time count */
void ReportLedLightTimeCount(void)// // useless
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

/* traffic light:2.auto module */ // // useless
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

/* traffic light:3.human module */ // // useless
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
                if(red_state == 1 && green_state == 0){
                    msgReport(TRAFFIC_CONTROL_MODE, RED_ON);// 这里的参数 msgReport 其实是一个函数 
                    // SetupTrflControlModule(HiTrafficLightMode currentMode, HiControlModeType currentType)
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

static void ReportTrafficLightMsg(void){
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

// ================================================================= 使用 tcp 向 taurus 发送数据如下
static void TCPClientTask1(void) {// 发送红绿灯状态信息或者音频控制信号
    // // 需要保证 wifi 已连接。
    int ret;
    // 服务器的地址信息
    struct sockaddr_in send_addr;
    socklen_t addr_length = sizeof(send_addr);

    // 创建socket
    if ((sock_fd1 = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        printf("create socket 111 failed! \n");
    }

    //初始化预连接的服务端地址
    send_addr.sin_family = AF_INET;
    send_addr.sin_port = htons(TCP_PORT1);
    send_addr.sin_addr.s_addr = inet_addr(TCP_SERVER_ADRESS);
    addr_length = sizeof(send_addr);

    while(1){
        ret = connect(sock_fd1, (struct sockaddr *)&send_addr, addr_length);
        if(ret != 0){
            printf("connect 3516 111 error \n");
        }
        else{
            for(int i = 0; i < 4; i ++){
                printf("connect to socket 111 successfully! \n");
            }
            break;
        }
        usleep(500000);
    }

    int num0;int send_aduio_control_flag = 0;
    while(1){
        // // 以下发送红绿灯状态
        // printf("red_state is %d \n", red_state);
        bzero(&strbuff_light_state, sizeof(strbuff_light_state));
        sprintf(strbuff_light_state, "%d%d", red_state, red_state);
        // 如果是红灯，那么给 taurus 发送"1"，如果是绿灯，发送"0"。
        
        if ((ret = send(sock_fd1, strbuff_light_state, strlen(strbuff_light_state), 0)) <= 0) {
            printf("send light_state error \n");
        }
        // printf("send light_state, ret: %d \n", ret);
        // // 以上发送红绿灯状态

        // // 以下发送音频控制信号
        // printf("warning_audio_flag_0 = %d, warning_audio_flag_1 = %d \n", warning_audio_flag_0, warning_audio_flag_1);
        bzero(&strbuff_audio_state, sizeof(strbuff_audio_state));
        if(warning_audio_flag_0 == 1){
            sprintf(strbuff_audio_state, "%d%d", num0 + 3, num0 + 3);// 33
            warning_audio_flag_0 = 0;send_aduio_control_flag = 1;
        }
        else if(warning_audio_flag_1 == 1){
            sprintf(strbuff_audio_state, "%d%d", num0 + 4, num0 + 4);// 44
            warning_audio_flag_1 = 0;send_aduio_control_flag = 1;
        }
        if(send_aduio_control_flag == 1){// 发送频率相对于红绿灯状态信息来说太短了，所以多发几次
            for(int i = 0; i < 5; i ++){
                if ((ret = send(sock_fd1, strbuff_audio_state, strlen(strbuff_audio_state), 0)) <= 0) {
                    printf("send audio_state error \n");
                }
                printf("send audio_state i = %d \n", i);
                usleep(10000);
            }
            send_aduio_control_flag = 0;
            usleep(100000);
        }
        // printf("send audio_state, ret: %d \n", ret);
        // // 以上发送音频控制信号

        usleep(200000);
    }

    closesocket(sock_fd1);//关闭这个 socket
}

static void TCPClientTask3(void) {// 发送音频控制信号。不能和 TCPClientTask1 共存，否则云平台下发数据就收不到了。
    
}
// ================================================================= 使用 tcp 向 taurus 发送数据如上

// ================================================================= 使用 tcp 接收 taurus 发送的数据如下
static void TCPClientTask2(void) {// 接收警示灯控制信号和音频状态信息
    // // 需要保证 wifi 已连接。
    int ret;
    // 服务器的地址信息
    struct sockaddr_in send_addr;
    socklen_t addr_length = sizeof(send_addr);
    char recvbuf[512];
    // uint8_t recvbuf[512];

    // 创建socket
    if ((sock_fd2 = socket(AF_INET, SOCK_STREAM, 0)) == -1) {
        printf("create socket 222 failed! \n");
    }

    //初始化预连接的服务端地址
    send_addr.sin_family = AF_INET;
    send_addr.sin_port = htons(TCP_PORT2);
    send_addr.sin_addr.s_addr = inet_addr(TCP_SERVER_ADRESS);
    addr_length = sizeof(send_addr);

    while(1){
        ret = connect(sock_fd2, (struct sockaddr *)&send_addr, addr_length);
        if(ret != 0){
            printf("connect 3516 222 error \n");
        }
        else{
            for(int i = 0; i < 4; i ++){
                printf("connect to socket 222 successfully! \n");
            }
            break;
        }
        usleep(500000);
    }

    while(1){
        // // 以下接收
        memset(recvbuf, 0x0, sizeof(recvbuf));// 接收缓冲区清零
        // for(int j = 0; j < 2;j ++)
        // {
        //     printf(" wifi_tcp_222_socket_3516_3861 ********* 3861 recv data send by 3516 ********* \n");
        // }
        ret = recv(sock_fd2, &recvbuf, sizeof(recvbuf), 0);// 读数据
        if (0 == strncmp("22", recvbuf, 2)) {
            warning_light_flag_1 = 1;// 用于 wifi_tcp_socket 控制警示灯
            warning_light_flag_2 = 1;// 用于向云平台发送警示灯实时状态
            warning_light_flag_5 = 5;
            for(int i = 0; i < 2; i ++){
                printf("警示灯亮起 警示灯亮起 警示灯亮起 警示灯亮起 警示灯亮起 \n");
            }
        }
        else if (0 == strncmp("44", recvbuf, 2)) {
            warning_audio_flag_2 = 1;// 用于向云平台发送音频实时状态
            warning_audio_flag_4 = 8;
            for(int i = 0; i < 2; i ++){
                printf("音频正在工作 音频正在工作 音频正在工作 音频正在工作 \n");
            }
        }
        usleep(200000);
        // // 以上接收
    }

    closesocket(sock_fd2);//关闭这个 socket
}

static void TCPClientTask4(void) {// 接收音频状态信息。不能和 TCPClientTask1 共存，否则云平台下发数据就收不到了。

}
// ================================================================= 使用 tcp 接收 taurus 发送的数据如上


//////////////////////////////////////////////////////////////////////// 主线程如下

///< this is the demo main task entry, here we will set the wifi/cjson/mqtt ready ,and
///< wait if any work to do in the while
static void *DemoEntry(const char *arg)
{
    hi_watchdog_disable();
    WifiStaReadyWait();

    CJsonInit();
    printf("cJsonInit init \r\n");
    IoTMain();// 在 iot_main.c 中，281。初始化 mqtt 参数并使用 mqtt 连接云平台。然后在一个循环中从全局
    // 变量 g_ioTAppCb.queueID 中获取上报属性数值的完整信息并存储在局部变量 msg 中。然后根据 msg 类型进行发布或者接收命令。
    IoTSetMsgCallback(DemoMsgRcvCallBack);// 在 iot_main.c 中，297。 启用逐步检索分析云平台下发数据 的功能。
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
    LedControlTask();// 在这个函数里面创建了两个线程，分别用来控制红绿灯和警示灯
    // ======================================== my_led above
    
// // 3516 和 3861 通信如下
    // ========= 法二如下，采用 socket 通信，创建了发送和接收两个线程
    osThreadAttr_t attr_tcp_client1;
    attr_tcp_client1.name = "TCPClientTask1";
    attr_tcp_client1.attr_bits = 0U;
    attr_tcp_client1.cb_mem = NULL;
    attr_tcp_client1.cb_size = 0U;
    attr_tcp_client1.stack_mem = NULL;
    attr_tcp_client1.stack_size = 10240;
    // attr_tcp_client1.stack_size = 4096;
    attr_tcp_client1.priority = osPriorityNormal;
    if (osThreadNew((osThreadFunc_t)TCPClientTask1, NULL, &attr_tcp_client1) == NULL) {
        printf("[TCPClientDemo] Falied to create TCPClientTask1! \n");
    }

    osThreadAttr_t attr_tcp_client2;
    attr_tcp_client2.name = "TCPClientTask2";
    attr_tcp_client2.attr_bits = 0U;
    attr_tcp_client2.cb_mem = NULL;
    attr_tcp_client2.cb_size = 0U;
    attr_tcp_client2.stack_mem = NULL;
    attr_tcp_client2.stack_size = 10240;
    // attr_tcp_client1.stack_size = 4096;
    attr_tcp_client2.priority = osPriorityNormal;
    if (osThreadNew((osThreadFunc_t)TCPClientTask2, NULL, &attr_tcp_client2) == NULL) {
        printf("[TCPClientDemo] Falied to create TCPClientTask2! \n");
    }

    // osThreadAttr_t attr_tcp_client3;
    // attr_tcp_client3.name = "TCPClientTask3";
    // attr_tcp_client3.attr_bits = 0U;
    // attr_tcp_client3.cb_mem = NULL;
    // attr_tcp_client3.cb_size = 0U;
    // attr_tcp_client3.stack_mem = NULL;
    // attr_tcp_client3.stack_size = 10240;
    // // attr_tcp_client1.stack_size = 4096;
    // attr_tcp_client3.priority = osPriorityNormal;
    // if (osThreadNew((osThreadFunc_t)TCPClientTask3, NULL, &attr_tcp_client3) == NULL) {
    //     printf("[TCPClientDemo] Falied to create TCPClientTask3! \n");
    // }

    // osThreadAttr_t attr_tcp_client4;
    // attr_tcp_client4.name = "TCPClientTask4";
    // attr_tcp_client4.attr_bits = 0U;
    // attr_tcp_client4.cb_mem = NULL;
    // attr_tcp_client4.cb_size = 0U;
    // attr_tcp_client4.stack_mem = NULL;
    // attr_tcp_client4.stack_size = 10240;
    // // attr_tcp_client1.stack_size = 4096;
    // attr_tcp_client4.priority = osPriorityNormal;
    // if (osThreadNew((osThreadFunc_t)TCPClientTask4, NULL, &attr_tcp_client4) == NULL) {
    //     printf("[TCPClientDemo] Falied to create TCPClientTask4! \n");
    // }
    // ========= 法二如上，采用 socket 通信，创建了发送和接收两个线程
// // 3516 和 3861 通信如上

/* 主动上报 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) {
        // /< here you could add your own works here--we report the data to the IoTplatform
        // hi_sleep(TASK_SLEEP_1000MS);// 延时1s
        // hi_sleep(3000);// 这个延时有用，控制了更新一次 msg 的频率，进而控制向平台上发数据的频率。

// ================================================================= 决定给平台发送数据的频率
        hi_sleep(1000);// 1s
        // hi_sleep(800);// 0.8s
        if(warning_audio_flag_4 > 0) warning_audio_flag_4 = warning_audio_flag_4 - 1;
        if(warning_light_flag_5 > 0) warning_light_flag_5 = warning_light_flag_5 - 1;
// ================================================================= 决定给平台发送数据的频率

        // /< now we report the data to the iot platform
        // ReportTrafficLightMsg();//
        /*
            可能只是把需要发送的信息 payload （包括服务id，属性名称，属性数值）以及 qos ， topic 
            等和上报数据相关的信息都放到了 msg 里面，再统一存储到 iot_main.c 的 g_ioTAppCb.queueID 中，
            所以只是初始化或者更新，还没发送。iot_main.c 中有一个 osMessageQueueGet() 就是从
            全局变量 g_ioTAppCb.queueID 中获取上报属性数值的完整信息并存储在局部变量 msg 中。
        */

        if(red_state == 1 || green_state == 1){// 这里用定时器中断控制可能更好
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
    attr.stack_size = CN_IOT_TASK_STACKSIZE;// 4096
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[TrafficLight] Falied to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);