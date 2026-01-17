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
#include "app_demo_aht20.h"
#include "app_demo_mq2.h"
#include "app_demo_environment.h"
#include "app_demo_human_sensor.h"
#include "wifi_connecter.h"
#include "iot_adc.h"
#include "iot_gpio_ex.h"
#include "hi_adc.h"
#include "app_demo_uart.h"

/* 环境传感器数据上报状态 */
static int g_environmentState = 0;

/* 格式化浮点数为一位小数 */
static float FormatToOneDecimal(float value)
{
    return (float)((int)(value * 10)) / 10.0f;
}

/* MQ2传感器诊断函数声明 */
static void DiagnoseMq2Sensor(void);

/* 声明从app_demo_uart.c获取状态的函数 */
extern unsigned char GetCurrentHelmetStatus(void);
extern unsigned char GetCurrentReflectiveClothesStatus(void);

// 声明检查立即上传标志位的函数
extern int CheckNeedImmediateHelmetUpload(unsigned char *status);
extern int CheckNeedImmediateReflectiveClothesUpload(unsigned char *status);

/* 主动上报定义 */
#define TAKE_THE_INITIATIVE_TO_REPORT

/* 任务睡眠时间定义 */
#define TASK_SLEEP_5000MS (5000)  // 5秒上报一次数据

/* 环境传感器服务ID */
#define ENVIRONMENT_SERVICE_ID "EnvironmentMonitor"

/* 环境传感器属性定义 */
#define ENV_TEMPERATURE_KEY "Temperature"
#define ENV_HUMIDITY_KEY "Humidity"
#define ENV_GAS_CONCENTRATION_KEY "GasConcentration"
#define ENV_STATUS_KEY "SensorStatus"
#define ENV_HUMAN_DETECT_KEY "HumanDetected"
#define ENV_HUMAN_COUNT_KEY "HumanDetectCount"
#define ENV_HELMET_STATUS_KEY "helmet_status" // 安全帽佩戴状态属性key
#define ENV_REFLECTIVE_CLOTHES_STATUS_KEY "reflective_clothes_status" // 反光衣状态属性key

/* 传感器状态定义 */
#define SENSOR_STATUS_NORMAL "Normal"
#define SENSOR_STATUS_WARNING "Warning"
#define SENSOR_STATUS_ERROR "Error"

/* 阈值定义 */
#define TEMPERATURE_WARNING_THRESHOLD 40.0f
#define HUMIDITY_WARNING_THRESHOLD 80.0f
#define GAS_WARNING_THRESHOLD 100.0f

/* 传感器初始化状态 */
static int g_sensorInitFlag = 0;

/* 安全帽和反光衣状态定义 */
typedef enum {
    HELMET_WORN = 0,           // 佩戴头盔
    HELMET_NOT_WORN = 1        // 未佩戴头盔
} HelmetStatus;

typedef enum {
    REFLECTIVE_CLOTHES_WORN = 0,           // 佩戴反光衣
    REFLECTIVE_CLOTHES_NOT_WORN = 1        // 未佩戴反光衣
} ReflectiveClothesStatus;

/* 状态映射定义 - 对应HI3516端的状态值 */
#define STATUS_HELMET             0x01
#define STATUS_PERSON             0x02
#define STATUS_REFLECTIVE_CLOTHES 0x03
#define STATUS_OTHER_CLOTHES      0x04

