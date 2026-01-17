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

#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifi_connecter.h"
#include "lwip/netifapi.h"
#include "lwip/api_shell.h"
#include "lwip/api.h"
#include "lwip/ip4_addr.h"
#include "lwip/inet.h"
#include "cJSON.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "assist_demo.h"
#include "iot_pwm.h"
#include "iot_watchdog.h"
#include "iot_i2c.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include "hi_time.h"

/* 当前分数和状态 */
static int g_currentScore = 0;
static ScoreLevel g_currentLevel = SCORE_LEVEL_FAIL;
static BeepStatus g_beepStatus = BEEP_OFF;
static volatile BeepStatus g_beepTargetStatus = BEEP_OFF;  // 目标蜂鸣器状态

/* 按键控制相关变量 */
static volatile unsigned int g_buttonTick = 0;          // 按键时间戳
static volatile TempMuteStatus g_tempMuteStatus = TEMP_MUTE_OFF;  // 临时静音状态

/* 分数相关的消息处理 */
#define CN_COMMAND_INDEX                    "commands/request_id="
#define ASSIST_SCORE_PAYLOAD               "score"
#define ASSIST_SERVICE_ID_PAYLOAD          "ClassroomAssist"
#define ASSIST_BEEP_CONTROL                "BeepControl"
#define ASSIST_BEEP_ON                     "BEEP_ON"
#define ASSIST_BEEP_OFF                    "BEEP_OFF"

#define TASK_SLEEP_1000MS (1000)

/* GPIO控制函数 */
void GpioControl(unsigned int gpio, unsigned int id, IotGpioDir dir, IotGpioValue gpioVal, unsigned char val)
{
    IoSetFunc(gpio, val);
    IoTGpioSetDir(id, dir);
    IoTGpioSetOutputVal(id, gpioVal);
}

