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
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "cmsis_os2.h"
#include "iot_errno.h"
#include "iot_i2c.h"
#include "iot_uart.h"
#include "nfc.h"
#include "ohos_init.h"

#include <dtls_al.h>
#include <mqtt_al.h>
#include <oc_mqtt_al.h>
#include <oc_mqtt_profile.h>
#include "iot_gpio.h"
#include "iot_gpio_ex.h"
#include "E53_ST1.h"
#include "wifi_connect.h"
#include "GXHT30.h"

#define CONFIG_WIFI_SSID "sheiyi" // 修改为自己的WiFi 热点账号

#define CONFIG_WIFI_PWD "123456789" // 修改为自己的WiFi 热点密码

//#define CONFIG_APP_SERVERIP "117.78.5.125"//标准版
#define CONFIG_APP_SERVERIP "121.36.42.100"//基础版

#define CONFIG_APP_SERVERPORT "1883"

#define CONFIG_APP_DEVICEID "64a4e40f5c51f150f4d387a2_vueCDCD" // 替换为注册设备后生成的deviceid

#define CONFIG_APP_DEVICEPWD "123456789" // 替换为注册设备后生成的密钥

#define CONFIG_APP_LIFETIME 60 //  seconds

#define CONFIG_QUEUE_TIMEOUT (5 * 1000)
//I2C
#define WIFI_IOT_IO_FUNC_GPIO_0_I2C1_SDA 6
#define WIFI_IOT_IO_FUNC_GPIO_1_I2C1_SCL 6
#define WIFI_IOT_I2C_IDX 1
#define WIFI_IOT_I2C_BAUDRATE 400000

#define MSGQUEUE_COUNT 16
#define MSGQUEUE_SIZE 10
#define CLOUD_TASK_STACK_SIZE (1024 * 10)
#define CLOUD_TASK_PRIO 24
#define SENSOR_TASK_STACK_SIZE (1024 * 4)
#define SENSOR_TASK_PRIO 25
#define TASK_DELAY 3
#define UART_BUFF_SIZE 100

uint8_t uart_buff[UART_BUFF_SIZE] = { 0 };
uint8_t *uart_buff_ptr = uart_buff;

typedef enum {
    en_msg_cmd = 0,
    en_msg_report,
} en_msg_type_t;

typedef struct {
    char *request_id;
    char *payload;
} cmd_t;

typedef struct {
    char Longitude[10];
    char Latitude[9];
    char Humi[6];
    char Temp[6];
} report_t;

typedef struct {
    en_msg_type_t msg_type;
    union {
        cmd_t cmd;
        report_t report;
    } msg;
} app_msg_t;

typedef struct {
    osMessageQueueId_t app_msg;
    int connected;
    int beep;
    int isReturn;
    char *productId;
} app_cb_t;
//唯一是全局的一个东西
static app_cb_t g_app_cb;

static void deal_report_msg(report_t *report)
{
    oc_mqtt_profile_service_t service;
    oc_mqtt_profile_kv_t Longitude_value;
    oc_mqtt_profile_kv_t Latitude_value;
    oc_mqtt_profile_kv_t beep;
    oc_mqtt_profile_kv_t Humi;
    oc_mqtt_profile_kv_t Temp;
    oc_mqtt_profile_kv_t product;

    if (g_app_cb.connected != 1) {
        return;
    }
    //设置服务的入口
    service.event_time = NULL;
    service.service_id = "Track";
    service.service_property = &Longitude_value;
    service.nxt = NULL;
    //填写第一个数据，并指向下一个数据
    Longitude_value.key = "Longitude";
    Longitude_value.value = &report->Longitude;
    Longitude_value.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    Longitude_value.nxt = &Latitude_value;
    //同上，填写第二个数据
    Latitude_value.key = "Latitude";
    Latitude_value.value = &report->Latitude;
    Latitude_value.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    Latitude_value.nxt = &beep;

    beep.key = "BeepStatus";
    beep.value = g_app_cb.beep ? "ON" : "OFF";
    beep.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    beep.nxt = &Humi;

    Humi.key = "Humidity";
    Humi.value = &report->Humi;
    Humi.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    Humi.nxt = &Temp;

    Temp.key = "Temperature";
    Temp.value = &report->Temp;
    Temp.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    Temp.nxt = &product;

    product.key = "productID";
    product.value = g_app_cb.productId;
    product.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    product.nxt = NULL;

    int ret = oc_mqtt_profile_propertyreport(NULL, &service);
    if (ret == 0)
    {
       printf("successfully report\r\n");
    }
    return;
}

