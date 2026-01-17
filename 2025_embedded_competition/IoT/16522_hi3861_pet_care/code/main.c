#include <stdio.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "los_task.h"
#include "dht11.h"
#include "water.h"
#include "hx711.h"
#include "stepper.h"
#include "wifiiot_uart.h"
#include "wifiiot_errno.h"
#include "wifi_connect.h"
#include "lwip/sockets.h"
#include "oc_mqtt.h"
#include "oc_mqtt_profile_package.h"
#include "cJSON.h"

#define UART_IDX WIFI_IOT_UART_IDX_1
#define UART_BAUDRATE 115200
#define UART_BUFF_SIZE 2 // 接受缓冲区的大小 

// 温湿度阈值
#define TEMP_THRESHOLD  30
#define HUMI_THRESHOLD  70

// 华为云连接信息
#define CLIENT_ID "686bae349d22db24200cf346_20252026202720_0_0_2025070813"
#define USERNAME "686bae349d22db24200cf346_20252026202720"
#define PASSWORD "c6a76596115daf379c35c55e79406b7c4c68d2f5e8ac190e78474e8c97a7f26a"

// 控制模式枚举
typedef enum {
    AUTO_MODE = 0,    // 自动控制模式
    VOICE_MODE = 1,   // 语音控制模式
    CLOUD_MODE = 2    // 远程控制模式
} ControlMode;

// 设备状态结构体：存储设备各部分的工作状态
typedef struct {
    int connected;
    int fan;
    int feeding;
    int watering;
} app_cb_t;

// 全局变量
static int motorState = 0;
static ControlMode currentMode = AUTO_MODE;// 当前控制模式：自动模式（默认）
static app_cb_t g_app_cb = {0};// 应用状态回调结构体
static osMessageQueueId_t mid_MsgQueue;// 消息队列ID

// 消息类型定义
typedef enum {
    en_msg_cmd = 0,// 命令消息
    en_msg_report,// 上报消息
} en_msg_type_t;

typedef struct {
    char *request_id;// 请求ID
    char *payload;// 负载数据
} cmd_t;

typedef struct {
    int temp;
    int humi;
    int water_level;
    int food_remainder;
    char *fan_status;
    char *feeding_status;
    char *watering_status;
} report_t;

// 应用消息结构体：包含消息类型和具体消息内容
typedef struct {
    en_msg_type_t msg_type;// 消息类型
    union {
        cmd_t cmd;// 命令消息
        report_t report;// 上报消息
    } msg;
} app_msg_t;

// 重置所有执行机构状态
static void Reset_All_Actuators(void) {
    FAN_OFF();
    Pump_Control(0);
    if(motorState == 1) {
        Stepper_Rotate(-180);
        motorState = 0;
    }
    printf("\r\n");
    printf("所有执行机构已重置\r\n");
}

// 华为云命令响应回调
void oc_cmd_rsp_cb(uint8_t *recv_data, size_t recv_size, uint8_t **resp_data, size_t *resp_size) {
    app_msg_t *app_msg = malloc(sizeof(app_msg_t));// 分配消息结构体内存
    if (app_msg == NULL) {
        printf("Failed to allocate memory for app_msg!\n");
        return;
    }
    
    app_msg->msg_type = en_msg_cmd;// 设置消息类型为命令
    app_msg->msg.cmd.payload = (char *)recv_data;// 保存接收到的命令数据
    
    printf("recv data is %.*s\n", recv_size, recv_data);
    if (osMessageQueuePut(mid_MsgQueue, &app_msg, 0U, 0U) != 0) {
        free(recv_data);// 消息入队失败则释放内存
    }
    
    *resp_data = NULL;// 响应数据为控
    *resp_size = 0;// 响应数据大小为0
}