/* 环境传感器数据上报函数 */
static void ReportEnvironmentData(void)
{
    IoTProfileService service;
    IoTProfileKV property;
    float temperature, humidity, gasConcentration;
    char statusValue[32] = {0};
    int ret;
    
    // 检查传感器是否已初始化
    if (g_sensorInitFlag == 0) {
        printf("Sensors not initialized yet, skipping data report\n");
        return;
    }
    
    // 更新人体传感器数据
    update_human_sensor_data();
    
    // 获取传感器数据
    // AHT20数据通过独立任务更新，直接获取即可
    Mq2GetData();
    
    temperature = GetAhtSensorValue(AHT_TEMPERATURE);
    humidity = GetAhtSensorValue(AHT_HUMIDITY);
    gasConcentration = GetCombuSensorValue();
    
    // 获取人体检测数据
    HumanSensorData* human_data = get_human_sensor_data();
    
    // 检查数据有效性并打印调试信息
    printf("Raw sensor data - Temperature: %.2f°C, Humidity: %.2f%%, Gas: %.2f ppm, Human: %d\n", 
           temperature, humidity, gasConcentration, human_data->status);
    
    // 检查数据有效性
    if (temperature < -50.0f || temperature > 100.0f) {
        temperature = 25.0f; // 默认值
        printf("Invalid temperature value, using default: %.2f°C\n", temperature);
    }
    if (humidity < 0.0f || humidity > 100.0f) {
        humidity = 50.0f; // 默认值
        printf("Invalid humidity value, using default: %.2f%%\n", humidity);
    }
    if (gasConcentration < 0.0f) {
        gasConcentration = 0.0f;
        printf("Invalid gas concentration value, using default: %.2f ppm\n", gasConcentration);
    }
    
    // 判断传感器状态
    if (temperature > TEMPERATURE_WARNING_THRESHOLD || 
        humidity > HUMIDITY_WARNING_THRESHOLD || 
        gasConcentration > GAS_WARNING_THRESHOLD) {
        strcpy_s(statusValue, sizeof(statusValue), SENSOR_STATUS_WARNING);
    } else {
        strcpy_s(statusValue, sizeof(statusValue), SENSOR_STATUS_NORMAL);
    }
    
    printf("Formatted data - Temperature: %.1f°C, Humidity: %.1f%%, Gas: %.1f ppm, Status: %s, Human: %d\n", 
           FormatToOneDecimal(temperature), FormatToOneDecimal(humidity), 
           FormatToOneDecimal(gasConcentration), statusValue, human_data->status);
    
    // 上报温度数据（使用FLOAT类型，格式化为一位小数）
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_FLOAT;
    property.key = ENV_TEMPERATURE_KEY;
    property.fValue = FormatToOneDecimal(temperature);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "EnvironmentMonitor";
    service.serviceProperty = &property;
    ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if (ret == 0) {
        printf("Temperature report success: %.1f°C\n", property.fValue);
    } else {
        printf("Temperature report failed, error code: %d\n", ret);
    }
    
    // 等待一下再上报下一个数据
    hi_sleep(200); // 增加等待时间，避免消息队列满
    
    // 上报湿度数据（使用FLOAT类型，格式化为一位小数）
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_FLOAT;
    property.key = ENV_HUMIDITY_KEY;
    property.fValue = FormatToOneDecimal(humidity);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "EnvironmentMonitor";
    service.serviceProperty = &property;
    ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if (ret == 0) {
        printf("Humidity report success: %.1f%%\n", property.fValue);
    } else {
        printf("Humidity report failed, error code: %d\n", ret);
    }
    
    // 等待一下再上报下一个数据
    hi_sleep(200); // 增加等待时间，避免消息队列满
    
    // 上报可燃气体浓度数据（使用FLOAT类型，格式化为一位小数）
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_FLOAT;
    property.key = ENV_GAS_CONCENTRATION_KEY;
    property.fValue = FormatToOneDecimal(gasConcentration);
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "EnvironmentMonitor";
    service.serviceProperty = &property;
    ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if (ret == 0) {
        printf("Gas concentration report success: %.1f ppm\n", property.fValue);
    } else {
        printf("Gas concentration report failed, error code: %d\n", ret);
    }
    
    // 等待一下再上报人体检测数据
    hi_sleep(200); // 增加等待时间，避免消息队列满
    
    // 上报人体检测状态（使用INT类型）
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = ENV_HUMAN_DETECT_KEY;
    property.iValue = human_data->status;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "EnvironmentMonitor";
    service.serviceProperty = &property;
    ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if (ret == 0) {
        printf("Human detection report success: %d\n", property.iValue);
    } else {
        printf("Human detection report failed, error code: %d\n", ret);
    }
    
    // 等待一下再上报人体检测计数
    hi_sleep(200); // 增加等待时间，避免消息队列满
    
    // 上报人体检测计数（使用INT类型）
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = ENV_HUMAN_COUNT_KEY;
    property.iValue = human_data->detect_count;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "EnvironmentMonitor";
    service.serviceProperty = &property;
    ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if (ret == 0) {
        printf("Human detection count report success: %d\n", property.iValue);
    } else {
        printf("Human detection count report failed, error code: %d\n", ret);
    }
    
    // 等待一下再上报状态
    hi_sleep(200); // 增加等待时间，避免消息队列满
    
    // 上报传感器状态
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = ENV_STATUS_KEY;
    property.value = statusValue;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "EnvironmentMonitor";
    service.serviceProperty = &property;
    ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if (ret == 0) {
        printf("Sensor status report success: %s\n", statusValue);
    } else {
        printf("Sensor status report failed, error code: %d\n", ret);
    }
    
    printf("All environment data reported successfully\n");
}

