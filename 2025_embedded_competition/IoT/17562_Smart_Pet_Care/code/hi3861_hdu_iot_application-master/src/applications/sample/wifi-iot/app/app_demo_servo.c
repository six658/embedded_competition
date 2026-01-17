#include <stdio.h>
#include <string.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "servo_control.h"
#include "wifi_connecter.h"
#include "cjson_init.h"
#include "hi_stdlib.h"
#include "iot_main.h"
#include "dht_sensor.h"
#include "iot_profile.h"
#include "iot_config.h"
#include <math.h>
#include <stdlib.h>
#include "ble_control.h"
#include "hx711.h"  // HX711 头文件


// 函数声明
static void TempHumidityTask(void *arg);
static void ServoMainTask(void *arg);
static void Hx711Task(void *arg);  // 新增：称重任务声明

// MQTT消息回调函数
static void CloudMsgCallback(int qos, char *topic, char *payload)
{
    (void)qos;
    (void)topic;

    printf("[CLOUD] Received message: %s\n", payload);

    if (strstr(payload, "ServoControl")) {
        CloudControlServo(payload);

        ReportServoStatus("Running"); 
        ReportServoStatus("Completed");
    }
    if (strstr(payload, "\"command_name\":\"GetCollarData\"")) {
        printf("[CLOUD] Received GetCollarData command\n");
        StartBleCommunication();
    }
    if (strstr(payload, "\"command_name\":\"start\"")) {
    printf("[CLOUD] Received START command\n");
    HX711_HandleStart();
}

    if (strstr(payload, "\"command_name\":\"end\"")) {
        printf("[CLOUD] Received END command\n");
        HX711_HandleEnd();
    }


}

void ReportTempHumidity(float temperature, float humidity)
{
    // 合理范围检查
    if (temperature < -50.0f || temperature > 100.0f || humidity < 0.0f || humidity > 100.0f) {
        printf("[ERROR] Abnormal temperature or humidity: T=%.2f H=%.2f\n", temperature, humidity);
        return;
    }

    static char tempStr[16], humStr[16];
    int tempInt = (int)(temperature * 100);
    int humInt = (int)(humidity * 100);

    snprintf(tempStr, sizeof(tempStr), "%d.%02d", tempInt / 100, abs(tempInt % 100));
    snprintf(humStr, sizeof(humStr), "%d.%02d", humInt / 100, abs(humInt % 100));

    IoTProfileService service;
    IoTProfileKV kvTemp, kvHumidity;

    memset(&service, 0, sizeof(service));
    memset(&kvTemp, 0, sizeof(kvTemp));
    memset(&kvHumidity, 0, sizeof(kvHumidity));

    kvTemp.key = TEMPERATURE_KEY;
    kvTemp.type = EN_IOT_DATATYPE_STRING;
    kvTemp.value = tempStr;
    kvTemp.nxt = &kvHumidity;

    kvHumidity.key = HUMIDITY_KEY;
    kvHumidity.type = EN_IOT_DATATYPE_STRING;
    kvHumidity.value = humStr;
    kvHumidity.nxt = NULL;

    service.serviceID = ENVIRONMENT_SERVICE;
    service.serviceProperty = &kvTemp;
    service.eventTime = NULL;
    service.nxt = NULL;

    printf("[ReportTempHumidity] Uploading T=%s H=%s\n", tempStr, humStr);
    int ret = IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    if (ret != 0) {
        printf("[ReportTempHumidity] Upload failed, ret = %d\n", ret);
    }
}




// 温湿度读取线程
static void TempHumidityTask(void *arg)
{
    (void)arg;
    DHT_Data data;

    DHT_Init();
    osDelay(2000);

    while (1) {
        if (DHT_Read(&data) == 0) {
            ReportTempHumidity(data.temperature, data.humidity);
        } else {
            printf("[DHT] Read failed\n");
        }
        osDelay(10000);
    }
}

// 主任务
static void ServoMainTask(void *arg)
{
    (void)arg;
    IoTWatchDogDisable();

    Servo_Init();
    BleUartInit();
    hx711_init();
    ConnectToHotspot();
    CJsonInit();
    IoTSetMsgCallback(CloudMsgCallback);
    IoTMain();

    // 启动温湿度任务线程
    osThreadAttr_t th_attr = {
        .name = "TempHumidityTask",
        .stack_size = 4096,
        .priority = osPriorityBelowNormal,
    };
    osThreadNew(TempHumidityTask, NULL, &th_attr);



    uint32_t lastReportTime = osKernelGetTickCount();
    
    while (1) {
        BleProcessUartData();
        
        uint32_t now = osKernelGetTickCount();
        if (now - lastReportTime >= 30000) {
            ReportServoStatus("Idle");
            lastReportTime = now;
        }

        osDelay(10);
    }
}

// 应用入口
void ServoAppEntry(void)
{
    osThreadAttr_t attr = {
        .name = "ServoMainTask",
        .stack_size = 4096,
        .priority = osPriorityNormal,
    };

    if (osThreadNew(ServoMainTask, NULL, &attr) == NULL) {
        printf("[ERROR] Failed to create ServoMainTask!\n");
    } else {
        printf("[INFO] ServoMainTask started\n");
    }
}

APP_FEATURE_INIT(ServoAppEntry);