// 处理华为云下发的命令
static void deal_cmd_msg(cmd_t *cmd) {
    cJSON *obj_root = cJSON_Parse(cmd->payload);// 解析JSON命令数据
    if (NULL == obj_root) {
        printf("Failed to parse JSON!\n");
        return;
    }

    cJSON *obj_cmdname = cJSON_GetObjectItem(obj_root, "command_name");// 获取命令名称
    if (NULL == obj_cmdname) {
        cJSON_Delete(obj_root);
        return;
    }

    // 切换到远程控制模式
    currentMode = CLOUD_MODE;
    printf("\r\n");
    printf("已切换到远程控制模式\r\n");

    const char* cmd_name = cJSON_GetStringValue(obj_cmdname);// 获取命令名称的字符串
    cJSON *obj_paras = cJSON_GetObjectItem(obj_root, "paras");// 获取命令参数
    if (NULL == obj_paras) {
        cJSON_Delete(obj_root);
        return;
    }

    if (strcmp(cmd_name, "Petcare_Control_Fan") == 0) {
        cJSON *obj_para = cJSON_GetObjectItem(obj_paras, "Fan");
        if (NULL != obj_para) {
            const char* fan_cmd = cJSON_GetStringValue(obj_para);
            if (strcmp(fan_cmd, "ON") == 0) {
                FAN_ON();// 打开风扇
                g_app_cb.fan = 1;// 更新风扇状态
                printf("远程控制: 打开风扇\r\n");
            } else {
                FAN_OFF();
                g_app_cb.fan = 0;
                printf("远程控制: 关闭风扇\r\n");
            }
        }
    }
    else if (strcmp(cmd_name, "Petcare_Control_Feeding") == 0) {
        cJSON *obj_para = cJSON_GetObjectItem(obj_paras, "Feeding");
        if (NULL != obj_para) {
            const char* feed_cmd = cJSON_GetStringValue(obj_para);
            if (strcmp(feed_cmd, "ON") == 0 && motorState == 0) {
                Stepper_Rotate(180);
                motorState = 1;
                g_app_cb.feeding = 1;
                printf("远程控制: 开始喂食\r\n");
            } else if (strcmp(feed_cmd, "OFF") == 0 && motorState == 1) {
                Stepper_Rotate(-180);
                motorState = 0;
                g_app_cb.feeding = 0;
                printf("远程控制: 停止喂食\r\n");
            }
        }
    }
    else if (strcmp(cmd_name, "Petcare_Control_Watering") == 0) {
        cJSON *obj_para = cJSON_GetObjectItem(obj_paras, "Watering");
        if (NULL != obj_para) {
            const char* water_cmd = cJSON_GetStringValue(obj_para);
            if (strcmp(water_cmd, "ON") == 0) {
                Pump_Control(1);
                g_app_cb.watering = 1;
                printf("远程控制: 开始喂水\r\n");
            } else {
                Pump_Control(0);
                g_app_cb.watering = 0;
                printf("远程控制: 停止喂水\r\n");
            }
        }
    }

    cJSON_Delete(obj_root);// 释放JSON对象内存
}

// 上报数据到华为云
static void deal_report_msg(report_t *report) {
    oc_mqtt_profile_service_t service;// 服务配置结构体
    oc_mqtt_profile_kv_t temperature, humidity, water_level;// 属性
    oc_mqtt_profile_kv_t food_remainder, fan_status, feeding_status, watering_status;

    service.event_time = NULL;
    service.service_id = "Petcare";
    service.service_property = &temperature;
    service.nxt = NULL;

    // 设置温度属性
    temperature.key = "Temperature";
    temperature.value = &report->temp;
    temperature.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    temperature.nxt = &humidity;

    // 设置湿度属性
    humidity.key = "Humidity";
    humidity.value = &report->humi;
    humidity.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    humidity.nxt = &water_level;

    // 设置水位属性
    water_level.key = "WaterLevel";
    water_level.value = &report->water_level;
    water_level.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    water_level.nxt = &food_remainder;

    // 设置食物余量属性
    food_remainder.key = "FoodRemainder";
    food_remainder.value = &report->food_remainder;
    food_remainder.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    food_remainder.nxt = &fan_status;

    // 设置风扇状态
    fan_status.key = "FanStatus";
    fan_status.value = report->fan_status;
    fan_status.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    fan_status.nxt = &feeding_status;

    // 设置喂食状态
    feeding_status.key = "FeedingStatus";
    feeding_status.value = report->feeding_status;
    feeding_status.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    feeding_status.nxt = &watering_status;

    // 设置喂水状态
    watering_status.key = "WateringStatus";
    watering_status.value = report->watering_status;
    watering_status.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    watering_status.nxt = NULL;

    // 上报属性
    oc_mqtt_profile_propertyreport(USERNAME, &service);
}

