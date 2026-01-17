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
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_i2c.h"
#include "iot_gpio.h"
#include "iot_pwm.h"
#include "iot_errno.h"
#include "hi_io.h"
// #include "iot_adc.h"
#include "aht20.h"
#include "oled_ssd1306.h"
#include "robot_hcsr04.h"
#include "hi_adc.h"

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

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
#define ONE_SECOND (1000)
#define fiveh_MS (500)
/* oc request id */
#define CN_COMMADN_INDEX "commands/request_id="
#define WECHAT_SUBSCRIBE_LIGHT "light"
#define WECHAT_SUBSCRIBE_LIGHT_ON_STATE "1"
#define WECHAT_SUBSCRIBE_LIGHT_OFF_STATE "0"

/*environment*/
#define MS_PER_S 1000

#define BEEP_TIMES 3
#define BEEP_DURATION 100
#define BEEP_PWM_DUTY 50
#define BEEP_PWM_FREQ 4000
#define BEEP_PIN_NAME 9
#define BEEP_PIN_FUNCTION 5
#define WIFI_IOT_PWM_PORT_PWM0 0

#define GAS_SENSOR_CHAN_NAME 5
// #define GAS_SENSOR_PIN_NAME WIFI_IOT_IO_NAME_GPIO_11

#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX 0

#define ADC_RESOLUTION 2048
#define STACK_SIZE 4096
#define DELAY_500MS 500000
#define IDX_0 0
#define IDX_1 1
#define IDX_2 2
#define IDX_3 3
#define IDX_4 4
#define IDX_5 5
#define IDX_6 6
#define IDX_7 7
#define VOLTAGE_5V (5.0)
#define EPS (1e-7)

unsigned int g_sensorStatus = 0;
float range_8 = 8.0f;
float range_20 = 20.0f;
float range_35 = 35.0f;
float range_80 = 80.0f;
float height = 18.0f;

#define IOT_GPIO_IDX_10 10 // Red
#define IOT_GPIO_IDX_11 11 // Green
#define IOT_GPIO_IDX_12 12 // Yellow
#define IOT_GPIO_IDX_8 8   // Switch
#define IOT_GPIO_IDX_9 9   // Beep
#define IOT_PWM_PORT_PWM0 0
#define LIGHT_NUM (3)

uint32_t retval = 0;
float temperature = 0.0f;
char temperature_wx[25];
float humidity = 0.0f;
int g_ligthStatus = -1;
typedef void (*FnMsgCallBack)(hi_gpio_value val);
unsigned int pins[LIGHT_NUM] = {IOT_GPIO_IDX_10, IOT_GPIO_IDX_12, IOT_GPIO_IDX_11};

typedef struct FunctionCallback
{
    hi_bool stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack msgCallBack;
} FunctionCallback;
FunctionCallback g_functinoCallback;

/*environment set*/
static float ConvertToVoltage(unsigned short data)
{
    return (float)data * 1.8 * 4 / 4096;
}

