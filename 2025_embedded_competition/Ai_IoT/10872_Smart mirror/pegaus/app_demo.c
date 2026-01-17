#include <hi_task.h>
#include <string.h>
#include <hi_wifi_api.h>
#include <hi_mux.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include <hi_time.h>
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "voice_mp3_control.h"

#define TAKE_THE_INITIATIVE_TO_REPORT
#define ONE_SECOND                          (1000)

#define CN_COMMADN_INDEX                    "commands/request_id="
#define WECHAT_SUBSCRIBE_LIGHT              "light"
#define WECHAT_SUBSCRIBE_LIGHT_ON_STATE     "1"
#define WECHAT_SUBSCRIBE_LIGHT_OFF_STATE    "0"

#define WECHAT_SUBSCRIBE_MUSIC              "music"
#define WECHAT_SUBSCRIBE_MUSIC_PLAY         "play"
#define WECHAT_SUBSCRIBE_MUSIC_PAUSE        "pause"
#define WECHAT_SUBSCRIBE_MUSIC_NEXT         "next"
#define WECHAT_SUBSCRIBE_MUSIC_PREV         "prev"
#define WECHAT_SUBSCRIBE_MUSIC_STOP         "stop"
#define WECHAT_SUBSCRIBE_MUSIC_VOLUME_UP    "volume_up"
#define WECHAT_SUBSCRIBE_MUSIC_VOLUME_DOWN  "volume_down"

int g_ligthStatus = -1;
static hi_bool g_voice_mp3_initialized = HI_FALSE;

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
    
    /* 处理音乐控制命令 */
    if (strstr(payload, WECHAT_SUBSCRIBE_MUSIC) != NULL && g_voice_mp3_initialized) {
        printf("Cloud command received: %s\n", payload);
        
        if (strstr(payload, WECHAT_SUBSCRIBE_MUSIC_PLAY) != NULL) {
            voice_mp3_cloud_command(CLOUD_CMD_PLAY);
        } else if (strstr(payload, WECHAT_SUBSCRIBE_MUSIC_PAUSE) != NULL) {
            voice_mp3_cloud_command(CLOUD_CMD_PAUSE);
        } else if (strstr(payload, WECHAT_SUBSCRIBE_MUSIC_NEXT) != NULL) {
            voice_mp3_cloud_command(CLOUD_CMD_NEXT);
        } else if (strstr(payload, WECHAT_SUBSCRIBE_MUSIC_PREV) != NULL) {
            voice_mp3_cloud_command(CLOUD_CMD_PREV);
        } else if (strstr(payload, WECHAT_SUBSCRIBE_MUSIC_STOP) != NULL) {
            voice_mp3_cloud_command(CLOUD_CMD_STOP);
        } else if (strstr(payload, WECHAT_SUBSCRIBE_MUSIC_VOLUME_UP) != NULL) {
            voice_mp3_cloud_command(CLOUD_CMD_VOLUME_UP);
        } else if (strstr(payload, WECHAT_SUBSCRIBE_MUSIC_VOLUME_DOWN) != NULL) {
            voice_mp3_cloud_command(CLOUD_CMD_VOLUME_DOWN);
        }
    }
    
    return;
}

hi_void IotPublishSample(void)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        .subscribeType = "type",
        .status.subState = "state",
        .status.subReport = "reported",
        .status.reportVersion = "version",
        .status.Token = "clientToken",
        /* report motor */
        .reportAction.subDeviceActionMotor = "motor",
        .reportAction.motorActionStatus = 0, /* 0 : motor off */
        /* report temperature */
        .reportAction.subDeviceActionTemperature = "temperature",
        .reportAction.temperatureData = 30, /* 30 :temperature data */
        /* report humidity */
        .reportAction.subDeviceActionHumidity = "humidity",
        .reportAction.humidityActionData = 70, /* humidity data */
        /* report light_intensity */
        .reportAction.subDeviceActionLightIntensity = "light_intensity",
        .reportAction.lightIntensityActionData = 60, /* 60 : light_intensity */
    };

    /* report light */
    if (g_ligthStatus == HI_TRUE) {
        weChatProfile.reportAction.subDeviceActionLight = "light";
        weChatProfile.reportAction.lightActionStatus = 1; /* 1: light on */
    } else if (g_ligthStatus == HI_FALSE) {
        weChatProfile.reportAction.subDeviceActionLight = "light";
        weChatProfile.reportAction.lightActionStatus = 0; /* 0: light off */
    } else {
        weChatProfile.reportAction.subDeviceActionLight = "light";
        weChatProfile.reportAction.lightActionStatus = 0; /* 0: light off */
    }
    
    /* 获取MP3播放状态并上报 */
    if (g_voice_mp3_initialized) {
        mp3_player_status_t* mp3_status = voice_mp3_get_status();
        if (mp3_status != NULL) {
            weChatProfile.reportAction.subDeviceActionMusic = "music";
            weChatProfile.reportAction.musicTrack = mp3_status->current_track;
            weChatProfile.reportAction.musicVolume = mp3_status->volume;
            weChatProfile.reportAction.musicPlaying = mp3_status->is_playing ? 1 : 0;
            weChatProfile.reportAction.musicPaused = mp3_status->is_paused ? 1 : 0;
        }
    } else {
        weChatProfile.reportAction.subDeviceActionMusic = "music";
        weChatProfile.reportAction.musicTrack = 1;
        weChatProfile.reportAction.musicVolume = 10;
        weChatProfile.reportAction.musicPlaying = 0;
        weChatProfile.reportAction.musicPaused = 0;
    }
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}