/* 设置LED颜色 */
void SetLedColor(LedColor color)
{
    switch (color) {
        case LED_RED:
            GpioControl(IOT_GPIO_INDEX_10, IOT_GPIO_INDEX_10,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE1, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_11, IOT_GPIO_INDEX_11,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_12, IOT_GPIO_INDEX_12,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            break;
        case LED_YELLOW:
            GpioControl(IOT_GPIO_INDEX_10, IOT_GPIO_INDEX_10,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_11, IOT_GPIO_INDEX_11,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_12, IOT_GPIO_INDEX_12,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE1, IO_FUNC_GPIO_OUT);
            break;
        case LED_GREEN:
            GpioControl(IOT_GPIO_INDEX_10, IOT_GPIO_INDEX_10,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_11, IOT_GPIO_INDEX_11,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE1, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_12, IOT_GPIO_INDEX_12,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            break;
        case LED_OFF:
        default:
            GpioControl(IOT_GPIO_INDEX_10, IOT_GPIO_INDEX_10,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_11, IOT_GPIO_INDEX_11,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            GpioControl(IOT_GPIO_INDEX_12, IOT_GPIO_INDEX_12,
                       IOT_GPIO_DIR_OUT, IOT_GPIO_VALUE0, IO_FUNC_GPIO_OUT);
            break;
    }
}

/* 设置蜂鸣器状态 */
void SetBeepStatus(BeepStatus status)
{
    IoTPwmInit(0); /* PWM0 */
    IoSetFunc(IOT_GPIO_INDEX_9, IO_FUNC_GPIO_9_PWM0_OUT); // set Gpio9 PWM
    IoTGpioSetDir(IOT_GPIO_INDEX_9, IOT_GPIO_DIR_OUT);
    
    g_beepTargetStatus = status;  // 设置目标状态
    
    if (status == BEEP_OFF) {
        // 直接关闭蜂鸣器
        IoTPwmStart(HI_PWM0, PWM_LOW_DUTY, PWM_CLK_160M / PWM_FULL_DUTY);
        g_beepStatus = BEEP_OFF;
    } else if (status == BEEP_ON) {
        // 直接开启蜂鸣器
        IoTPwmStart(HI_PWM0, HI_FRQ_31, PWM_CLK_160M / PWM_FULL_DUTY);
        g_beepStatus = BEEP_ON;
    }
    // BEEP_INTERMITTENT模式由BeepControlTask任务处理
}

/* 蜂鸣器硬件控制函数 */
static void SetBeepHardware(bool enable)
{
    if (enable) {
        IoTPwmStart(HI_PWM0, HI_FRQ_31, PWM_CLK_160M / PWM_FULL_DUTY);
    } else {
        IoTPwmStart(HI_PWM0, PWM_LOW_DUTY, PWM_CLK_160M / PWM_FULL_DUTY);
    }
}

/* 蜂鸣器控制任务 - 考虑临时静音状态 */
static void *BeepControlTask(const char *arg)
{
    (void)arg;  // 避免未使用参数警告
    bool beepHardwareState = false;
    
    while (1) {
        // 如果临时静音，强制关闭蜂鸣器
        if (g_tempMuteStatus == TEMP_MUTE_ON) {
            if (beepHardwareState) {
                SetBeepHardware(false);
                beepHardwareState = false;
                g_beepStatus = BEEP_OFF;
            }
            hi_sleep(100); // 静音期间短暂延时
            continue;
        }
        
        // 正常模式下的蜂鸣器控制
        if (g_beepTargetStatus == BEEP_INTERMITTENT) {
            // 间歇模式：响0.5秒，停0.5秒
            if (!beepHardwareState) {
                SetBeepHardware(true);
                beepHardwareState = true;
                g_beepStatus = BEEP_ON;
                hi_sleep(BEEP_ON_TIME_MS);
            } else {
                SetBeepHardware(false);
                beepHardwareState = false;
                g_beepStatus = BEEP_OFF;
                hi_sleep(BEEP_OFF_TIME_MS);
            }
        } else if (g_beepTargetStatus == BEEP_ON) {
            // 持续响模式
            if (!beepHardwareState) {
                SetBeepHardware(true);
                beepHardwareState = true;
                g_beepStatus = BEEP_ON;
            }
            hi_sleep(100); // 短暂延时，避免占用过多CPU
        } else { // BEEP_OFF
            // 关闭模式
            if (beepHardwareState) {
                SetBeepHardware(false);
                beepHardwareState = false;
                g_beepStatus = BEEP_OFF;
            }
            hi_sleep(100); // 短暂延时，避免占用过多CPU
        }
    }
    return NULL;
}

/* 根据分数获取等级 */
ScoreLevel GetScoreLevel(int score)
{
    if (score >= SCORE_EXCELLENT_THRESHOLD) {
        return SCORE_LEVEL_EXCELLENT;
    } else if (score >= SCORE_GOOD_THRESHOLD) {
        return SCORE_LEVEL_GOOD;
    } else if (score >= SCORE_POOR_THRESHOLD) {
        return SCORE_LEVEL_POOR;
    } else {
        return SCORE_LEVEL_FAIL;
    }
}

/* 处理分数数据 */
void ProcessScoreData(int score)
{
    ScoreLevel level = GetScoreLevel(score);
    BeepStatus beepStatus;
    
    g_currentScore = score;
    g_currentLevel = level;
    
    /* 每次处理新分数时，清除临时静音状态，重新自动判断 */
    g_tempMuteStatus = TEMP_MUTE_OFF;
    
    /* 根据分数等级设置LED颜色 */
    switch (level) {
        case SCORE_LEVEL_EXCELLENT:
            SetLedColor(LED_GREEN);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_6, "Grade: Excellent",
                       OLED_DISPLAY_STRING_TYPE_1);
            break;
        case SCORE_LEVEL_GOOD:
            SetLedColor(LED_YELLOW);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_6, "Grade: Good     ",
                       OLED_DISPLAY_STRING_TYPE_1);
            break;
        case SCORE_LEVEL_POOR:
            SetLedColor(LED_RED);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_6, "Grade: Poor     ",
                       OLED_DISPLAY_STRING_TYPE_1);
            break;
        case SCORE_LEVEL_FAIL:
            SetLedColor(LED_RED);
            OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_6, "Grade: Fail     ",
                       OLED_DISPLAY_STRING_TYPE_1);
            break;
    }
    
    /* 根据分数自动控制蜂鸣器（每次分数更新都重新判断） */
    if (score >= SCORE_BEEP_THRESHOLD) {
        beepStatus = BEEP_OFF;  // 分数高于预定值时关闭蜂鸣器
    } else {
        beepStatus = BEEP_INTERMITTENT;  // 分数低于预定值时使用间歇模式
    }
    SetBeepStatus(beepStatus);
    
    /* 显示分数 */
    char scoreStr[32];
    sprintf(scoreStr, "Score: %d      ", score);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_5, scoreStr, OLED_DISPLAY_STRING_TYPE_1);
    
    /* 显示蜂鸣器状态 */
    if (beepStatus == BEEP_INTERMITTENT) {
        OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Beep: INTERMITTENT",
                   OLED_DISPLAY_STRING_TYPE_1);
    } else if (beepStatus == BEEP_ON) {
        OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Beep: ON        ",
                   OLED_DISPLAY_STRING_TYPE_1);
    } else {
        OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Beep: OFF       ",
                   OLED_DISPLAY_STRING_TYPE_1);
    }
    
    IOT_LOG_DEBUG("Score: %d, Level: %d, Beep: %s\r\n", score, level, 
                  (beepStatus == BEEP_INTERMITTENT) ? "INTERMITTENT" : 
                  ((beepStatus == BEEP_ON) ? "ON" : "OFF"));
}

