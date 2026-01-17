#include <stdio.h>
#include <string.h>
#include "iot_config.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifi_connecter.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_watchdog.h"
#include "cjson_init.h"
#include "hi_stdlib.h"
#include "cJSON.h"
#include "iot_i2c.h"
#include "iot_errno.h"
#include "hi_i2c.h"
#include "sht31.h"

#define FAN_GPIO        IOT_IO_NAME_GPIO_11
#define FAN_GPIO_FUNC   IOT_IO_FUNC_GPIO_11_GPIO
#define HUMIDIFIER_GPIO IOT_IO_NAME_GPIO_4
#define HUMIDIFIER_GPIO_FUNC    IOT_IO_FUNC_GPIO_4_GPIO
#define HEATER_GPIO  IOT_IO_NAME_GPIO_5
#define HEATER_GPIO_FUNC    IOT_IO_FUNC_GPIO_5_GPIO
#define LIGHT_GPIO  IOT_IO_NAME_GPIO_13
#define LIGHT_GPIO_FUNC    IOT_IO_FUNC_GPIO_13_GPIO
// 定义GPIO管脚
#define STEP_ENABLE_PIN IOT_IO_NAME_GPIO_6
#define STEP_STEP_PIN   IOT_IO_NAME_GPIO_7
#define STEP_DIR_PIN    IOT_IO_NAME_GPIO_8
#define ROTATE_CLOCKWISE IOT_GPIO_VALUE0
#define ROTATE_ANTICLOCKWISE IOT_GPIO_VALUE1

#define TOPIC_SET_PROPERTIES "$oc/devices/67d4046e375e694aa6928402_dev1/sys/properties/set/"

// 全局变量及互斥锁句柄
double g_SHT31_T = 0;
double g_SHT31_H = 0;
int    g_fan = 0;
int    g_heater = 0;
int    g_humidifier = 0;
int    g_light = 0;
int    g_stepmotor = 0;

double g_Desired_T = 37;
double g_Desired_H = 55;

int g_flip_angle = 45;          // 每次翻转角度


int g_flip_current_dir = ROTATE_CLOCKWISE; // 当前方向
char g_flip_record[128] = "尚未翻蛋"; // 初始状态

osMutexId_t g_data_mutex;  // 用于保护共享数据的互斥锁

// 初始化互斥锁
void DataMutex_Init(void)
{
    osMutexAttr_t attr = { .name = "dataMutex" };
    g_data_mutex = osMutexNew(&attr);
    if (g_data_mutex == NULL) {
        printf("创建互斥锁失败！\n");
    }
}

/*****************************
 * 风扇控制函数
 *****************************/
void Fan_Init(void)
{
    IoTGpioInit(FAN_GPIO);
    IoSetFunc(FAN_GPIO, FAN_GPIO_FUNC);
    IoTGpioSetDir(FAN_GPIO, IOT_GPIO_DIR_OUT);
    // 默认关闭风扇
    IoTGpioSetOutputVal(FAN_GPIO, IOT_GPIO_VALUE0);
   
}

void Fan_On(void)
{
    IoTGpioSetOutputVal(FAN_GPIO, IOT_GPIO_VALUE1);
}

void Fan_Off(void)
{
    IoTGpioSetOutputVal(FAN_GPIO, IOT_GPIO_VALUE0);

}

/*****************************
 * 加湿器控制函数
 *****************************/
void Humidifier_Init()
{
    IoTGpioInit(HUMIDIFIER_GPIO);
    IoSetFunc(HUMIDIFIER_GPIO, HUMIDIFIER_GPIO_FUNC);
    IoTGpioSetDir(HUMIDIFIER_GPIO, IOT_GPIO_DIR_OUT);
    // 默认关闭加湿器
    IoTGpioSetOutputVal(HUMIDIFIER_GPIO, IOT_GPIO_VALUE0);
}

void Humidifier_On(void)
{
    IoTGpioSetOutputVal(HUMIDIFIER_GPIO, IOT_GPIO_VALUE1);
}

void Humidifier_Off(void)
{
    IoTGpioSetOutputVal(HUMIDIFIER_GPIO, IOT_GPIO_VALUE0);
}

/*****************************
 * 加热板控制函数
 *****************************/
