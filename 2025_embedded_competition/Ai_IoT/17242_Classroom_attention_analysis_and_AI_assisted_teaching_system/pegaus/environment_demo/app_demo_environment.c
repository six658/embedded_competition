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
#include <unistd.h>
#include <iot_pwm.h>
#include <hi_time.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_i2c.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "iot_watchdog.h"
#include "app_demo_mq2.h"
#include "app_demo_i2c_oled.h"
#include "app_demo_aht20.h"
#include "app_demo_config.h"
#include "ssd1306_oled.h"
#include "app_demo_environment.h"
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "wifi_connecter.h"

/* GPIO定义 */
#define HI_GPIO_13  (13)
#define HI_GPIO_14  (14)

/* IoT数据上报间隔(毫秒) */
#define IOT_REPORT_INTERVAL_MS (5000)  // 5秒上报一次

/* 环境数据检测间隔(毫秒) */
#define ENV_DETECT_INTERVAL_MS (3000)  // 1秒检测一次

/* 全局变量 */
static int g_iotInitialized = 0;
static unsigned int g_lastReportTime = 0;

/* IoT消息回调函数 */
static void IotMsgCallback(int qos, const char *topic, const char *payload)
{
    printf("IoT Message Received:\r\n");
    printf("  QOS: %d\r\n", qos);
    printf("  Topic: %s\r\n", topic);
    printf("  Payload: %s\r\n", payload);
}

/* 上报环境数据到IoT平台 */
static void ReportEnvironmentDataToIot(void)
{
    EnvironmentData envData = {0};
    unsigned int currentTime;
    
    if (!g_iotInitialized) {
        return;
    }
    
    // 获取当前时间
    currentTime = hi_get_tick();
    
    // 检查是否到了上报时间
    if (currentTime - g_lastReportTime < IOT_REPORT_INTERVAL_MS) {
        return;
    }
    
    // 更新上报时间
    g_lastReportTime = currentTime;
    
    // 填充环境数据
    envData.temperature = GetAhtSensorValue(AHT_TEMPERATURE);
    envData.humidity = GetAhtSensorValue(AHT_HUMIDITY);
    envData.combustibleGas = GetCombuSensorValue();
    envData.timestamp = NULL; // 使用平台时间
    
    // 上报数据到IoT平台
    int ret = IoTProfileEnvironmentReport(CONFIG_DEVICE_ID, &envData);
    if (ret == 0) {
        printf("Environment data reported to IoT platform successfully\r\n");
    } else {
        printf("Failed to report environment data to IoT platform: %d\r\n", ret);
    }
}

/* 简化的环境监测显示函数 - 显示温湿度和可燃气体，并上报到IoT平台 */
void ShowEnvironmentData(void)
{
    unsigned char temperatureStr[6] = {0};
    unsigned char humidityStr[6] = {0};
    unsigned char combustibleGasStr[10] = {0};
    
    printf("Environment Monitoring with IoT Started...\r\n");
    printf("Detection interval: %d seconds, IoT report interval: %d seconds\r\n", 
           ENV_DETECT_INTERVAL_MS/1000, IOT_REPORT_INTERVAL_MS/1000);
    
    while (1) {
        // 获取温湿度数据
        GetAht20SensorData();
        
        // 获取可燃气体数据
        SetCombuSensorValue();
        Mq2GetData();
        
        // 转换数据为字符串格式
        FlaotToString(GetAhtSensorValue(AHT_TEMPERATURE), temperatureStr);
        FlaotToString(GetAhtSensorValue(AHT_HUMIDITY), humidityStr);
        FlaotToString(GetCombuSensorValue(), combustibleGasStr);
        
        // 在OLED上显示温度 (位置18, 行5)
        OledShowStr(OLED_X_POSITION_18, OLED_Y_POSITION_5,
                    temperatureStr, OLED_DISPLAY_STRING_TYPE_1);
        
        // 在OLED上显示湿度 (位置81, 行5)
        OledShowStr(OLED_X_POSITION_81, OLED_Y_POSITION_5,
                    humidityStr, OLED_DISPLAY_STRING_TYPE_1);
        
        // 在OLED上显示可燃气体浓度 (位置48, 行6)
        if (!GetCombuSensorValue()) {
            OledShowStr(OLED_X_POSITION_48, OLED_Y_POSITION_6,
                        (unsigned char*)"0.00    ", OLED_DISPLAY_STRING_TYPE_1);
        } else {
            OledShowStr(OLED_X_POSITION_48, OLED_Y_POSITION_6,
                        combustibleGasStr, OLED_DISPLAY_STRING_TYPE_1);
        }
        
        // 在串口打印数据用于调试
        printf("Temperature: %s°C, Humidity: %s%%, Combustible Gas: %s ppm\r\n", 
               temperatureStr, humidityStr, combustibleGasStr);
        
        // 上报数据到IoT平台
        ReportEnvironmentDataToIot();
        
        // 1秒检测周期 - 降低检测频率，节省系统资源
        hi_sleep(ENV_DETECT_INTERVAL_MS);
    }
}