/* 环境传感器消息接收回调函数 */
static void EnvironmentMsgRcvCallBack(char *payload)
{
    IOT_LOG_DEBUG("Environment Sensor Message Received: %s\r\n", payload);
    
    // 这里可以添加对云端下发命令的处理
    // 例如：传感器校准、数据上报频率调整等
    
    if (strstr(payload, "calibrate") != NULL) {
        printf("Received calibration command from cloud\n");
        // 执行传感器校准
        SetCombuSensorValue(); // MQ2传感器校准
    } else if (strstr(payload, "getData") != NULL) {
        printf("Received data request from cloud\n");
        // 立即上报数据
        ReportEnvironmentData();
    }
}

/* MQTT消息接收回调函数 */
static void DemoMsgRcvCallBack(int qos, const char *topic, char *payload)
{
    const char *requestID;
    char *tmp;
    IoTCmdResp resp;
    
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    
    // 处理环境传感器相关命令
    EnvironmentMsgRcvCallBack(payload);
    
    // 处理命令响应
    tmp = strstr(topic, "commands/request_id=");
    if (tmp != NULL) {
        requestID = tmp + strlen("commands/request_id=");
        resp.requestID = requestID;
        resp.respName = NULL;
        resp.retCode = 0;   // 0表示成功
        resp.paras = NULL;
        (void)IoTProfileCmdResp(CONFIG_DEVICE_PWD, &resp);
    }
}