float *EnvironmentTask()
{
    int ret = 0;
    uint32_t retval = 0;
    float humidity = 0.0f;
    float temperature = 0.0f;
    float gasSensorResistance = 0.0f;
    float depth = GetDistance();
    float occupancy = 0.0f;
    static char line[32] = {0};

    static float a[4];

    IoTI2cInit(AHT20_I2C_IDX, AHT20_BAUDRATE);

    // set BEEP pin as PWM function
    /*IoTGpioInit(BEEP_PIN_NAME);
    retval = hi_io_set_func(BEEP_PIN_NAME, BEEP_PIN_FUNCTION);
    if (retval != IOT_SUCCESS)
    {
        printf("IoTGpioInit(9) failed, %0X!\n", retval);
    }
    IoTGpioSetDir(BEEP_PIN_NAME, IOT_GPIO_DIR_OUT);
    IoTPwmInit(WIFI_IOT_PWM_PORT_PWM0);*/

    /*for (int i = 0; i < BEEP_TIMES; i++)
    {
        // ret = snprintf(line, sizeof(line), "beep %d/%d", (i + 1), BEEP_TIMES);
        ret = snprintf_s(line, sizeof(line), sizeof(line) - 1, "beep %d/%d", (i + 1), BEEP_TIMES);
        if (ret < 0)
        {
            continue;
        }

        OledShowString(0, IDX_0, line, 1);

        IoTPwmStart(WIFI_IOT_PWM_PORT_PWM0, BEEP_PWM_DUTY, BEEP_PWM_FREQ);
        usleep(BEEP_DURATION * MS_PER_S);
        IoTPwmStop(WIFI_IOT_PWM_PORT_PWM0);
        usleep((MS_PER_S - BEEP_DURATION) * MS_PER_S);
    }*/

    while (IOT_SUCCESS != AHT20_Calibrate())
    {
        printf("AHT20 sensor init failed!\r\n");
        usleep(MS_PER_S);
    }

    // int measureCnt = 1000;
    while (1)
    {
        retval = AHT20_StartMeasure();
        float depth = GetDistance();
        occupancy = (height - depth) / height * 100;
        /*if (occupancy < 15.0f)
        {
            occupancy = 0.0f;
        }*/
        occupancy = occupancy / 100 * 100;

        for (int j = 0; j < 3; j++)
        {
            IoTGpioSetOutputVal(pins[j], IOT_GPIO_VALUE0);
        }

        if (retval != IOT_SUCCESS)
        {
            printf("trigger measure failed!\r\n");
        }

        retval = AHT20_GetMeasureResult(&temperature, &humidity);
        if (retval != IOT_SUCCESS)
        {
            printf("get humidity data failed!\r\n");
        }

        unsigned short data = 0;
        ret = hi_adc_read(GAS_SENSOR_CHAN_NAME, &data, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0);
        if (ret == IOT_SUCCESS)
        {
            float Vx = ConvertToVoltage(data);
            // Vcc            ADC            GND
            //  |    ______   |     ______   |
            //  +---| MG-2 |---+---| 1kom |---+
            //       ------         ------
            // 查阅原理图，ADC 引脚位于 1K 电阻和燃气传感器之间，燃气传感器另一端接在 5V 电源正极上
            // 串联电路电压和阻止成正比：
            // Vx / 5 == 1kom / (1kom + Rx)
            //   => Rx + 1 == 5/Vx
            //   =>  Rx = 5/Vx - 1
            if (abs(Vx) > EPS)
            {
                gasSensorResistance = VOLTAGE_5V / Vx - 1;
                printf("\r\n hi_adc_read ok, data=%hu, vx=%f, gasSensorResistance=%f", data, Vx, gasSensorResistance);
            }
        }
        else
        {
            printf("\r\n hi_adc_read fail, ret=%d", ret);
        }

        OledShowString(0, IDX_0, "Sensor values:", 1);

        // ret = snprintf(line, sizeof(line), "temp: %.2f", temperature);
        ret = snprintf_s(line, sizeof(line), sizeof(line) - 1, "temp: %.2f", temperature);
        if (ret < 0)
        {
            continue;
        }
        OledShowString(0, IDX_1, line, 1);

        // ret = snprintf(line, sizeof(line), "humi: %.2f", humidity);
        ret = snprintf_s(line, sizeof(line), sizeof(line) - 1, "humi: %.2f", humidity);
        if (ret < 0)
        {
            continue;
        }
        OledShowString(0, IDX_2, line, 1);

        // ret = snprintf(line, sizeof(line), "dep(cm): %.2f", depth);
        ret = snprintf_s(line, sizeof(line), sizeof(line) - 1, "dep(cm): %05.2f", depth);
        if (ret < 0)
        {
            continue;
        }
        OledShowString(0, IDX_3, line, 1);

        if (temperature > range_35 || temperature < 0)
        {
            g_sensorStatus++;
            OledShowString(0, IDX_5, "temp abnormal!!", 1);
        }

        if (humidity < range_20 || humidity > range_80)
        {
            g_sensorStatus++;
            if (temperature > range_35 || temperature < 0)
            {
                OledShowString(0, IDX_5, "humi abnormal!!", 1);
            }
            else
            {
                OledShowString(0, IDX_5, "humi abnormal!!", 1);
            }
        }

        if (occupancy > 99.99)
        {
            occupancy = 99.99;
        }
        else if (occupancy < 0)
        {
            occupancy = 0;
        }
        ret = snprintf_s(line, sizeof(line), sizeof(line) - 1, "occ.: %.0f%% ", occupancy);
        if (ret < 0)
        {
            continue;
        }

        if (occupancy < 40.0f)
        {
            OledShowString(0, IDX_4, line, 1);
            OledShowString(0, IDX_5, "bin avaliable", 1);
        }
        else if (occupancy > 70.0f)
        {
            OledShowString(0, IDX_4, line, 1);
            OledShowString(0, IDX_5, "bin full!!!!!", 1);
        }
        else
        {
            OledShowString(0, IDX_5, "bin avaliable", 1);
            OledShowString(0, IDX_4, line, 1);
        }

        // if (depth < range_8) {
        //     //g_sensorStatus++;
        //     OledShowString(0, IDX_5, "bin full!!!!!", 1);
        // }
        // else {
        //     OledShowString(0, IDX_5, "bin avaliable", 1);
        //     }

        if (g_sensorStatus > 0)
        {
            IoTPwmStart(WIFI_IOT_PWM_PORT_PWM0, BEEP_PWM_DUTY, BEEP_PWM_FREQ);
            usleep(DELAY_500MS);
            IoTPwmStop(WIFI_IOT_PWM_PORT_PWM0);
            g_sensorStatus = 0;
        }

        if (occupancy > 70.0f)
        {
            IoTGpioSetOutputVal(pins[0], IOT_GPIO_VALUE1);
        }
        else if (occupancy > 40.0f)
        {
            IoTGpioSetOutputVal(pins[1], IOT_GPIO_VALUE1);
        }
        else
        {
            IoTGpioSetOutputVal(pins[2], IOT_GPIO_VALUE1);
        }

        a[0] = temperature;
        a[1] = humidity;
        a[2] = occupancy;
        // printf("temp: %.2f", temperature);
        // IotPublishSample();
        usleep(DELAY_500MS);
        // OledFillScreen(0);
        return a;
    }
}