static hi_void *DemoEntry(const char *arg)
{
    printf("\n=== Hi3861 IoT + Voice MP3 System ===\n");
    
    /* WiFi连接 */
    printf("Connecting to WiFi...\n");
    WifiStaReadyWait();
    printf("WiFi connected successfully\n");
    
    /* 初始化cJSON */
    printf("Initializing JSON library...\n");
    cJsonInit();
    printf("JSON library initialized\n");
    
    /* 启动IoT连接 */
    printf("Connecting to IoT Platform...\n");
    IoTMain();
    printf("IoT platform connected\n");
    
    /* 云端下发回调 */
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    printf("Message callback configured\n");
    
    /* 等待网络稳定 */
    printf("Waiting for network stabilization...\n");
    TaskMsleep(3000);
    printf("Network connection stable\n");
    
    /* 初始化语音和MP3控制模块 */
    printf("Initializing Voice MP3 control module...\n");
    hi_u32 init_result = voice_mp3_init();
    if (init_result == HI_ERR_SUCCESS) {
        g_voice_mp3_initialized = HI_TRUE;
        printf("Voice MP3 module initialized successfully\n");
        
        /* 测试基本功能 */
        TaskMsleep(2000);
        voice_mp3_cloud_command(CLOUD_CMD_PLAY);
        TaskMsleep(3000);
        printf("MP3 module test completed\n");
    } else {
        printf("Voice MP3 module initialization failed: 0x%X\n", init_result);
        printf("System will continue running but voice functionality unavailable\n");
        g_voice_mp3_initialized = HI_FALSE;
    }
    
    printf("=== System Initialization Complete ===\n");
    
    /* 主动上报循环 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    static hi_u32 status_report_counter = 0;
    printf("Starting main processing loop...\n");
    
    while (1) {
        /* 用户可以在这调用发布函数进行发布，需要用户自己写调用函数 */
        IotPublishSample(); // 发布例程
        
        /* 语音MP3模块处理 */
        if (g_voice_mp3_initialized) {
            voice_mp3_process();
        }
        
        /* 每300秒输出一次系统状态 */
        status_report_counter++;
        if (status_report_counter >= 300) {
            status_report_counter = 0;
            printf("\n[System Monitor] Main loop running normally\n");
            printf("Voice MP3 module: %s\n", 
                   g_voice_mp3_initialized ? "Running" : "Not initialized");
            
            if (g_voice_mp3_initialized) {
                mp3_player_status_t* status = voice_mp3_get_status();
                if (status) {
                    printf("MP3 Status: Track %d/%d, Volume %d, %s\n",
                           status->current_track, status->total_tracks, status->volume,
                           status->is_playing ? (status->is_paused ? "Paused" : "Playing") : "Stopped");
                }
            }
            printf("\n");
        }
        
        TaskMsleep(ONE_SECOND);
    }
#endif
    return NULL;
}

#define CN_IOT_TASK_STACKSIZE  0x4000
#define CN_IOT_TASK_PRIOR 25
#define CN_IOT_TASK_NAME "IOTDEMO"

static void AppDemoIot(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = CN_IOT_TASK_NAME;
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE;
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("Failed to create main task!\n");
    } else {
        printf("Main task created successfully!\n");
    }
}

SYS_RUN(AppDemoIot);