/*
 * Copyright (c) 2020 Nanjing Xiaoxiongpai Intelligent Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include <time.h>
#include <fcntl.h>

#include "wifi_connect.h"
#include <queue.h>
#include <oc_mqtt_al.h>
#include <oc_mqtt_profile.h>
#include "E53_IA1.h"
#include <dtls_al.h>
#include <mqtt_al.h>
#include <cJSON.h>

#define CONFIG_WIFI_SSID          "test"                            //修改为自己的WiFi 热点账号

#define CONFIG_WIFI_PWD           "0123456789"                        //修改为自己的WiFi 热点密码

// #define CONFIG_APP_SERVERIP       "121.36.42.100"                       //基础版平台对接地址

#define CONFIG_APP_SERVERIP       "69000eae20.st1.iotda-device.cn-south-1.myhuaweicloud.com"                       //标准版平台对接地址

#define CONFIG_APP_SERVERPORT     "1883"

#define CONFIG_APP_DEVICEID       "6864f4e061850a6b570263c5_202507021702"       //替换为注册设备后生成的deviceid

#define CONFIG_APP_DEVICEPWD      "123456789Lw"                                   //替换为注册设备后生成的密钥

#define CONFIG_APP_LIFETIME       60     ///< seconds

#define CONFIG_QUEUE_TIMEOUT      (5*1000)

#define MSGQUEUE_OBJECTS 16 // number of Message Queue Objects

osMessageQueueId_t mid_MsgQueue; // message queue id
typedef enum
{
    en_msg_cmd = 0,
    en_msg_report,
    en_msg_conn,
    en_msg_disconn,
}en_msg_type_t;

typedef struct
{
    char *request_id;
    char *payload;
} cmd_t;

typedef struct
{
    int lum;
    int temp;
    int hum;
    int acce_x;  // 加速度数据
    int acce_y;
    int acce_z;
    int rate;    // 心率数据
} report_t;

typedef struct
{
    en_msg_type_t msg_type;
    union
    {
        cmd_t cmd;
        report_t report;
    } msg;
} app_msg_t;

typedef struct
{
    queue_t                     *app_msg;
    int                          connected;
    int                          led;
    int                          motor;
}app_cb_t;
static app_cb_t  g_app_cb;

// 新增全局变量
static int X = 0, Y = 0, Z = 0;  // 初始加速度值
static int Cover_Status = 0;     // 睡觉状态

static void deal_report_msg(report_t *report)
{
    oc_mqtt_profile_service_t    service;
    oc_mqtt_profile_kv_t         temperature;
    oc_mqtt_profile_kv_t         humidity;
    oc_mqtt_profile_kv_t         luminance;
    oc_mqtt_profile_kv_t         led;
    oc_mqtt_profile_kv_t         motor;
    oc_mqtt_profile_kv_t         accel_x;
    oc_mqtt_profile_kv_t         accel_y;
    oc_mqtt_profile_kv_t         accel_z;
    oc_mqtt_profile_kv_t         cover_status;
    oc_mqtt_profile_kv_t         heart_rate;  // 新率变量
    int ret;

    if(g_app_cb.connected != 1){
        printf("MQTT not connected, data upload failed!\r\n");
        return;
    }

    service.event_time = NULL;
    service.service_id = "Agriculture";
    service.service_property = &temperature;
    service.nxt = NULL;

    temperature.key = "Temperature";
    temperature.value = &report->temp;
    temperature.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    temperature.nxt = &humidity;

    humidity.key = "Humidity";
    humidity.value = &report->hum;
    humidity.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    humidity.nxt = &luminance;

    luminance.key = "Luminance";
    luminance.value = &report->lum;
    luminance.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    luminance.nxt = &led;

    led.key = "LightStatus";
    led.value = g_app_cb.led?"ON":"OFF";
    led.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    led.nxt = &motor;

    motor.key = "MotorStatus";
    motor.value = g_app_cb.motor?"ON":"OFF";
    motor.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    motor.nxt = &accel_x;

    accel_x.key = "Accel_x";
    accel_x.value = &report->acce_x;
    accel_x.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    accel_x.nxt = &accel_y;

    accel_y.key = "Accel_y";
    accel_y.value = &report->acce_y;
    accel_y.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    accel_y.nxt = &accel_z;

    accel_z.key = "Accel_z";
    accel_z.value = &report->acce_z;
    accel_z.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    accel_z.nxt = &heart_rate;

    heart_rate.key = "Rate";
    heart_rate.value = &report->rate;
    heart_rate.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    heart_rate.nxt = &cover_status;

    cover_status.key = "Cover_Status";
    cover_status.value = Cover_Status ? "getup" : "sleep";
    cover_status.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    cover_status.nxt = NULL;

    // 添加上传前的提示
    printf("Uploading baby monitoring data to cloud platform...\r\n");
    printf("Baby Status: %s | Temp=%.1f°C | Hum=%d%% | Heart Rate=%d bpm | Motion: X=%d,Y=%d,Z=%d\r\n", 
           Cover_Status ? "AWAKE" : "SLEEPING", 
           (float)report->temp, report->hum, report->rate,
           report->acce_x, report->acce_y, report->acce_z);
    
    ret = oc_mqtt_profile_propertyreport(NULL,&service);
    
    // 添加上传结果的反馈
    if (ret == 0) {
        printf("✓ Baby monitoring data upload SUCCESS!\r\n");
    } else {
        printf("✗ Data upload FAILED! Error code: %d\r\n", ret);
    }
    printf("========================================\r\n");
    
    return;
}

//use this function to push all the message to the buffer
static int msg_rcv_callback(oc_mqtt_profile_msgrcv_t *msg)
{
    int    ret = 0;
    char  *buf;
    int    buf_len;
    app_msg_t *app_msg;

    if((NULL == msg)|| (msg->request_id == NULL) || (msg->type != EN_OC_MQTT_PROFILE_MSG_TYPE_DOWN_COMMANDS)){
        return ret;
    }

    buf_len = sizeof(app_msg_t) + strlen(msg->request_id) + 1 + msg->msg_len + 1;
    buf = malloc(buf_len);
    if(NULL == buf){
        return ret;
    }
    app_msg = (app_msg_t *)buf;
    buf += sizeof(app_msg_t);

    app_msg->msg_type = en_msg_cmd;
    app_msg->msg.cmd.request_id = buf;
    buf_len = strlen(msg->request_id);
    buf += buf_len + 1;
    memcpy(app_msg->msg.cmd.request_id, msg->request_id, buf_len);
    app_msg->msg.cmd.request_id[buf_len] = '\0';

    buf_len = msg->msg_len;
    app_msg->msg.cmd.payload = buf;
    memcpy(app_msg->msg.cmd.payload, msg->msg, buf_len);
    app_msg->msg.cmd.payload[buf_len] = '\0';

    ret = queue_push(g_app_cb.app_msg,app_msg,10);
    if(ret != 0){
        free(app_msg);
    }

    return ret;
}

///< COMMAND DEAL
#include <cJSON.h>
static void deal_cmd_msg(cmd_t *cmd)
{
    cJSON *obj_root;
    cJSON *obj_cmdname;
    cJSON *obj_paras;
    cJSON *obj_para;

    int cmdret = 1;
    oc_mqtt_profile_cmdresp_t cmdresp;
    obj_root = cJSON_Parse(cmd->payload);
    if (NULL == obj_root)
    {
        goto EXIT_JSONPARSE;
    }

    obj_cmdname = cJSON_GetObjectItem(obj_root, "command_name");
    if (NULL == obj_cmdname)
    {
        goto EXIT_CMDOBJ;
    }
    if (0 == strcmp(cJSON_GetStringValue(obj_cmdname), "Agriculture_Control_light"))
    {
        obj_paras = cJSON_GetObjectItem(obj_root, "paras");
        if (NULL == obj_paras)
        {
            goto EXIT_OBJPARAS;
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "Light");
        if (NULL == obj_para)
        {
            goto EXIT_OBJPARA;
        }
        ///< operate the LED here
        if (0 == strcmp(cJSON_GetStringValue(obj_para), "ON"))
        {
            g_app_cb.led = 1;
            Light_StatusSet(ON);
            printf("Light On!\r\n");
        }
        else
        {
            g_app_cb.led = 0;
            Light_StatusSet(OFF);
            printf("Light Off!\r\n");
        }
        cmdret = 0;
    }
    else if (0 == strcmp(cJSON_GetStringValue(obj_cmdname), "Agriculture_Control_Motor"))
    {
        obj_paras = cJSON_GetObjectItem(obj_root, "Paras");
        if (NULL == obj_paras)
        {
            goto EXIT_OBJPARAS;
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "Motor");
        if (NULL == obj_para)
        {
            goto EXIT_OBJPARA;
        }
        ///< operate the Motor here
        if (0 == strcmp(cJSON_GetStringValue(obj_para), "ON"))
        {
            g_app_cb.motor = 1;
            Motor_StatusSet(ON);
            printf("Motor On!\r\n");
        }
        else
        {
            g_app_cb.motor = 0;
            Motor_StatusSet(OFF);
            printf("Motor Off!\r\n");
        }
        cmdret = 0;
    }

EXIT_OBJPARA:
EXIT_OBJPARAS:
EXIT_CMDOBJ:
    cJSON_Delete(obj_root);
EXIT_JSONPARSE:
    ///< do the response
    cmdresp.paras = NULL;
    cmdresp.request_id = cmd->request_id;
    cmdresp.ret_code = cmdret;
    cmdresp.ret_name = NULL;
    (void)oc_mqtt_profile_cmdresp(NULL, &cmdresp);
    return;
}


static int task_main_entry(void)
{
    app_msg_t *app_msg;
    uint32_t ret ;

    printf("Starting WiFi connection...\r\n");
    WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    printf("WiFi connection completed\r\n");

    dtls_al_init();
    mqtt_al_init();
    oc_mqtt_init();
    
    g_app_cb.app_msg = queue_create("queue_rcvmsg",10,1);
    if(NULL ==  g_app_cb.app_msg){
        printf("Create receive msg queue failed");
        
    }
    oc_mqtt_profile_connect_t  connect_para;
    (void) memset( &connect_para, 0, sizeof(connect_para));

    connect_para.boostrap =      0;
    connect_para.device_id =     CONFIG_APP_DEVICEID;
    connect_para.device_passwd = CONFIG_APP_DEVICEPWD;
    connect_para.server_addr =   CONFIG_APP_SERVERIP;
    connect_para.server_port =   CONFIG_APP_SERVERPORT;
    connect_para.life_time =     CONFIG_APP_LIFETIME;
    connect_para.rcvfunc =       msg_rcv_callback;
    connect_para.security.type = EN_DTLS_AL_SECURITY_TYPE_NONE;
    ret = oc_mqtt_profile_connect(&connect_para);
    if((ret == (int)en_oc_mqtt_err_ok)){
        g_app_cb.connected = 1;
        printf("oc_mqtt_profile_connect succed!\r\n");
    }
    else
    {
        printf("oc_mqtt_profile_connect faild!\r\n");
    }
    
    while (1)
    {
        app_msg = NULL;
        (void)queue_pop(g_app_cb.app_msg,(void **)&app_msg,0xFFFFFFFF);
        if(NULL != app_msg){
            switch(app_msg->msg_type){
                case en_msg_cmd:
                    deal_cmd_msg(&app_msg->msg.cmd);
                    break;
                case en_msg_report:
                    deal_report_msg(&app_msg->msg.report);
                    break;
                default:
                    break;
            }
            free(app_msg);
        }
    }
    return 0;
}

// 从JSON文件读取心率数据的函数
static int read_heart_rate_from_json(void)
{
    int heart_rate = 75; // 默认心率值
    int fd;
    char buffer[512];
    int bytes_read;
    cJSON *json = NULL;
    cJSON *rate_item = NULL;
    
    // 打开JSON文件
    fd = open("/data/heart_rate.json", O_RDONLY);
    if (fd < 0) {
        printf("Warning: Cannot open heart_rate.json, using default value: %d bpm\r\n", heart_rate);
        return heart_rate;
    }
    
    // 读取文件内容
    bytes_read = read(fd, buffer, sizeof(buffer) - 1);
    close(fd);
    
    if (bytes_read <= 0) {
        printf("Warning: Cannot read heart_rate.json, using default value: %d bpm\r\n", heart_rate);
        return heart_rate;
    }
    
    buffer[bytes_read] = '\0'; // 确保字符串结束
    
    // 解析JSON
    json = cJSON_Parse(buffer);
    if (json == NULL) {
        printf("Warning: Invalid JSON format in heart_rate.json, using default value: %d bpm\r\n", heart_rate);
        return heart_rate;
    }
    
    // 获取心率值
    rate_item = cJSON_GetObjectItem(json, "heart_rate");
    if (cJSON_IsNumber(rate_item)) {
        heart_rate = rate_item->valueint;
        printf("Heart rate loaded from JSON: %d bpm\r\n", heart_rate);
    } else {
        printf("Warning: heart_rate field not found in JSON, using default value: %d bpm\r\n", heart_rate);
    }
    
    cJSON_Delete(json);
    return heart_rate;
}

// 修改传感器读取任务
static int task_sensor_entry(void)
{
    app_msg_t *app_msg;
    static int motion_counter = 0;      // 运动计数器
    static int sleep_counter = 0;       // 静止计数器
    static int last_accel_x = 0, last_accel_y = 0, last_accel_z = 0;
    int motion_threshold = 50;          // 运动阈值（可调整）
    int motion_detect_count = 3;        // 连续检测到运动的次数
    int sleep_detect_count = 10;        // 连续检测到静止的次数
    
    E53_IA1_Init();
    
    while (1)
    {
        E53_IA1_Read_Data();
        
        // 从JSON文件读取心率数据（替换原来的随机生成）
        int heart_rate = read_heart_rate_from_json();
        
        printf("\r\n******************************Temperature      is  %.2f\r\n", E53_IA1_Data.Temperature);
        printf("\r\n******************************Humidity         is  %.2f\r\n", E53_IA1_Data.Humidity);
        printf("\r\n******************************Luminance        is  %.2f\r\n", E53_IA1_Data.Lux);
        printf("\r\n******************************Heart Rate       is  %d bpm\r\n", heart_rate);
        printf("\r\n******************************Accel[0]         is  %d\r\n", (int)E53_IA1_Data.Accel[0]);
        printf("\r\n******************************Accel[1]         is  %d\r\n", (int)E53_IA1_Data.Accel[1]);
        printf("\r\n******************************Accel[2]         is  %d\r\n", (int)E53_IA1_Data.Accel[2]);
        
        // 新生儿运动检测逻辑
        if(last_accel_x == 0 && last_accel_y == 0 && last_accel_z == 0) {
            // 初始化基准值
            last_accel_x = (int)E53_IA1_Data.Accel[0];
            last_accel_y = (int)E53_IA1_Data.Accel[1];
            last_accel_z = (int)E53_IA1_Data.Accel[2];
        } else {
            // 计算加速度变化量
            int delta_x = abs((int)E53_IA1_Data.Accel[0] - last_accel_x);
            int delta_y = abs((int)E53_IA1_Data.Accel[1] - last_accel_y);
            int delta_z = abs((int)E53_IA1_Data.Accel[2] - last_accel_z);
            
            // 检测是否有明显运动
            if(delta_x > motion_threshold || delta_y > motion_threshold || delta_z > motion_threshold) {
                motion_counter++;
                sleep_counter = 0;  // 重置睡眠计数器
                printf("Motion detected! Delta: X=%d, Y=%d, Z=%d\r\n", delta_x, delta_y, delta_z);
                
                if(motion_counter >= motion_detect_count) {
                    Cover_Status = 1;  // 新生儿起床/活跃状态
                    Cover_LED_StatusSet(ON);    // LED亮表示活跃
                    printf("Baby Status: AWAKE/ACTIVE - LED ON\r\n");
                }
            } else {
                sleep_counter++;
                motion_counter = 0;  // 重置运动计数器
                
                if(sleep_counter >= sleep_detect_count) {
                    Cover_Status = 0;  // 新生儿睡觉/静止状态
                    Cover_LED_StatusSet(OFF);   // LED灭表示睡眠
                    printf("Baby Status: SLEEPING/QUIET - LED OFF\r\n");
                }
            }
            
            // 更新基准值（使用滑动平均）
            last_accel_x = (last_accel_x * 3 + (int)E53_IA1_Data.Accel[0]) / 4;
            last_accel_y = (last_accel_y * 3 + (int)E53_IA1_Data.Accel[1]) / 4;
            last_accel_z = (last_accel_z * 3 + (int)E53_IA1_Data.Accel[2]) / 4;
        }

        app_msg = malloc(sizeof(app_msg_t));
        if (NULL != app_msg) {
            app_msg->msg_type = en_msg_report;
            app_msg->msg.report.temp = (int)E53_IA1_Data.Temperature;
            app_msg->msg.report.hum = (int)E53_IA1_Data.Humidity;
            app_msg->msg.report.lum = (int)E53_IA1_Data.Lux;
            app_msg->msg.report.rate = heart_rate;  // 使用从JSON读取的心率数据
            app_msg->msg.report.acce_x = (int)E53_IA1_Data.Accel[0];
            app_msg->msg.report.acce_y = (int)E53_IA1_Data.Accel[1];
            app_msg->msg.report.acce_z = (int)E53_IA1_Data.Accel[2];

            if(0 != queue_push(g_app_cb.app_msg,app_msg,CONFIG_QUEUE_TIMEOUT)){
                free(app_msg);
            }
        }
        sleep(2);  // 缩短检测间隔以提高响应性
    }
    return 0;
}

static void OC_Demo(void)
{

    osThreadAttr_t attr;

    attr.name = "task_main_entry";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 10240;
    attr.priority = 24;

    if (osThreadNew((osThreadFunc_t)task_main_entry, NULL, &attr) == NULL)
    {
        printf("Falied to create task_main_entry!\n");
    }
    attr.stack_size = 2048;
    attr.priority = 25;
    attr.name = "task_sensor_entry";
    if (osThreadNew((osThreadFunc_t)task_sensor_entry, NULL, &attr) == NULL)
    {
        printf("Falied to create task_sensor_entry!\n");
    }
}

APP_FEATURE_INIT(OC_Demo);