/* 消息接收回调函数 */
static void AssistMsgRcvCallBack(char *payload)
{
    IOT_LOG_DEBUG("PAYLOAD:%s\r\n", payload);
    
    /* 使用cJSON解析JSON格式的消息 */
    cJSON *json = cJSON_Parse(payload);
    if (json == NULL) {
        IOT_LOG_DEBUG("Failed to parse JSON payload\r\n");
        return;
    }
    
    /* 获取command_name字段 */
    cJSON *commandName = cJSON_GetObjectItem(json, "command_name");
    if (commandName != NULL && cJSON_IsString(commandName)) {
        if (strcmp(commandName->valuestring, "issue_score") == 0) {
            /* 解析分数 */
            cJSON *paras = cJSON_GetObjectItem(json, "paras");
            if (paras != NULL) {
                cJSON *scoreItem = cJSON_GetObjectItem(paras, "score");
                if (scoreItem != NULL && cJSON_IsNumber(scoreItem)) {
                    int score = (int)scoreItem->valuedouble;
                    IOT_LOG_DEBUG("Parsed score: %d\r\n", score);
                    ProcessScoreData(score);
                }
            }
        } else if (strcmp(commandName->valuestring, ASSIST_BEEP_CONTROL) == 0) {
            /* 蜂鸣器控制 */
            cJSON *paras = cJSON_GetObjectItem(json, "paras");
            if (paras != NULL) {
                cJSON *beepItem = cJSON_GetObjectItem(paras, "beep");
                if (beepItem != NULL && cJSON_IsString(beepItem)) {
                    if (strcmp(beepItem->valuestring, ASSIST_BEEP_ON) == 0) {
                        SetBeepStatus(BEEP_ON);
                    } else if (strcmp(beepItem->valuestring, ASSIST_BEEP_OFF) == 0) {
                        SetBeepStatus(BEEP_OFF);
                    }
                }
            }
        }
    }
    
    /* 释放JSON对象 */
    cJSON_Delete(json);
}

/* 主消息接收回调 */
static void DemoMsgRcvCallBack(int qos, const char *topic, char *payload)
{
    const char *requestID;
    char *tmp;
    IoTCmdResp resp;
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    
    /* 处理助教相关的操作 */
    AssistMsgRcvCallBack(payload);
    
    tmp = strstr(topic, CN_COMMAND_INDEX);
    if (tmp != NULL) {
        /* 处理命令响应 */
        requestID = tmp + strlen(CN_COMMAND_INDEX);
        resp.requestID = requestID;
        resp.respName = NULL;
        resp.retCode = 0;   /* 0 表示成功 */
        resp.paras = NULL;
        (void)IoTProfileCmdResp(CONFIG_DEVICE_PWD, &resp);
    }
    return;
}

/* 按键中断处理函数 - 临时静音功能 */
void ButtonInterrupt(const char *param)
{
    (void)param;  // 避免未使用参数警告
    unsigned int currentTick = hi_get_tick();
    unsigned int tickInterval = currentTick - g_buttonTick;
    
    printf("Button interrupt triggered\r\n");
    
    // 按键防抖处理
    if (tickInterval < KEY_INTERRUPT_PROTECT_TIME) {
        printf("Button interrupt ignored (debounce)\r\n");
        return;
    }
    
    g_buttonTick = currentTick;
    
    // 临时静音功能：只有当蜂鸣器正在间歇响时，按键才能临时关闭
    if (g_beepTargetStatus == BEEP_INTERMITTENT && g_tempMuteStatus == TEMP_MUTE_OFF) {
        // 临时静音当前的蜂鸣器响声
        g_tempMuteStatus = TEMP_MUTE_ON;
        OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7, "Beep: TEMP MUTED",
                   OLED_DISPLAY_STRING_TYPE_1);
        printf("Button: Temporarily muted beeper\r\n");
    } else {
        printf("Button: No action (beeper not in intermittent mode)\r\n");
    }
}

