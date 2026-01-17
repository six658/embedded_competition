#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include "hi_i2c.h"
#include "iot_errno.h"
#include "iot_i2c.h"
#include "hi_time.h"
#include "hi_uart.h"
#include "iot_pwm.h"
#include "hi_dma.h"
#include "hi_types_base.h"
#include "hi_i2s.h"
#include <time.h>
#include <hi_wifi_api.h>
#include <hi_errno.h>
#include <hi_task.h>
#include "MQTTClient.h" 

// 华为云MQTT参数
#define DEVICE_ID        "68662d9fd582f20018379b46_test001"
#define MQTT_CLIENT_ID   "68662d9fd582f20018379b46_test001_0_0_2025070308"
#define MQTT_USER_NAME   "68662d9fd582f20018379b46_test001"
#define MQTT_PASS_WORD   "3821b133112925870d5021c3855fc43f794f54292a288704f473cc2f3ea312a4"
#define SERVER_IP_ADDR   "117.78.5.125"
#define SERVER_IP_PORT   8883
#define REPORT_TOPIC     "$oc/devices/68662d9fd582f20018379b46_test001/sys/properties/report"

// WiFi参数
#define WIFI_SSID        "xpy"
#define WIFI_PWD         "12345678"

// WiFi连接流程
static int ConnectToWiFi(void) {
    hi_wifi_device_config ap_config = {0};
    strncpy((char *)ap_config.ssid, WIFI_SSID, sizeof(ap_config.ssid));
    strncpy((char *)ap_config.key, WIFI_PWD, sizeof(ap_config.key));
    ap_config.auth = HI_WIFI_SECURITY_WPA2PSK;
    ap_config.pairwise = HI_WIFI_PAIRWISE_TKIP_CCMP;
    ap_config.key_len = strlen(WIFI_PWD);
    ap_config.ssid_len = strlen(WIFI_SSID);
    ap_config.channel = 0;
    ap_config.mode = HI_WIFI_MODE_STA;
    ap_config.scan_ssid = 1;
    int ret = hi_wifi_sta_connect(&ap_config);
    if (ret != HI_ERR_SUCCESS) {
        printf("[WiFi] Connect failed! ret=%d\n", ret);
        return -1;
    }
    printf("[WiFi] Connected to SSID: %s\n", WIFI_SSID);
    return 0;
}

// 各传感器头文件
#include "30205.h"
#include "dx_gp10_hello.h"
#include "app_demo_aht20.h"
#include "app_demo_environment.h"
#include "max30102_hello.h"
#include "mpu6050.h"

// 30205 采集线程
typedef void (*osThreadFunc_t)(void *);

void TemperatureTask(void *arg) {
    (void)arg;
    max_init();
    while (1) {
        double temp = GetTemperature();
        printf("[30205] 温度: %.2f °C\n", temp);
        usleep(1000000);
    }
}

// dx_gp10 采集线程
void GpsTask(void *arg) {
    (void)arg;
    dx_gp10_uart_init();
    char buf[128];
    double lat = 0, lon = 0;
    while (1) {
        if (dx_gp10_read_line(buf, sizeof(buf)) > 0) {
            if (strncmp(buf, "$GPGGA", 6) == 0) {
                dx_gp10_parse_gpgga(buf, &lat, &lon);
                printf("[DX_GP10] GPS: lat=%.6f, lon=%.6f\n", lat, lon);
            }
        }
        usleep(100000);
    }
}

// environment 采集线程
void EnvironmentTask(void *arg) {
    (void)arg;
    IoTI2cInit(0, HI_I2C_IDX_BAUDRATE);
    IoTI2cSetBaudrate(0, HI_I2C_IDX_BAUDRATE);
    while (1) {
        GetAht20SensorData();
        float temp = GetAhtSensorValue(AHT_TEMPERATURE);
        float humi = GetAhtSensorValue(AHT_HUMIDITY);
        printf("[ENV] 温度: %.2f °C, 湿度: %.2f %%\n", temp, humi);
        usleep(1000000);
    }
}

// inmp441 采集线程
void INMP441Task(void *arg) {
    (void)arg;
    extern void i2s_init_demo(void);
    extern void i2s_main_demo(void);
    i2s_init_demo();
    sleep(2);
    i2s_main_demo(); 
}