void Heater_Init()
{
    IoTGpioInit(HEATER_GPIO);
    IoSetFunc(HEATER_GPIO, HEATER_GPIO_FUNC);
    IoTGpioSetDir(HEATER_GPIO, IOT_GPIO_DIR_OUT);
    // 默认关闭加热器
    IoTGpioSetOutputVal(HEATER_GPIO, IOT_GPIO_VALUE0);
}

void Heater_On(void)
{
    IoTGpioSetOutputVal(HEATER_GPIO, IOT_GPIO_VALUE1);
}

void Heater_Off(void)
{
    IoTGpioSetOutputVal(HEATER_GPIO, IOT_GPIO_VALUE0);
}

/*****************************
 * LED控制函数
 *****************************/
void Light_Init()
{
    IoTGpioInit(LIGHT_GPIO);
    IoSetFunc(LIGHT_GPIO, LIGHT_GPIO_FUNC);
    IoTGpioSetDir(LIGHT_GPIO, IOT_GPIO_DIR_OUT);
    // 默认关闭照灯
    IoTGpioSetOutputVal(LIGHT_GPIO, IOT_GPIO_VALUE0);
}

void Light_On(void)
{
    IoTGpioSetOutputVal(LIGHT_GPIO, IOT_GPIO_VALUE1);
}

void Light_Off(void)
{
    IoTGpioSetOutputVal(LIGHT_GPIO, IOT_GPIO_VALUE0);
}


/*****************************
 * 步进电机函数
 *****************************/