// use this function to push all the message to the buffer
static int msg_rcv_callback(oc_mqtt_profile_msgrcv_t *msg)
{
    int ret = 0;
    char *buf;
    int buf_len;
    app_msg_t *app_msg;

    if ((msg == NULL) || (msg->request_id == NULL) || (msg->type != EN_OC_MQTT_PROFILE_MSG_TYPE_DOWN_COMMANDS)) {
        return ret;
    }

    buf_len = sizeof(app_msg_t) + strlen(msg->request_id) + 1 + msg->msg_len + 1;
    buf = malloc(buf_len);
    if (buf == NULL) {
        return ret;
    }
    app_msg = (app_msg_t *)buf;
    buf += sizeof(app_msg_t);

    app_msg->msg_type = en_msg_cmd;
    app_msg->msg.cmd.request_id = buf;
    buf_len = strlen(msg->request_id);
    buf += buf_len + 1;
    memcpy_s(app_msg->msg.cmd.request_id, buf_len, msg->request_id, buf_len);
    app_msg->msg.cmd.request_id[buf_len] = '\0';

    buf_len = msg->msg_len;
    app_msg->msg.cmd.payload = buf;
    memcpy_s(app_msg->msg.cmd.payload, buf_len, msg->msg, buf_len);
    app_msg->msg.cmd.payload[buf_len] = '\0';

    ret = osMessageQueuePut(g_app_cb.app_msg, &app_msg, NULL, CONFIG_QUEUE_TIMEOUT);
    if (ret != 0) {
        free(app_msg);
    }

    return ret;
}