// max30102 采集线程
void Max30102Task(void *arg) {
    (void)arg;
    max30102_init();
    uint8_t IR_channel_data, RED_channel_data;
    while (1) {
        max30102_FIFO_Read_Data(&RED_channel_data, &IR_channel_data);
        printf("[MAX30102] RED=%d, IR=%d\n", RED_channel_data, IR_channel_data);
        usleep(600000);
    }
}

// mpu6050 采集线程
void MPU6050Task(void *arg) {
    (void)arg;
    float ax, ay, az, gx, gy, gz, temp;
    MPU6050_Init();
    while (1) {
        MPU6050_GetData(&ax, &ay, &az, &gx, &gy, &gz, &temp);
        printf("[MPU6050] ACC: X=%.2f Y=%.2f Z=%.2f | GYRO: X=%.2f Y=%.2f Z=%.2f | TEMP=%.2f\n", ax, ay, az, gx, gy, gz, temp);
        usleep(500000);
    }
}

typedef struct {
    float temp30205;
    double lat, lon;
    float env_temp, env_humi;
    int inmp441;
    int max30102_red, max30102_ir;
    float mpu_ax, mpu_ay, mpu_az, mpu_gx, mpu_gy, mpu_gz, mpu_temp;
} SensorData;
SensorData g_sensorData;

// 获取ISO8601时间戳
void get_iso8601_time(char *buf, size_t len) {
    time_t now = time(NULL);
    struct tm *tm_utc = gmtime(&now);
    strftime(buf, len, "%Y-%m-%dT%H:%M:%SZ", tm_utc);
}

// 属性上报JSON并上传
void UploadSensorDataToCloud(void) {
    char json[1024];
    char event_time[32];
    get_iso8601_time(event_time, sizeof(event_time));
    snprintf(json, sizeof(json),
        "{"
        "\"services\":[{"
            "\"service_id\":\"SensorCollection\"," 
            "\"properties\":{"
                "\"temperature\":%.2f,"
                "\"humidity\":%.2f,"
                "\"lat\":%.6f,"
                "\"lon\":%.6f,"
                "\"inmp441\":%d,"
                "\"max30102_red\":%d,"
                "\"max30102_ir\":%d,"
                "\"mpu_ax\":%.2f,"
                "\"mpu_ay\":%.2f,"
                "\"mpu_az\":%.2f,"
                "\"mpu_gx\":%.2f,"
                "\"mpu_gy\":%.2f,"
                "\"mpu_gz\":%.2f,"
                "\"mpu_temp\":%.2f"
            "},"
            "\"event_time\":\"%s\""
        "}]"
        "}",
        g_sensorData.temp30205, g_sensorData.env_humi,
        g_sensorData.lat, g_sensorData.lon,
        g_sensorData.inmp441, g_sensorData.max30102_red, g_sensorData.max30102_ir,
        g_sensorData.mpu_ax, g_sensorData.mpu_ay, g_sensorData.mpu_az,
        g_sensorData.mpu_gx, g_sensorData.mpu_gy, g_sensorData.mpu_gz, g_sensorData.mpu_temp,
        event_time
    );
    // 调用MQTT发布接口
    printf("[MQTT] topic: %s\npayload: %s\n", REPORT_TOPIC, json);
    printf("[MQTT] client_id: %s, username: %s, password: %s, server: %s:%d\n", MQTT_CLIENT_ID, MQTT_USER_NAME, MQTT_PASS_WORD, SERVER_IP_ADDR, SERVER_IP_PORT);
}

#define MQTT_BUF_SIZE 1024
static unsigned char mqtt_sendbuf[MQTT_BUF_SIZE];
static unsigned char mqtt_readbuf[MQTT_BUF_SIZE];
Network network;
MQTTClient client;

// 连接到MQTT服务器
int ConnectToMqttServer(void) {
    int rc;
    NetworkInit(&network);
    rc = NetworkConnect(&network, SERVER_IP_ADDR, SERVER_IP_PORT);
    if (rc != 0) {
        printf("[MQTT] NetworkConnect failed: %d\n", rc);
        return -1;
    }
    MQTTClientInit(&client, &network, 30000, mqtt_sendbuf, MQTT_BUF_SIZE, mqtt_readbuf, MQTT_BUF_SIZE);

    MQTTPacket_connectData connectData = MQTTPacket_connectData_initializer;
    connectData.MQTTVersion = 4;
    connectData.clientID.cstring = MQTT_CLIENT_ID;
    connectData.username.cstring = MQTT_USER_NAME;
    connectData.password.cstring = MQTT_PASS_WORD;
    connectData.keepAliveInterval = 60;
    connectData.cleansession = 1;

    rc = MQTTConnect(&client, &connectData);
    if (rc != 0) {
        printf("[MQTT] MQTTConnect failed: %d\n", rc);
        return -1;
    }
    printf("[MQTT] Connected to server %s:%d\n", SERVER_IP_ADDR, SERVER_IP_PORT);
    return 0;
}