/* 简化的环境监测初始化和显示函数 */
void EnvironmentDisplay(void)
{
    static unsigned short g_hi3861BoardLedTest = 0;
    
    // 等待OLED初始化成功
    while (HI_ERR_SUCCESS != OledInit()) {
        if (g_hi3861BoardLedTest == 0) {
            g_hi3861BoardLedTest = 1;
            printf("-----------HiSpark board check----------\r\n");
        }
        hi_sleep(1000);
    }
    
    // 清屏并设置固定的环境监测界面
    OledFillScreen(OLED_CLEAN_SCREEN);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_0,
                (unsigned char*)"WiFi-AP  ON  U:1", OLED_DISPLAY_STRING_TYPE_1);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_1,
                (unsigned char*)"                ", OLED_DISPLAY_STRING_TYPE_1);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_2,
                (unsigned char*)"  Environment   ", OLED_DISPLAY_STRING_TYPE_1);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_3,
                (unsigned char*)"  Monitoring    ", OLED_DISPLAY_STRING_TYPE_1);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_4,
                (unsigned char*)"                ", OLED_DISPLAY_STRING_TYPE_1);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_5,
                (unsigned char*)"T:    C H:    % ", OLED_DISPLAY_STRING_TYPE_1);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_6,
                (unsigned char*)"C_Gas:00        ", OLED_DISPLAY_STRING_TYPE_1);
    OledShowStr(OLED_X_POSITION_0, OLED_Y_POSITION_7,
                (unsigned char*)"                ", OLED_DISPLAY_STRING_TYPE_1);
    
    // 开始显示环境数据
    ShowEnvironmentData();
}

/* 初始化IoT连接 */
static void InitializeIoTConnection(void)
{
    printf("Initializing IoT connection...\r\n");
    
    // 禁用看门狗
    hi_watchdog_disable();
    IoTWatchDogDisable();
    
    // 等待WiFi连接就绪
    WifiStaReadyWait();
    
    // 初始化cJSON
    CJsonInit();
    printf("cJsonInit init\r\n");
    
    // 启动IoT主服务
    int ret = IoTMain();
    if (ret != 0) {
        printf("Failed to initialize IoT service: %d\r\n", ret);
        return;
    }
    
    // 设置消息回调
    IoTSetMsgCallback(IotMsgCallback);
    
    // 等待IoT连接稳定
    hi_sleep(3000); // 等待3秒
    
    g_iotInitialized = 1;
    g_lastReportTime = hi_get_tick();
    
    printf("IoT connection initialized successfully!\r\n");
}

/* 简化的环境监测主函数 */
void EnvironmentFunc(void)
{
    printf("Initializing Environment Monitoring System with IoT...\r\n");
    
    /* GPIO初始化为I2C功能 */
    IoTGpioInit(HI_GPIO_13); /* GPIO13 - SDA */
    IoSetFunc(HI_GPIO_13, HI_I2C_SDA_SCL);
    IoTGpioInit(HI_GPIO_14); /* GPIO14 - SCL */
    IoSetFunc(HI_GPIO_14, HI_I2C_SDA_SCL);
    
    /* I2C总线初始化 - 使用与AHT20一致的波特率 */
    IoTI2cInit(0, 400000); /* 400kHz - 与AHT20传感器保持一致 */
    IoTI2cSetBaudrate(0, 400000);
    
    /* 等待I2C初始化稳定 */
    hi_sleep(100);
    
    printf("Hardware initialization completed.\r\n");
    
    /* 初始化IoT连接(在后台线程) */
    osThreadAttr_t attr = {0};
    attr.name = "IoTInit";
    attr.stack_size = 0x1000;
    attr.priority = osPriorityNormal;
    osThreadNew((osThreadFunc_t)InitializeIoTConnection, NULL, &attr);
    
    /* 启动环境监测显示 */
    EnvironmentDisplay();
}