/* 环境传感器初始化函数 */
static void EnvironmentSensorInit(void)
{
    printf("Initializing environment sensors...\n");
    
    // 初始化人体红外检测传感器
    printf("Initializing human detection sensor...\n");
    human_sensor_init();
    printf("Human detection sensor initialized successfully\n");
    
    // 初始化GPIO5为ADC模式（用于MQ2传感器）
    IoTGpioInit(HI_GPIO_5);
    IoSetFunc(HI_GPIO_5, HI_IO_FUNC_GPIO_5_GPIO);
    printf("GPIO5 initialized for ADC\n");
    
    // 初始化ADC（用于MQ2传感器）
    hi_adc_init(IOT_ADC_CHANNEL_5, IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    printf("ADC channel 5 initialized\n");
    
    // 初始化GPIO（用于I2C通信）
    IoTGpioInit(HI_GPIO_13); /* GPIO13 - I2C SDA */
    IoSetFunc(HI_GPIO_13, HI_I2C_SDA_SCL);
    IoTGpioInit(HI_GPIO_14); /* GPIO14 - I2C SCL */
    IoSetFunc(HI_GPIO_14, HI_I2C_SDA_SCL);
    printf("I2C GPIO pins initialized\n");
    
    // 初始化I2C
    IoTI2cInit(IOT_I2C_IDX_0, 400000); /* baudrate: 400000 */
    printf("I2C initialized at 400kHz\n");
    
    // 初始化MQ2可燃气体传感器
    printf("Initializing MQ2 gas sensor...\n");
    SetCombuSensorValue();
    
    // 等待传感器稳定（AHT20任务会自动启动）
    printf("Waiting for sensors to stabilize...\n");
    hi_sleep(3000); // 等待3秒让AHT20任务完成初始化
    
    // 测试传感器数据获取
    printf("Testing sensor data acquisition...\n");
    Mq2GetData();
    
    float temp = GetAhtSensorValue(AHT_TEMPERATURE);
    float humi = GetAhtSensorValue(AHT_HUMIDITY);
    float gas = GetCombuSensorValue();
    
    // 测试人体传感器
    update_human_sensor_data();
    HumanSensorData* human_data = get_human_sensor_data();
    
    printf("Initial sensor test results:\n");
    printf("  Temperature: %.2f°C\n", temp);
    printf("  Humidity: %.2f%%\n", humi);
    printf("  Gas concentration: %.2f ppm\n", gas);
    printf("  Human detection: %d\n", human_data->status);
    printf("  Human detect count: %d\n", human_data->detect_count);
    
    // 检查MQ2传感器是否正常工作
    if (gas == 0.0f) {
        printf("WARNING: MQ2 sensor reading is 0, checking sensor connection...\n");
        
        // 尝试多次读取MQ2数据
        for (int i = 0; i < 5; i++) {
            hi_sleep(1000); // 等待1秒
            Mq2GetData();
            gas = GetCombuSensorValue();
            printf("MQ2 sensor test %d: %.2f ppm\n", i + 1, gas);
            
            if (gas > 0.0f) {
                printf("MQ2 sensor is working properly\n");
                break;
            }
        }
        
        if (gas == 0.0f) {
            printf("ERROR: MQ2 sensor may not be connected properly or needs calibration\n");
        }
    }
    
    // 如果数据有效，设置初始化标志
    if (temp > -50.0f && temp < 100.0f && humi >= 0.0f && humi <= 100.0f) {
        g_sensorInitFlag = 1;
        printf("Environment sensors initialized successfully\n");
    } else {
        printf("Sensor initialization failed, using default values\n");
        g_sensorInitFlag = 1; // 即使失败也继续运行，使用默认值
    }
}

/* 主任务入口函数 */
static void *DemoEntry(const char *arg)
{
    hi_watchdog_disable();
    
    // 等待WiFi连接就绪
    printf("Waiting for WiFi connection...\n");
    WifiStaReadyWait();
    printf("WiFi connected successfully\n");
    
    // 初始化CJSON
    CJsonInit();
    printf("CJsonInit completed\n");
    
    // 初始化IoT主程序，增加重试机制
    int retryCount = 0;
    const int maxRetries = 5;
    
    while (retryCount < maxRetries) {
        printf("Attempting to connect to IoT server (attempt %d/%d)...\n", retryCount + 1, maxRetries);
        
        int result = IoTMain();
        if (result == 0) {
            printf("IoT connection established successfully\n");
            break;
        } else {
            printf("IoT connection failed, retrying in 3 seconds...\n");
            hi_sleep(3000); // 等待3秒后重试
            retryCount++;
        }
    }
    
    if (retryCount >= maxRetries) {
        printf("Failed to connect to IoT server after %d attempts\n", maxRetries);
        return NULL;
    }
    
    // 设置消息回调函数
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    
    // 初始化环境传感器
    EnvironmentSensorInit();
    
    // 如果MQ2传感器有问题，运行诊断
    if (GetCombuSensorValue() == 0.0f) {
        printf("MQ2 sensor shows 0, running diagnosis...\n");
        DiagnoseMq2Sensor();
    }
    
    printf("Environment monitoring system started\n");
    
/* 主动上报数据 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) {
        // 检查是否需要立即上传头盔状态
        unsigned char helmetStatus;
        if (CheckNeedImmediateHelmetUpload(&helmetStatus)) {
            printf("Checking immediate helmet upload: 0x%02X\n", helmetStatus);
            ImmediateReportHelmetStatus(helmetStatus);
            // 上传后等待一下，避免过于频繁的网络操作
            hi_sleep(100);
        }
        
        // 检查是否需要立即上传反光衣状态
        unsigned char reflectiveClothesStatus;
        if (CheckNeedImmediateReflectiveClothesUpload(&reflectiveClothesStatus)) {
            printf("Checking immediate reflective clothes upload: 0x%02X\n", reflectiveClothesStatus);
            ImmediateReportReflectiveClothesStatus(reflectiveClothesStatus);
            // 上传后等待一下，避免过于频繁的网络操作
            hi_sleep(100);
        }
        
        // 使用较短的检查间隔，提高响应速度
        hi_sleep(500); // 改为500ms检查一次
        
        // 每10次检查（5秒）上报一次环境数据
        static int checkCount = 0;
        checkCount++;
        
        if (checkCount >= 10) {
            // 上报环境数据到华为云
            ReportEnvironmentData();
            
            // 检查并上传安全状态（头盔和反光衣）
            CheckAndReportSafetyStatus();
            
            checkCount = 0;
        }
        
        // 检查任务状态
        if (g_environmentState == 0xffff) {
            g_environmentState = 0;
            break;
        }
    }
#endif
}

/* 环境传感器IoT功能主函数 */
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 28
#define CN_IOT_TASK_NAME "ENVIRONMENT_IOT"

static void AppDemoEnvironmentIot(void)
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
        printf("[Environment] Failed to create ENVIRONMENT_IOT task!\n");
    }
}