static void oc_cmdresp(cmd_t *cmd, int cmdret)
{
    oc_mqtt_profile_cmdresp_t cmdresp;
    ///< do the response
    cmdresp.paras = NULL;
    cmdresp.request_id = cmd->request_id;
    cmdresp.ret_code = cmdret;
    cmdresp.ret_name = NULL;
    (void)oc_mqtt_profile_cmdresp(NULL, &cmdresp);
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

    obj_root = cJSON_Parse(cmd->payload);
    if (obj_root == NULL) {
        oc_cmdresp(cmd, cmdret);
    }

    obj_cmdname = cJSON_GetObjectItem(obj_root, "command_name");
    if (obj_cmdname == NULL) {
        cJSON_Delete(obj_root);
    }
    //判断是否要报警
    if (strcmp(cJSON_GetStringValue(obj_cmdname), "Track_Control_Beep") == 0) {
        obj_paras = cJSON_GetObjectItem(obj_root, "paras");
        if (obj_paras == NULL) {
            cJSON_Delete(obj_root);
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "Beep"); 
        if (obj_para == NULL) {
            cJSON_Delete(obj_root);
        }
        ///< operate the Beep here
        if (strcmp(cJSON_GetStringValue(obj_para), "ON") == 0) {
            g_app_cb.beep = 1;
            BeepStatusSet(ON);
            printf("Beep On!\r\n");
        } else {
            g_app_cb.beep = 0;
            BeepStatusSet(OFF);
            printf("Beep Off!\r\n");
        }
        cmdret = 0;
        oc_cmdresp(cmd, cmdret);
    }
    //判断是否要退货
    if (strcmp(cJSON_GetStringValue(obj_cmdname), "Return_Package") == 0) {
        obj_paras = cJSON_GetObjectItem(obj_root, "paras");
        if (obj_paras == NULL) {
            cJSON_Delete(obj_root);
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "return"); 
        if (obj_para == NULL) {
            cJSON_Delete(obj_root);
        }
        ///< operate the Beep here
        if (strcmp(cJSON_GetStringValue(obj_para), "True") == 0) {
            printf("Return Package!\r\n");
            g_app_cb.isReturn = 1;
        } else {
            printf("Cancel return Package!\r\n");
            g_app_cb.isReturn = 0;
        }
        cmdret = 0;
        oc_cmdresp(cmd, cmdret);
    }
    return;
}
static int CloudMainTaskEntry(void)
{
    app_msg_t *app_msg;
    uint32_t ret;

    WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    dtls_al_init();
    mqtt_al_init();
    oc_mqtt_init();

    g_app_cb.app_msg = osMessageQueueNew(MSGQUEUE_COUNT, MSGQUEUE_SIZE, NULL);
    if (g_app_cb.app_msg == NULL) {
        printf("Create receive msg queue failed");
    }
    oc_mqtt_profile_connect_t connect_para;
    (void)memset_s(&connect_para, sizeof(connect_para), 0, sizeof(connect_para));

    connect_para.boostrap = 0;
    connect_para.device_id = CONFIG_APP_DEVICEID;
    connect_para.device_passwd = CONFIG_APP_DEVICEPWD;
    connect_para.server_addr = CONFIG_APP_SERVERIP;
    connect_para.server_port = CONFIG_APP_SERVERPORT;
    connect_para.life_time = CONFIG_APP_LIFETIME;
    connect_para.rcvfunc = msg_rcv_callback;
    connect_para.security.type = EN_DTLS_AL_SECURITY_TYPE_NONE;
    ret = oc_mqtt_profile_connect(&connect_para);
    if ((ret == (int)en_oc_mqtt_err_ok)) {
        g_app_cb.connected = 1;
        printf("oc_mqtt_profile_connect succed!\r\n");
    } else {
        printf("oc_mqtt_profile_connect faild!\r\n");
    }
    while (1) {
        app_msg = NULL;
        (void)osMessageQueueGet(g_app_cb.app_msg, (void **)&app_msg, NULL, 0xFFFFFFFF);
        if (app_msg != NULL) {
            switch (app_msg->msg_type) {
                case en_msg_cmd:
                    deal_cmd_msg(&app_msg->msg.cmd);
                    //printf("successfully get cmd \r\n");
                    break;
                case en_msg_report:
                    deal_report_msg(&app_msg->msg.report);
                    //printf("successfully get report \r\n");
                    break;
                default:
                    break;
            }
            free(app_msg);
        }
    }
    return 0;
}
static int SensorTaskEntry(void)
{
    E53ST1Data data;
    app_msg_t *app_msg;

    //进行GPS模块的初始化
    //E53ST1Init();
    //进行温湿度传感器的初始化
    GXHT_IIC_INIT();
    int ret = GXHT_INIT();
    if (ret != 0) {
        printf("Init GXHT30 failed!\r\n");
        //return 0;
    }
    //进入传感器探测循环，读取数据
    while (1) {
        //GPS读数，处理数据
        E53ST1ReadData(&data);
        printf("\r\n******************************Longitude Value is  %.5f\r\n", data.Longitude);
        printf("\r\n******************************Latitude Value is  %.5f\r\n", data.Latitude);
        //温湿度传感器读数
        GXHT_Read_Data();
        printf("Temp = %.2f, humi = %.2f\r\n",GXHT30_Info.tempreture,GXHT30_Info.humidity);
        //判断是都需要报警
        if(GXHT30_Info.tempreture>40 || g_app_cb.beep == 1){
            BeepStatusSet(ON);
            g_app_cb.beep = 1;//更新状态，报警之后只能手动关闭
        }else{
            BeepStatusSet(OFF);
            g_app_cb.beep = 0;//更新状态
        }   
        
        //创建消息队列
        app_msg = malloc(sizeof(app_msg_t));
        // data.Longitude = 118.92983-0.005;
        // data.Latitude = 32.10914+0.0023;
        if ((app_msg != NULL) & (data.Longitude != 0) & (data.Latitude != 0)) {//只有全不为0的时候才上报
            app_msg->msg_type = en_msg_report;
            //printf("successfully get in getting report! \r\n");
            sprintf_s(app_msg->msg.report.Longitude, sizeof(app_msg->msg.report.Longitude), "%.5f\0", data.Longitude+0.005);
            sprintf_s(app_msg->msg.report.Latitude, sizeof(app_msg->msg.report.Latitude), "%.5f\0", data.Latitude-0.0023);
            sprintf_s(app_msg->msg.report.Humi, sizeof(app_msg->msg.report.Humi), "%.2f\0", GXHT30_Info.humidity);
            sprintf_s(app_msg->msg.report.Temp, sizeof(app_msg->msg.report.Temp), "%.2f\0", GXHT30_Info.tempreture);
            if (osMessageQueuePut(g_app_cb.app_msg, &app_msg, 0U, CONFIG_QUEUE_TIMEOUT) != 0) {
                free(app_msg);
            }
        }

        //探测间隔
        sleep(TASK_DELAY);
    }
    return 0;
}
static int LED_Blink_Task(void){
    
    while (1) {
        if (!g_app_cb.isReturn)//正常运输，不退货
        {
            IoTGpioSetOutputVal(14, 1);
            sleep(1);
            IoTGpioSetOutputVal(14, 0);
            sleep(1);
        }else{//常亮表示要退货
            IoTGpioSetOutputVal(14, 0);
            sleep(1);
        }
    }
}
static void InfoLEDFlash(void){
    int i=10;
    while (i-->0)
    {
        // set GPIO_2 output high levels to turn on LED
        IoTGpioSetOutputVal(14, 1);

        // delay 1s
        usleep(100000);

        // set GPIO_2 output low levels to turn off LED
        IoTGpioSetOutputVal(14, 0);

        // delay 1s
        usleep(100000);
    }
}
static void NFC_I2C_INIT(void){
    // init gpio of LED
    IoTGpioInit(14);
    IoTGpioSetFunc(14,4);
    // set GPIO_2 is output mode
    IoTGpioSetDir(14, IOT_GPIO_DIR_OUT);
    //闪烁提示灯
    InfoLEDFlash();
    //初始化I2C
    // GPIO_0 multiplexed to I2C1_SDA
    IoTGpioInit(0);
    IoTGpioSetFunc(0, WIFI_IOT_IO_FUNC_GPIO_0_I2C1_SDA);
    // GPIO_1 multiplexed to I2C1_SCL
    IoTGpioInit(1);
    IoTGpioSetFunc(1, WIFI_IOT_IO_FUNC_GPIO_1_I2C1_SCL);
    // baudrate: 400kbps
    IoTI2cInit(WIFI_IOT_I2C_IDX, WIFI_IOT_I2C_BAUDRATE);
    printf("I2C Test Start\n");
}
static void NFC_confirm_message(void){
    uint8_t ret;
    uint8_t memory_buf[16*15];
    int flag=1;
    while (flag==1)
    {
        NT3H1101_Read_Userpages(15, memory_buf);
        printf("Read Data: %s \r\n",memory_buf);
        if (strstr(memory_buf,"123456"))
        {
            flag=0;
            NT3HEraseAllTag();
        }
        sleep(2);
        
    }
    InfoLEDFlash();
}
static void UART2INIT(void)
{
    //初始化GPS和串口1
    E53ST1Init();
    //初始化串口2
    uint8_t ret;
    IotUartAttribute uart_attr = {

        // baud_rate: 9600
        .baudRate = 9600,

        // data_bits: 8bits
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };

    // Initialize uart driver
    ret = IoTUartInit(2, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Failed to init uart2! Err code = %d\n", ret);
        //return;
    }

    while (1) {
        // receive data through uart2
        IoTUartRead(2, uart_buff_ptr, UART_BUFF_SIZE);
        printf("Uart2 read data:%s\n", uart_buff_ptr);
        if(uart_buff[2]){//only if received data : break
            g_app_cb.productId = uart_buff_ptr;
            break;
        }
        usleep(1000000/2);
    }
    InfoLEDFlash();
    
}
static void IotMainTaskEntry(void)
{
    //设置一些基本参数
    g_app_cb.beep = 0;
    g_app_cb.isReturn = 0;
    g_app_cb.productId = "tanoshi";///////////////////////////////////////////////////////////
    //上电先进行检验
    NFC_I2C_INIT();
    //确认到NFC数据后才继续
    NFC_confirm_message();
    //检测到商品信息才继续
    UART2INIT();
    //进入主函数，创建线程
    osThreadAttr_t attr;

    attr.name = "CloudMainTaskEntry";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CLOUD_TASK_STACK_SIZE;
    attr.priority = CLOUD_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)CloudMainTaskEntry, NULL, &attr) == NULL) {
        printf("Failed to create CloudMainTaskEntry!\n");
    }
    attr.stack_size = SENSOR_TASK_STACK_SIZE;
    attr.priority = SENSOR_TASK_PRIO;
    attr.name = "SensorTaskEntry";
    if (osThreadNew((osThreadFunc_t)SensorTaskEntry, NULL, &attr) == NULL) {
        printf("Failed to create SensorTaskEntry!\n");
    }
    attr.priority = SENSOR_TASK_PRIO-2;
    attr.name = "LED_Blink_Task";
    if (osThreadNew((osThreadFunc_t)LED_Blink_Task, NULL, &attr) == NULL) {
        printf("Failed to create LedBlinkTaskEntry!\n");
    }
}

APP_FEATURE_INIT(IotMainTaskEntry);