// 语音控制处理函数
static void Voice_Control_Handler(u8 cmd_id) {
    switch(cmd_id) {
        case 1: // 打开风扇
            if(currentMode != CLOUD_MODE) {
                FAN_ON();
                g_app_cb.fan = 1;
                printf("语音控制: 打开风扇\r\n");
            }
            break;
        case 2: // 关闭风扇
            if(currentMode != CLOUD_MODE) {
                FAN_OFF();
                g_app_cb.fan = 0;
                printf("语音控制: 关闭风扇\r\n");
            }
            break;
        case 3: // 开始喂食
            if(currentMode != CLOUD_MODE && motorState == 0) {
                Stepper_Rotate(180);
                motorState = 1;
                g_app_cb.feeding = 1;
                printf("语音控制: 开始喂食\r\n");
            }
            break;
        case 4: // 停止喂食
            if(currentMode != CLOUD_MODE && motorState == 1) {
                Stepper_Rotate(-180);
                motorState = 0;
                g_app_cb.feeding = 0;
                printf("语音控制: 停止喂食\r\n");
            }
            break;
        case 5: // 开始喂水
            if(currentMode != CLOUD_MODE) {
                Pump_Control(1);
                g_app_cb.watering = 1;
                printf("语音控制: 开始喂水\r\n");
            }
            break;
        case 6: // 停止喂水
            if(currentMode != CLOUD_MODE) {
                Pump_Control(0);
                g_app_cb.watering = 0;
                printf("语音控制: 停止喂水\r\n");
            }
            break;
        case 7: // 切换到语音控制模式
            currentMode = VOICE_MODE;
            Reset_All_Actuators();
            printf("\r\n");
            printf("已切换到语音控制模式\r\n");
            break;
        case 8: // 切换到自动控制模式
            currentMode = AUTO_MODE;
            printf("\r\n");
            printf("已切换到自动控制模式\r\n");
            break;
        case 9: // 切换到云端控制模式
            currentMode = CLOUD_MODE;
            printf("\r\n");
            printf("已切换到远程控制模式\r\n");
            break;
        default:
            printf("\r\n");
            printf("未知语音指令ID: %d\r\n", cmd_id);
    }
}

// 串口接收任务
static void UART_Receive_Task(void *arg) {
    (void)arg;
    uint8_t rx_buf[UART_BUFF_SIZE] = {0};// 接收缓冲区
    uint32_t ret;// 函数返回值
    
    WifiIotUartAttribute uart_attr = {
        .baudRate = UART_BAUDRATE,// 波特率
        .dataBits = 8,// 数据位8位
        .stopBits = 1,// 停止位1位
        .parity = 0// 无校验
    };
    
    // 初始化串口
    ret = UartInit(UART_IDX, &uart_attr, NULL);
    if (ret != WIFI_IOT_SUCCESS) {
        printf("Failed to init uart! Err code = %d\n", ret);
        return;
    }
    
    printf("UART1 for voice control init successful!\r\n");
    
    // 循环接收串口数据
    while(1) {
        if(UartRead(UART_IDX, rx_buf, sizeof(rx_buf)) == sizeof(rx_buf)) {
            if(rx_buf[0] == 0xAA)// 检测帧头
            {
                u8 cmd_id = rx_buf[1];// 获取命令ID
                Voice_Control_Handler(cmd_id);// 处理语音控制命令
            }
        }
        LOS_Msleep(100);// 延时100ms
    }
}