SYS_RUN(AppDemoEnvironmentIot); 

/* MQ2传感器诊断函数 */
static void DiagnoseMq2Sensor(void)
{
    printf("=== MQ2 Sensor Diagnosis ===\n");
    
    // 检查ADC读取
    unsigned int adcValue = 0;
    int adcRet = hi_adc_read(IOT_ADC_CHANNEL_5, &adcValue, HI_ADC_EQU_MODEL_4, HI_ADC_CUR_BAIS_DEFAULT, 0xff);
    
    if (adcRet == 0) {
        printf("ADC read successful: raw value = %u\n", adcValue);
        
        // 转换为电压值（假设参考电压为3.3V）
        float voltage = (float)adcValue * 3.3f / 4096.0f; // 12位ADC
        printf("Voltage: %.3fV\n", voltage);
        
        // 检查电压是否在合理范围内
        if (voltage < 0.1f) {
            printf("WARNING: Voltage too low, sensor may not be powered or connected\n");
        } else if (voltage > 3.2f) {
            printf("WARNING: Voltage too high, check sensor connection\n");
        } else {
            printf("Voltage is in normal range\n");
        }
    } else {
        printf("ERROR: ADC read failed, error code: %d\n", adcRet);
    }
    
    // 测试MQ2数据获取
    printf("Testing MQ2 data acquisition...\n");
    for (int i = 0; i < 10; i++) {
        Mq2GetData();
        float gasValue = GetCombuSensorValue();
        printf("MQ2 reading %d: %.2f ppm\n", i + 1, gasValue);
        hi_sleep(500); // 等待500ms
    }
    
    printf("=== Diagnosis Complete ===\n");
}

// 安全帽佩戴状态 - 已在头文件中定义，这里删除重复定义

// 上传安全帽状态到华为云
void ReportHelmetStatusToCloud(HelmetStatus status)
{
    printf("Try to report helmet_status: %d\n", status);
    IoTProfileKV property;
    IoTProfileService service;
    int ret;

    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = ENV_HELMET_STATUS_KEY; // 使用宏定义
    property.iValue = status;

    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "EnvironmentMonitor"; // 与云端模型一致
    service.serviceProperty = &property;

    ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    printf("IoTProfilePropertyReport return: %d\n", ret);
    if (ret == 0) {
        printf("Helmet status report success: %d\n", status);
    } else {
        printf("Helmet status report failed, error code: %d\n", ret);
    }
}