void StepMotor_Init(void) {
    //初始化
    IoTGpioInit(STEP_ENABLE_PIN);
    IoTGpioInit(STEP_STEP_PIN);
    IoTGpioInit(STEP_DIR_PIN);

    IoSetFunc(STEP_ENABLE_PIN,IOT_IO_FUNC_GPIO_6_GPIO);
    IoSetFunc(STEP_STEP_PIN,IOT_IO_FUNC_GPIO_7_GPIO);
    IoSetFunc(STEP_DIR_PIN,IOT_IO_FUNC_GPIO_8_GPIO);
    // 设置GPIO方向为输出
    IoTGpioSetDir(STEP_ENABLE_PIN, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(STEP_STEP_PIN, IOT_GPIO_DIR_OUT);
    IoTGpioSetDir(STEP_DIR_PIN, IOT_GPIO_DIR_OUT);

    // 默认禁用电机
    IoTGpioSetOutputVal(STEP_ENABLE_PIN, IOT_GPIO_VALUE1); //使能低电平有效
    IoTGpioSetOutputVal(STEP_STEP_PIN, IOT_GPIO_VALUE0); 
    IoTGpioSetOutputVal(STEP_DIR_PIN, IOT_GPIO_VALUE0); 
}

// 设置电机方向
void StepMotor_SetDirection(uint8_t dir) {
    IoTGpioSetOutputVal(STEP_DIR_PIN, dir);
    osDelay(5); 
}

// 使能电机
void StepMotor_Enable(void) {
    IoTGpioSetOutputVal(STEP_ENABLE_PIN, IOT_GPIO_VALUE0); //使能低电平有效
}

// 禁用电机
void StepMotor_Disable(void) {
    IoTGpioSetOutputVal(STEP_ENABLE_PIN, IOT_GPIO_VALUE1);
}

// 单步控制
void StepMotor_Step() {
    IoTGpioSetOutputVal(STEP_STEP_PIN, IOT_GPIO_VALUE1); //接收脉冲信号会运转
    osDelay(10); // 可能需要调整延时
    IoTGpioSetOutputVal(STEP_STEP_PIN, IOT_GPIO_VALUE0);
    osDelay(10);
}

// 电机旋转控制函数
void StepMotor_Rotate(uint16_t steps, uint8_t direction) {
    StepMotor_SetDirection(direction);
    //转动步数=转动角度
    for(uint16_t i = 0; i < steps; i++) { 
        StepMotor_Step();
    }
}

/*****************************
 * 属性下发处理回调函数
 *****************************/
static void PropertiesSetCallback(char *payload)
{
    printf("Received Request: %s\r\n", payload);

    cJSON *root = cJSON_Parse(payload);
    if (root == NULL) {
        printf("JSON 解析失败\r\n");
        cJSON_Delete(root);
        return;
    }

    // 获取 requestid 备用
    cJSON *requestid_item = cJSON_GetObjectItem(root, "requestid");
    if (requestid_item && cJSON_IsString(requestid_item)) {
        printf("收到的 requestid: %s\r\n", requestid_item->valuestring);
    } else {
        printf("未找到 requestid 字段\r\n");
    }

    // 获取 services 数组
    cJSON *services = cJSON_GetObjectItem(root, "services");
    if (services == NULL || !cJSON_IsArray(services)) {
        printf("services 数据不存在或格式错误\r\n");
        cJSON_Delete(root);
        return;
    }

    int services_count = cJSON_GetArraySize(services);
    for (int i = 0; i < services_count; i++) {
        cJSON *service = cJSON_GetArrayItem(services, i);
        cJSON *service_id = cJSON_GetObjectItem(service, "service_id");
        if (service_id && cJSON_IsString(service_id)) {
            // 查找 hi3861 服务
            if (strcmp(service_id->valuestring, "hi3861") == 0) {
                cJSON *properties = cJSON_GetObjectItem(service, "properties");

                // 保护共享数据
                osMutexAcquire(g_data_mutex, osWaitForever);

                // 更新 Desired_T
                cJSON *item = cJSON_GetObjectItem(properties, "Desired_T");
                if (item && cJSON_IsNumber(item)) {
                    g_Desired_T = item->valuedouble;
                } else {
                    printf("Wrong:fail to get Desired_T!\n");
                }

                // 更新 Desired_H
                item = cJSON_GetObjectItem(properties, "Desired_H");
                if (item && cJSON_IsNumber(item)) {
                    g_Desired_H = item->valuedouble;
                } else {
                    printf("Wrong:fail to get Desired_H!\n");
                }
                    
                // 更新灯状态
                item = cJSON_GetObjectItem(properties, "light");
                if (item && cJSON_IsNumber(item)) {
                    g_light = item->valueint;
                    if (g_light == 1)
                        Light_On();
                    else
                        Light_Off();
                } else {
                    printf("未收到 light 字段, 保持原状态: %d\n", g_light);
                }

                item = cJSON_GetObjectItem(properties, "flip_angle");
                if (item && cJSON_IsNumber(item)) {
                    g_flip_angle = item->valueint;
                    printf("更新 flip_angle = %d 度\n", g_flip_angle);
                }

                // 更新电机状态
                item = cJSON_GetObjectItem(properties, "stepmotor");
                if (item && cJSON_IsNumber(item)) {
                    g_stepmotor = item->valueint;
                    if (g_stepmotor == 1) {
                        StepMotor_Enable();

                        // 翻蛋步数计算（例如 45度 -> 25步）
                        int steps = (int)(g_flip_angle * (200.0 / 360.0));

                        // 执行当前方向翻蛋
                        StepMotor_Rotate(steps, g_flip_current_dir);

                        // 更新翻蛋记录
                        if (g_flip_current_dir == ROTATE_CLOCKWISE) {
                            strcpy(g_flip_record, "交替：顺时针");
                            g_flip_current_dir = ROTATE_ANTICLOCKWISE;
                        } else {
                            strcpy(g_flip_record, "交替：逆时针");
                            g_flip_current_dir = ROTATE_CLOCKWISE;
                        }

                        g_stepmotor = 0;  // 翻蛋完成，复位标志
                        StepMotor_Disable();
                    }
                    else
                        StepMotor_Disable(); 
                }
                else {
                    printf("未收到 stepmotor 字段, 保持原状态: %d\n", g_stepmotor);
                }
                    
                }
                osMutexRelease(g_data_mutex);
            }
        }
    cJSON_Delete(root);
}

/*****************************
 * MQTT 消息回调函数
 *****************************/
static void DemoMsgRcvCallBack(int qos, char *topic, char *payload)
{
    printf("MQTT 订阅回调: qos=%d, topic pointer = %p, payload pointer = %p\n", qos, topic, payload);
    if (!topic) {
        printf("MQTT 订阅回调收到 NULL topic\n");
        return;
    }

    if (!payload) {
        printf("MQTT 订阅回调收到 NULL payload, Topic: %s\n", topic);
        return;
    }

    char *payload_copy = strdup(payload);
    if (!payload_copy) {
        printf("内存分配失败\n");
        return;
    }

    printf("收到MQTT消息, Topic: %s, Payload: %s\n", topic, payload_copy);

    if (strncmp(topic, TOPIC_SET_PROPERTIES, strlen(TOPIC_SET_PROPERTIES)) == 0) {
        PropertiesSetCallback(payload_copy);
    }
    printf("MQTT 消息长度: %d\n", (int)strlen(payload));
    free(payload_copy);
}

/*****************************
 * 设备上报函数
 *****************************/
void IotPublishSample(void)
{
    IoTProfileService service;
    IoTProfileKV sht31Temp, sht31Humid, lightStatus, desiredTemp, desiredHum, stepmotorStatus, fanStatus, humidifierStatus,heaterStatus;
    IoTProfileKV flipAngle, flipDir, flipRecord;
    printf("上报设备状态:\n");

    // 在上报前获取数据（加锁保护）
    osMutexAcquire(g_data_mutex, osWaitForever);
    double temp = g_SHT31_T;
    double humid = g_SHT31_H;
    int light = g_light;
    double desiredT = g_Desired_T;
    double desiredH = g_Desired_H;
    int stepmotor = g_stepmotor;
    int fan = g_fan;
    int heater = g_heater;
    int humidifier = g_humidifier;
    int flip_angle=g_flip_angle;
    int flip_current_dir=g_flip_current_dir;
    char *flip_record=g_flip_record;
    osMutexRelease(g_data_mutex);

    // 构造属性 - 温度
    memset_s(&sht31Temp, sizeof(sht31Temp), 0, sizeof(sht31Temp));
    sht31Temp.type = EN_IOT_DATATYPE_DOUBLE;
    sht31Temp.key = "SHT31_T";
    sht31Temp.dValue = temp;
    sht31Temp.nxt = &sht31Humid;

    // 构造属性 - 湿度
    memset_s(&sht31Humid, sizeof(sht31Humid), 0, sizeof(sht31Humid));
    sht31Humid.type = EN_IOT_DATATYPE_DOUBLE;
    sht31Humid.key = "SHT31_H";
    sht31Humid.dValue = humid;
    sht31Humid.nxt = &lightStatus;

    // 构造属性 - 灯状态
    memset_s(&lightStatus, sizeof(lightStatus), 0, sizeof(lightStatus));
    lightStatus.type = EN_IOT_DATATYPE_INT;
    lightStatus.key = "light";
    lightStatus.iValue = light;
    lightStatus.nxt = &desiredTemp;

    // 构造属性 - 设定温度
    memset_s(&desiredTemp, sizeof(desiredTemp), 0, sizeof(desiredTemp));
    desiredTemp.type = EN_IOT_DATATYPE_DOUBLE;
    desiredTemp.key = "Desired_T";
    desiredTemp.dValue = desiredT;
    desiredTemp.nxt = &desiredHum;
    
    // 构造属性 - 设定湿度
    memset_s(&desiredHum, sizeof(desiredHum), 0, sizeof(desiredHum));
    desiredHum.type = EN_IOT_DATATYPE_DOUBLE;
    desiredHum.key = "Desired_H";
    desiredHum.dValue = desiredH;
    desiredHum.nxt = &fanStatus;

    // 构造属性 - 风扇状态
    memset_s(&fanStatus, sizeof(fanStatus), 0, sizeof(fanStatus));
    fanStatus.type = EN_IOT_DATATYPE_INT;
    fanStatus.key = "fan";
    fanStatus.iValue = fan;
    fanStatus.nxt = &heaterStatus;

    // 构造属性 - 加热器状态
    memset_s(&heaterStatus, sizeof(heaterStatus), 0, sizeof(heaterStatus));
    heaterStatus.type = EN_IOT_DATATYPE_DOUBLE;
    heaterStatus.key = "heater";
    heaterStatus.dValue = heater;
    heaterStatus.nxt = &humidifierStatus;

    // 构造属性 - 加湿器状态
    memset_s(&humidifierStatus, sizeof(humidifierStatus), 0, sizeof(humidifierStatus));
    humidifierStatus.type = EN_IOT_DATATYPE_DOUBLE;
    humidifierStatus.key = "humidifier";
    humidifierStatus.dValue = humidifier;
    humidifierStatus.nxt = &flipAngle;

    //构造属性 - 翻蛋状态

    // flip_angle
    memset_s(&flipAngle, sizeof(flipAngle), 0, sizeof(flipAngle));
    flipAngle.type = EN_IOT_DATATYPE_INT;
    flipAngle.key = "flip_angle";
    flipAngle.iValue = flip_angle;
    flipAngle.nxt = &flipDir;

    // flip_current_dir
    memset_s(&flipDir, sizeof(flipDir), 0, sizeof(flipDir));
    flipDir.type = EN_IOT_DATATYPE_STRING;
    flipDir.key = "flip_current_dir";
    flipDir.value = (flip_current_dir == ROTATE_CLOCKWISE) ? "clockwise" : "counterclockwise";
    flipDir.nxt = &flipRecord;

    // flip_record
    memset_s(&flipRecord, sizeof(flipRecord), 0, sizeof(flipRecord));
    flipRecord.type = EN_IOT_DATATYPE_STRING;
    flipRecord.key = "flip_record";
    flipRecord.value = flip_record;
    flipRecord.nxt = NULL;

    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "hi3861";
    service.serviceProperty = &sht31Temp;

    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
    printf("上报温度: %.2f, 湿度: %.2f, 灯状态: %d, 设定温度: %.2f, 设定湿度: %.2f, 电机状态: %d,风扇状态: %d,加热器状态: %d,加湿器状态: %d\n",
           temp, humid, light, desiredT, desiredH, stepmotor, fan, heater, humidifier);
    
}


/*****************************
 * IoT 平台任务入口
 *****************************/
static void DemoEntry(void)
{
    ConnectToHotspot();
    Fan_Init();
    Humidifier_Init();
    Heater_Init();
    Light_Init();
    StepMotor_Init();

    CJsonInit();
    IoTMain();
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    TaskMsleep(40000); // 连接云平台（实际延时为 30 秒）

    /* 主动上报 */
    while (1) {
        TaskMsleep(2000);
        IotPublishSample();
    }
}

/*****************************
 * SHT31 传感器任务：周期性读取温湿度，并根据阈值自动控制
 *****************************/
static void SHT31_Task(void)
{
    double temperature, humidity;
    SHT31_Init();
    while (1)
    {
        SHT31_ReadTempHumi(&temperature, &humidity, SHT31_MEAS_HIGHREP_STRETCH);

        // 加锁更新共享数据
        osMutexAcquire(g_data_mutex, osWaitForever);
        g_SHT31_T = temperature;
        g_SHT31_H = humidity;
        // 风扇控制：高温或高湿
        if (temperature > g_Desired_T * 1.1 || humidity > g_Desired_H * 1.1)
        {
            Fan_On(); g_fan = 1;
        }
        else
        {
            Fan_Off(); g_fan = 0;
        }

        // 加热器控制：低温（只有在风扇关闭的前提下）
        if (temperature < g_Desired_T * 0.9 && !g_fan)
        {
            Heater_On(); g_heater = 1;
        }
        else
        {
            Heater_Off(); g_heater = 0;
        }

        // 加湿器控制：低湿（也建议在风扇关闭时再加湿，否则容易效率低下或对环境影响过大）
        if (humidity < g_Desired_H * 0.9 && !g_fan)
        {
            Humidifier_On(); g_humidifier = 1;
        }
        else
        {
            Humidifier_Off(); g_humidifier = 0;
        }

        printf("T: %.2f°C, H: %.2f%% | Fan: %s, Heater: %s, Humidifier: %s, Light: %s\n",
            temperature, humidity,
            g_fan ? "ON" : "OFF",
            g_heater ? "ON" : "OFF",
            g_humidifier ? "ON" : "OFF",
            g_light ? "ON" : "OFF");

        osMutexRelease(g_data_mutex);

        osDelay(1000);  // 每秒读取一次
    }
}

/*****************************
 * 任务创建及系统入口
 *****************************/
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR      28
#define CN_IOT_TASK_NAME       "IOTDEMO"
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
        printf("[TrafficLight] Failed to create IOTDEMO!\n");
    }
}

#define CN_SHT31_TASK_STACKSIZE  4096
#define CN_SHT31_TASK_PRIOR      osPriorityNormal
#define CN_SHT31_TASK_NAME       "SHT31_TASK"
static void AppSHT31Task(void)
{
    osThreadAttr_t attr;
    attr.name = CN_SHT31_TASK_NAME;
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_SHT31_TASK_STACKSIZE;
    attr.priority = CN_SHT31_TASK_PRIOR;
    if (osThreadNew((osThreadFunc_t)SHT31_Task, NULL, &attr) == NULL) {
        printf("创建 SHT31_TASK 线程失败！\n");
    }
}

/*****************************
 * 系统启动入口，创建所有任务
 *****************************/
static void AppDemo(void)
{
    DataMutex_Init();
    AppDemoIot();
    AppSHT31Task();
}

SYS_RUN(AppDemo);