// dht11+风扇任务
static void DHT11_Task(void) {
    u8 temperature = 0;
    u8 humidity = 0;
    u8 fan_state = 0;
    
    Fan_Init();
    DHT11_Init();
    printf("DHT11 Init Successful!!\r\n");
    
    while (1) {
        if(DHT11_Read_Data(&temperature, &humidity) == 0) {
            printf("环境温度 = %d℃, 湿度 = %d%%\r\n", temperature, humidity);
            
            if(currentMode == AUTO_MODE) {
                if(temperature > TEMP_THRESHOLD || humidity > HUMI_THRESHOLD) {
                    if(!fan_state) {
                        FAN_ON();
                        fan_state = 1;
                        g_app_cb.fan = 1;
                        printf("自动控制：开启风扇\r\n");
                    }
                } else {
                    if(fan_state) {
                        FAN_OFF();
                        fan_state = 0;
                        g_app_cb.fan = 0;
                        printf("自动控制：关闭风扇\r\n");
                    }
                }
            }
        }
        usleep(2000000);// 延时2秒
    }
}

// 水位传感器+水泵任务
static void WaterSensor_Task(void *arg) {
    (void)arg;
    float waterLevel = 0.0f;
    u8 waterStatus = 0;
    u8 pumpState = 0;
    
    if (WaterSensor_Init() != 0) {
        printf("Water sensor initialization failed!\r\n");
        return;
    }
    
    while (1) {
        waterLevel = WaterSensor_GetLevel();
        waterStatus = Water_Status();
        
        printf("水位 = %.2f cm\r\n", waterLevel);
        
        if(currentMode == AUTO_MODE) {
            switch (waterStatus) {
                case 0:
                case 1:
                    if (pumpState == 0) {
                        Pump_Control(1);
                        pumpState = 1;
                        g_app_cb.watering = 1;
                    }
                    break;
                case 2:
                case 3:
                    if (pumpState == 1) {
                        Pump_Control(0);
                        pumpState = 0;
                        g_app_cb.watering = 0;
                    }
                    break;
            }
        }
        
        LOS_Msleep(1000);// 延时1秒
    }
}

// hx711称重+步进电机任务
static void HX711_Task(void) {
    float weight = 0.0;
    
    HX711_Init();
    printf("HX711 Init Successful!!\n");
    
    Stepper_Init();
    printf("Stepper motor Init Successful!!\n");
    
    usleep(1000000);
    HX711_Tare(10);// 进行10次去皮操作
    printf("HX711 Tare Successful!!\n");
    
    while (1) {
        weight = HX711_Get_Weight(5);// 获取重量，进行5次采样
        printf("食物重量: %.2f g\n", weight);
        
        if(currentMode == AUTO_MODE) {
            if (weight < 5.0 && motorState == 0) {
                Stepper_Rotate(180);
                motorState = 1;
                g_app_cb.feeding = 1;
                printf("自动控制：开始喂食\n");
            } else if (weight >= 5.0 && motorState == 1) {
                Stepper_Rotate(-180);
                motorState = 0;
                g_app_cb.feeding = 0;
                printf("自动控制：停止喂食\n");
            }
        }
        
        usleep(500000);// 延时500ms
    }
}