// 发布数据到华为云
int PublishToHuaweiCloud(const char *topic, const char *payload) {
    MQTTMessage message;
    message.qos = QOS1;
    message.retained = 0;
    message.payload = (void *)payload;
    message.payloadlen = strlen(payload);

    int rc = MQTTPublish(&client, topic, &message);
    if (rc != 0) {
        printf("[MQTT] Publish failed: %d\n", rc);
        return -1;
    }
    printf("[MQTT] Publish success: %s\n", payload);
    return 0;
}

void MqttUploadTask(void *arg) {
    (void)arg;
    // 连接WiFi
    while (ConnectToWiFi() != 0) {
        printf("[WiFi] Retry connect...\n");
        hi_sleep(2000);
    }
    // 连接MQTT服务器
    while (ConnectToMqttServer() != 0) {
        printf("[MQTT] Retry connect...\n");
        hi_sleep(2000);
    }
    while (1) {
        char json[1024];
        char event_time[32];
        get_iso8601_time(event_time, sizeof(event_time));
        snprintf(json, sizeof(json),
            "{"
            "\"services\":[{"
                "\"service_id\":\"SensorCollection\","
                "\"properties\":{"
                    "\"temperature\":%.2f,"
                    "\"humidity\":%.2f,"
                    "\"lat\":%.6f,"
                    "\"lon\":%.6f,"
                    "\"inmp441\":%d,"
                    "\"max30102_red\":%d,"
                    "\"max30102_ir\":%d,"
                    "\"mpu_ax\":%.2f,"
                    "\"mpu_ay\":%.2f,"
                    "\"mpu_az\":%.2f,"
                    "\"mpu_gx\":%.2f,"
                    "\"mpu_gy\":%.2f,"
                    "\"mpu_gz\":%.2f,"
                    "\"mpu_temp\":%.2f"
                "},"
                "\"event_time\":\"%s\""
            "}]"
            "}",
            g_sensorData.temp30205, g_sensorData.env_humi,
            g_sensorData.lat, g_sensorData.lon,
            g_sensorData.inmp441, g_sensorData.max30102_red, g_sensorData.max30102_ir,
            g_sensorData.mpu_ax, g_sensorData.mpu_ay, g_sensorData.mpu_az,
            g_sensorData.mpu_gx, g_sensorData.mpu_gy, g_sensorData.mpu_gz, g_sensorData.mpu_temp,
            event_time
        );
        PublishToHuaweiCloud(REPORT_TOPIC, json);
        MQTTYield(&client, 1000); // 保持心跳
        usleep(2000 * 1000); // 2秒上传一次
    }
}

// 主入口，创建所有线程
static void MultiSensorDemo(void) {
    osThreadAttr_t attr = {0};
    attr.stack_size = 8192;
    attr.priority = osPriorityNormal;

    attr.name = "TemperatureTask";
    osThreadNew((osThreadFunc_t)TemperatureTask, NULL, &attr);

    attr.name = "GpsTask";
    osThreadNew((osThreadFunc_t)GpsTask, NULL, &attr);

    attr.name = "EnvironmentTask";
    osThreadNew((osThreadFunc_t)EnvironmentTask, NULL, &attr);

    attr.name = "INMP441Task";
    osThreadNew((osThreadFunc_t)INMP441Task, NULL, &attr);

    attr.name = "Max30102Task";
    osThreadNew((osThreadFunc_t)Max30102Task, NULL, &attr);

    attr.name = "MPU6050Task";
    osThreadNew((osThreadFunc_t)MPU6050Task, NULL, &attr);
    attr.name = "MqttUploadTask";
    osThreadNew((osThreadFunc_t)MqttUploadTask, NULL, &attr);
}

SYS_RUN(MultiSensorDemo); 