static void EnvironmentDemo(void)
{
    osThreadAttr_t attr;

    IoTGpioInit(BEEP_PIN_NAME);
    hi_io_set_func(BEEP_PIN_NAME, BEEP_PIN_FUNCTION);
    IoTPwmInit(WIFI_IOT_PWM_PORT_PWM0);

    IoTGpioInit(IOT_GPIO_IDX_10);
    IoTGpioSetDir(IOT_GPIO_IDX_10, IOT_GPIO_DIR_OUT);

    IoTGpioInit(IOT_GPIO_IDX_11);
    IoTGpioSetDir(IOT_GPIO_IDX_11, IOT_GPIO_DIR_OUT);

    IoTGpioInit(IOT_GPIO_IDX_12);
    IoTGpioSetDir(IOT_GPIO_IDX_12, IOT_GPIO_DIR_OUT);

    IoTWatchDogDisable();

    attr.name = "EnvironmentTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = STACK_SIZE;
    attr.priority = osPriorityNormal;

    if (osThreadNew(EnvironmentTask, NULL, &attr) == NULL)
    {
        printf("[EnvironmentDemo] Falied to create EnvironmentTask!\n");
    }
}

/* CPU Sleep time Set */
unsigned int TaskMsleep(unsigned int ms)
{
    if (ms <= 0)
    {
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

static int DeviceMsgCallback(FnMsgCallBack msgCallBack)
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
    if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT) != NULL)
    {
        if (strstr(payload, WECHAT_SUBSCRIBE_LIGHT_OFF_STATE) != NULL)
        {
            wechatControlDeviceMsg(HI_GPIO_VALUE1);
            g_ligthStatus = HI_FALSE;
        }
        else
        {
            wechatControlDeviceMsg(HI_GPIO_VALUE0);
            g_ligthStatus = HI_TRUE;
        }
    }
    return HI_NULL;
}

/* publish sample */
hi_void IotPublishSample(void)
{
    float *b;
    b = EnvironmentTask();
    float temperature_read = b[0];
    float humidity_read = b[1];
    float occupancy_read = b[2];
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
        .reportAction.temperatureData = (int)temperature_read,
        /* 30 :temperature data */ // gcvt(temperature,4,temperature_wx)
        /* report humidity */
        .reportAction.subDeviceActionHumidity = "humidity",
        .reportAction.humidityActionData = (int)humidity_read, /* humidity data */
        /* report depth */
        .reportAction.subDeviceActionDepth = "depth",
        .reportAction.depthData = (int)occupancy_read, /* occupancy data */
        /* report day */
        .reportAction.subDeviceActionDay = "day",
        .reportAction.dayData = 2, /* 2 : day */
    };

    /* report light */
    if (g_ligthStatus == HI_TRUE)
    {
        weChatProfile.reportAction.subDeviceActionLight = "light";
        weChatProfile.reportAction.lightActionStatus = 1; /* 1: light on */
    }
    else if (g_ligthStatus == HI_FALSE)
    {
        weChatProfile.reportAction.subDeviceActionLight = "light";
        weChatProfile.reportAction.lightActionStatus = 0; /* 0: light off */
    }
    else
    {
        weChatProfile.reportAction.subDeviceActionLight = "light";
        weChatProfile.reportAction.lightActionStatus = 0; /* 0: light off */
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
    OledInit();
    OledFillScreen(0);
    OledInit();
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    // 蜂鳴器
    IoTGpioInit(BEEP_PIN_NAME);
    retval = hi_io_set_func(BEEP_PIN_NAME, BEEP_PIN_FUNCTION);
    if (retval != IOT_SUCCESS)
    {
        printf("IoTGpioInit(9) failed, %0X!\n", retval);
    }
    IoTGpioSetDir(BEEP_PIN_NAME, IOT_GPIO_DIR_OUT);
    IoTPwmInit(WIFI_IOT_PWM_PORT_PWM0);

    IoTPwmStart(WIFI_IOT_PWM_PORT_PWM0, BEEP_PWM_DUTY, BEEP_PWM_FREQ);
    usleep(BEEP_DURATION * MS_PER_S);
    IoTPwmStop(WIFI_IOT_PWM_PORT_PWM0);
    usleep((MS_PER_S - BEEP_DURATION) * MS_PER_S);

    while (1)
    {
        /* 用户可以在这调用发布函数进行发布，需要用户自己写调用函数 */
        IotPublishSample(); // 发布例程
#endif
        TaskMsleep(fiveh_MS);
    }
    return NULL;
}

// < This is the demo entry, we create a task here,
// and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE 0x1000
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

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL)
    {
        printf("[mqtt] Falied to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);
APP_FEATURE_INIT(EnvironmentDemo);