/* 按键初始化函数 */
void ButtonInit(void)
{
    unsigned int ret;
    
    // 初始化按键GPIO
    IoTGpioInit(BUTTON_GPIO);
    IoSetFunc(BUTTON_GPIO, IO_FUNC_GPIO_OUT);  // 设置为普通GPIO功能
    IoTGpioSetDir(BUTTON_GPIO, IOT_GPIO_DIR_IN);  // 设置为输入模式
    IoSetPull(BUTTON_GPIO, IOT_IO_PULL_UP);  // 设置上拉电阻
    
    // 注册按键中断，下降沿触发
    ret = IoTGpioRegisterIsrFunc(BUTTON_GPIO, IOT_INT_TYPE_EDGE,
                                IOT_GPIO_EDGE_FALL_LEVEL_LOW, ButtonInterrupt, NULL);
    if (ret == IOT_SUCCESS) {
        printf("Button GPIO%d interrupt registered successfully\r\n", BUTTON_GPIO);
        g_buttonTick = hi_get_tick();  // 初始化时间戳
    } else {
        printf("Failed to register button interrupt, error: %d\r\n", ret);
    }
}

/* 助教初始化 */
void AssistDemoInit(void)
{
    /* 初始化OLED显示 */
    IoTI2cInit(IOT_I2C_IDX_0, HI_I2C_IDX_BAUDRATE);
    IoTGpioInit(HI_GPIO_13);
    IoSetFunc(HI_GPIO_13, HI_I2C_SDA_SCL);
    IoTGpioInit(HI_GPIO_14);
    IoSetFunc(HI_GPIO_14, HI_I2C_SDA_SCL);
    
    OledInit();
    OledFillScreen(OLED_CLEAN_SCREEN);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_0, "Mode: Auto      ", OLED_DISPLAY_STRING_TYPE_1);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_1, "System Ready    ", OLED_DISPLAY_STRING_TYPE_1);
    
    /* 初始化LED和蜂鸣器 */
    SetLedColor(LED_OFF);
    SetBeepStatus(BEEP_OFF);
    
    /* 初始化按键 */
    ButtonInit();
    
    IOT_LOG_DEBUG("Assist Demo Initialized\r\n");
}

/* 主任务入口 */
static void *DemoEntry(const char *arg)
{
    hi_watchdog_disable();
    WifiStaReadyWait();
    CJsonInit();
    printf("cJsonInit init \r\n");
    IoTMain();
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    
    /* 初始化助教系统 */
    AssistDemoInit();
    
    /* 等待IoT连接稳定 */
    hi_sleep(TASK_SLEEP_1000MS * 3); /* 等待3秒 */
    
    /* 主循环 - 只处理接收到的消息，不主动发送任何数据 */
    while (1) {
        hi_sleep(TASK_SLEEP_1000MS);
        /* 主循环保持运行，专注于接收云平台下发的分数数据 */
        IOT_LOG_DEBUG("Waiting for score data from cloud platform...\r\n");
    }
}

/* 创建助教任务 */
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 28
#define CN_IOT_TASK_NAME "ASSISTDEMO"
#define CN_BEEP_TASK_STACKSIZE  0x800
#define CN_BEEP_TASK_PRIOR 29
#define CN_BEEP_TASK_NAME "BEEPCONTROL"

static void AppDemoIot(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    // 创建主助教任务
    attr.name = "ASSISTDEMO";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE;
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[ClassroomAssist] Failed to create ASSISTDEMO!\n");
    }
    
    // 创建蜂鸣器控制任务
    attr.name = "BEEPCONTROL";
    attr.stack_size = CN_BEEP_TASK_STACKSIZE;
    attr.priority = CN_BEEP_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)BeepControlTask, NULL, &attr) == NULL) {
        printf("[ClassroomAssist] Failed to create BEEPCONTROL!\n");
    }
}

SYS_RUN(AppDemoIot); 