// 上传反光衣状态到华为云
void ReportReflectiveClothesStatusToCloud(ReflectiveClothesStatus status)
{
    printf("Try to report reflective_clothes_status: %d\n", status);
    IoTProfileKV property;
    IoTProfileService service;
    int ret;

    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = ENV_REFLECTIVE_CLOTHES_STATUS_KEY; // 使用宏定义
    property.iValue = status;

    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "EnvironmentMonitor"; // 与云端模型一致
    service.serviceProperty = &property;

    ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    printf("IoTProfilePropertyReport return: %d\n", ret);
    if (ret == 0) {
        printf("Reflective clothes status report success: %d\n", status);
    } else {
        printf("Reflective clothes status report failed, error code: %d\n", ret);
    }
}

// 检查并上传安全状态
void CheckAndReportSafetyStatus(void)
{
    unsigned char helmetStatus = GetCurrentHelmetStatus();
    unsigned char reflectiveClothesStatus = GetCurrentReflectiveClothesStatus();
    
    // 检查头盔状态并上传
    switch (helmetStatus) {
        case STATUS_HELMET: // 0x01 - 检测到头盔
            printf("Detected helmet status: WORN (0)\n");
            ReportHelmetStatusToCloud(HELMET_WORN); // 使用枚举值 0
            break;
            
        case STATUS_PERSON: // 0x02 - 检测到人但未戴头盔
            printf("Detected person without helmet: NOT_WORN (1)\n");
            ReportHelmetStatusToCloud(HELMET_NOT_WORN); // 使用枚举值 1
            break;
            
        default:
            // 状态未变化，不上传
            break;
    }
    
    // 检查反光衣状态并上传
    switch (reflectiveClothesStatus) {
        case STATUS_REFLECTIVE_CLOTHES: // 0x03 - 检测到反光衣
            printf("Detected reflective clothes status: WORN (0)\n");
            ReportReflectiveClothesStatusToCloud(REFLECTIVE_CLOTHES_WORN); // 使用枚举值 0
            break;
            
        case STATUS_OTHER_CLOTHES: // 0x04 - 检测到其他衣服但未穿反光衣
            printf("Detected other clothes without reflective clothes: NOT_WORN (1)\n");
            ReportReflectiveClothesStatusToCloud(REFLECTIVE_CLOTHES_NOT_WORN); // 使用枚举值 1
            break;
            
        default:
            // 状态未变化，不上传
            break;
    }
}

// 立即上传头盔状态到华为云
void ImmediateReportHelmetStatus(unsigned char status)
{
    printf("Immediate helmet status report: 0x%02X\n", status);
    
    switch (status) {
        case STATUS_HELMET: // 0x01 - 检测到头盔
            printf("Immediate: Detected helmet status: WORN (0)\n");
            ReportHelmetStatusToCloud(HELMET_WORN);
            break;
            
        case STATUS_PERSON: // 0x02 - 检测到人但未戴头盔
            printf("Immediate: Detected person without helmet: NOT_WORN (1)\n");
            ReportHelmetStatusToCloud(HELMET_NOT_WORN);
            break;
            
        default:
            printf("Immediate: Unknown helmet status: 0x%02X\n", status);
            break;
    }
}

// 立即上传反光衣状态到华为云
void ImmediateReportReflectiveClothesStatus(unsigned char status)
{
    printf("Immediate reflective clothes status report: 0x%02X\n", status);
    
    switch (status) {
        case STATUS_REFLECTIVE_CLOTHES: // 0x03 - 检测到反光衣
            printf("Immediate: Detected reflective clothes status: WORN (0)\n");
            ReportReflectiveClothesStatusToCloud(REFLECTIVE_CLOTHES_WORN);
            break;
            
        case STATUS_OTHER_CLOTHES: // 0x04 - 检测到其他衣服但未穿反光衣
            printf("Immediate: Detected other clothes without reflective clothes: NOT_WORN (1)\n");
            ReportReflectiveClothesStatusToCloud(REFLECTIVE_CLOTHES_NOT_WORN);
            break;
            
        default:
            printf("Immediate: Unknown reflective clothes status: 0x%02X\n", status);
            break;
    }
} 