// 云端通信任务
static void Cloud_Control_Task(void *arg) {
    (void)arg;
    app_msg_t *app_msg;// 应用消息指针
    
    // 初始化WiFi连接
    if(WifiConnect("Bearpi", "0987654321") != 0) {
        printf("WiFi connection failed!\n");
        return;
    }
    
    // 初始化华为云连接
    device_info_init(CLIENT_ID, USERNAME, PASSWORD);  // 这个函数不需要检查返回值
    
    // 这个函数需要检查返回值
    if(oc_mqtt_init() != 0) {
        printf("OC MQTT initialization failed!\n");
        return;
    }
    
    oc_set_cmd_rsp_cb(oc_cmd_rsp_cb);// 设置命令响应回调函数
    
    // 初始化消息队列
    mid_MsgQueue = osMessageQueueNew(16, sizeof(app_msg_t *), NULL);
    if (mid_MsgQueue == NULL) {
        printf("Failed to create Message Queue!\n");
        return;
    }
    
    printf("Cloud control task started!\n");
    
    // 华为云通信主循环
    while (1) {
        // 处理消息队列中的命令
        app_msg = NULL;
        if (osMessageQueueGet(mid_MsgQueue, (void **)&app_msg, NULL,0U) == 0) 
        {
            if (app_msg != NULL) 
            {
                switch (app_msg->msg_type) 
                {
                    case en_msg_cmd:
                    deal_cmd_msg(&app_msg->msg.cmd);// 处理命令消息
                    break;
                    case en_msg_report:
                    deal_report_msg(&app_msg->msg.report);// 处理上报消息
                    break;
                default:
                    break;
            }
            free(app_msg);// 释放消息内存
            }
        }
    
    // 每1秒上报一次数据
    static int counter = 0;
    if (++counter >= 1) {
        counter = 0;
        
        app_msg_t *report_msg = malloc(sizeof(app_msg_t));
        if (report_msg != NULL) {
            report_msg->msg_type = en_msg_report;// 设置消息类型为上报
            
            // 获取传感器数据
            u8 temp, humi;
            DHT11_Read_Data(&temp, &humi);
            float water_level = WaterSensor_GetLevel();
            float food_weight = HX711_Get_Weight(5);
            
            // 填充上报数据
            report_msg->msg.report.temp = (int)temp;
            report_msg->msg.report.humi = (int)humi;
            report_msg->msg.report.water_level = (int)water_level;
            report_msg->msg.report.food_remainder = (int)food_weight;
            
            // 设备状态
            report_msg->msg.report.fan_status = g_app_cb.fan ? "ON" : "OFF";
            report_msg->msg.report.feeding_status = g_app_cb.feeding ? "ON" : "OFF";
            report_msg->msg.report.watering_status = g_app_cb.watering ? "ON" : "OFF";
            
            if (osMessageQueuePut(mid_MsgQueue, &report_msg, 0U, 0U) != 0) {
                free(report_msg);// 消息入队失败则释放内存
            }
        }
    }
    
    LOS_Msleep(1000);// 延时1秒
}
}

// 主函数
static void EnvironmentExampleEntry(void) 
{
    
    osThreadAttr_t attr;// 线性属性结构体
    
    // 创建云端控制任务
    attr.name = "Cloud_Control_Task";          // 任务名称
    attr.attr_bits = 0U;                       // 属性位
    attr.cb_mem = NULL;                        // 回调函数内存
    attr.cb_size = 0U;                         // 回调函数大小
    attr.stack_mem = NULL;                     // 栈内存
    attr.stack_size = 4096;                    // 栈大小
    attr.priority = 26;                        // 优先级
    if (osThreadNew(Cloud_Control_Task, NULL, &attr) == NULL) 
    {
        printf("Failed to create Cloud control task!\r\n");
    }

    // 创建串口接收任务
    attr.name = "UART_Receive_Task";
    attr.stack_size = 2048;
    attr.priority = 25;
    if (osThreadNew(UART_Receive_Task, NULL, &attr) == NULL) 
    {
        printf("Failed to create UART receive task!\r\n");
    }

    // 创建DHT11任务
    attr.name = "DHT11_Task";
    attr.stack_size = 2048;
    attr.priority = 24;
    if (osThreadNew((osThreadFunc_t)DHT11_Task, NULL, &attr) == NULL) 
    {
        printf("Failed to create DHT11_Task!\n");
    }

    // 创建水位传感器任务
    attr.name = "WaterSensorTask";
    attr.stack_size = 2048;
    attr.priority = 23;
    if (osThreadNew(WaterSensor_Task, NULL, &attr) == NULL) 
    {
        printf("Failed to create WaterSensor task!\r\n");
    }

    // 创建称重传感器任务
    attr.name = "HX711_Task";
    attr.stack_size = 2048;
    attr.priority = 22;
    if (osThreadNew((osThreadFunc_t)HX711_Task, NULL, &attr) == NULL) 
    {
        printf("Falied to create HX711_Task!\n");
    }
}

APP_FEATURE_INIT(EnvironmentExampleEntry);
