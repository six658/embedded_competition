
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
#include "ohos_init.h"
#include "lwip/sockets.h"
#include "wifi_connect.h"

#include "include/iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"

// #include "E53_IA1.h"
#include "oc_mqtt.h"

#define MSGQUEUE_COUNT 16 // number of Message Queue Objects
#define MSGQUEUE_SIZE 10
#define CLOUD_TASK_STACK_SIZE (1024 * 10)
#define CLOUD_TASK_PRIO 24
#define SENSOR_TASK_STACK_SIZE (1024 * 2)
#define SENSOR_TASK_PRIO 25
#define TASK_DELAY_3S 3
#define U_SLEEP_TIME 100000
#define UART_BUFF_SIZE 100

typedef struct
{ // object data type
    char *Buf;
    uint8_t Idx;
} MSGQUEUE_OBJ_t;

MSGQUEUE_OBJ_t msg;
osMessageQueueId_t mid_MsgQueue; // message queue id

#define CLIENT_ID "************************************"
#define USERNAME "*************************************"
#define PASSWORD "*************************************"

typedef enum
{
    en_msg_cmd = 0,
    en_msg_report,
} en_msg_type_t;

typedef struct
{
    char *request_id;
    char *payload;
} cmd_t;

typedef struct
{
    char temp[10];
    int quality;
    int slot;
    int last;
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
    int connected;
    int slot_to_feed;
    int feed_time;
} app_cb_t;
static app_cb_t g_app_cb;

static void ReportMsg(report_t *report)
{
    oc_mqtt_profile_service_t service;
    oc_mqtt_profile_kv_t temperature;
    oc_mqtt_profile_kv_t quality;

    service.event_time = NULL;
    service.service_id = "environment_monitor";
    service.service_property = &temperature;
    service.nxt = NULL;

    temperature.key = "temperature";
    temperature.value = &report->temp;
    temperature.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    temperature.nxt = &quality;

    quality.key = "quality";
    quality.value = &report->quality;
    quality.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    quality.nxt = NULL;

    oc_mqtt_profile_propertyreport(USERNAME, &service);

    service.event_time = NULL;
    service.service_id = "environment_monitor";
    service.service_property = &temperature;
    service.nxt = NULL;
    temperature.key = "slotToFeed";
    temperature.value = &report->slot;
    temperature.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    temperature.nxt = &quality;

    quality.key = "lastFeedTime";
    quality.value = &report->last;
    quality.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    quality.nxt = NULL;
    oc_mqtt_profile_propertyreport(USERNAME, &service);
    return;
}

void MsgRcvCallback(uint8_t *recv_data, size_t recv_size, uint8_t **resp_data, size_t *resp_size)
{
    app_msg_t *app_msg;

    int ret = 0;
    app_msg = malloc(sizeof(app_msg_t));
    app_msg->msg_type = en_msg_cmd;
    app_msg->msg.cmd.payload = (char *)recv_data;

    printf("recv data is %s\n", recv_data);
    ret = osMessageQueuePut(mid_MsgQueue, &app_msg, 0U, 0U);
    if (ret != 0)
    {
        free(recv_data);
    }
    *resp_data = NULL;
    *resp_size = 0;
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
static void DealCmdMsg(cmd_t *cmd)
{
    cJSON *obj_root, *obj_cmdname, *obj_paras, *obj_para;

    int cmdret = 1;

    obj_root = cJSON_Parse(cmd->payload);
    if (obj_root == NULL)
    {
        oc_cmdresp(cmd, cmdret);
    }

    obj_cmdname = cJSON_GetObjectItem(obj_root, "command_name");
    if (obj_cmdname == NULL)
    {
        cJSON_Delete(obj_root);
    }
    if (strcmp(cJSON_GetStringValue(obj_cmdname), "IOT_Control_Feed") == 0)
    {
        obj_paras = cJSON_GetObjectItem(obj_root, "paras");
        if (obj_paras == NULL)
        {
            cJSON_Delete(obj_root);
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "feed");
        if (obj_para == NULL)
        {
            cJSON_Delete(obj_root);
        }
        ///< operate the LED here
        if (strcmp(cJSON_GetStringValue(obj_para), "ON") == 0)
        {
            char data[10] = "feed\n\n";
            IoTUartWrite(HI_UART_IDX_1, data, strlen(data));
            g_app_cb.feed_time=0;
            printf("Feed  OK!");
        }
        cmdret = 0;
    }
    else if (strcmp(cJSON_GetStringValue(obj_cmdname), "IOT_Time_Set") == 0)
    {
        obj_paras = cJSON_GetObjectItem(obj_root, "paras");
        if (obj_paras == NULL)
        {
            cJSON_Delete(obj_root);
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "time");
        if (obj_para == NULL)
        {
            cJSON_Delete(obj_root);
        }
        ///< operate the LED here
        double min = cJSON_GetNumberValue(obj_para);
        if (min > 0)
        {
            g_app_cb.slot_to_feed = min;
            printf("Time Set OK!");
        }
        cmdret = 0;
    }
    cJSON_Delete(obj_root);
}

static int CloudMainTaskEntry(void)
{
    app_msg_t *app_msg;

    uint32_t ret = WifiConnect("*********", "************");

    device_info_init(CLIENT_ID, USERNAME, PASSWORD);
    oc_mqtt_init();
    oc_set_cmd_rsp_cb(MsgRcvCallback);
    while (1)
    {
        app_msg = NULL;
        (void)osMessageQueueGet(mid_MsgQueue, (void **)&app_msg, NULL, 0U);
        if (app_msg != NULL)
        {
            switch (app_msg->msg_type)
            {
            case en_msg_cmd:
                DealCmdMsg(&app_msg->msg.cmd);
                break;
            case en_msg_report:
                ReportMsg(&app_msg->msg.report);
                break;
            default:
                break;
            }
            free(app_msg);
        }
        usleep(U_SLEEP_TIME * 10);
    }
    return 0;
}

void Uart1GpioInit1(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_UART1_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS)
    {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}

static void UartTask(void)
{
    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit1();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();
    return;
}

static void UartPrintTask()
{
    uint32_t len = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    usleep(U_SLEEP_TIME * 10);

    float temperature = 0;
    int quality = 0;

    while (1)
    {
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
        if (len > 0)
        {
            // 把接收到的数据打印出来 Print the received data
            app_msg_t *app_msg = malloc(sizeof(app_msg_t));
            // printf("%s\n",uartReadBuff);
            sscanf(uartReadBuff, "%f %d", &temperature, &quality);
            if (app_msg != NULL)
            {
                app_msg->msg_type = en_msg_report;
                sprintf(app_msg->msg.report.temp, "%.2f", temperature);

                // printf("%s\n", uartReadBuff);
                app_msg->msg.report.quality = (int)quality;
                app_msg->msg.report.slot = g_app_cb.slot_to_feed;
                app_msg->msg.report.last = g_app_cb.feed_time/60;
                if (osMessageQueuePut(mid_MsgQueue, &app_msg, 0U, 0U) != 0)
                {
                    free(app_msg);
                }

                printf("Recieved data:\ntemperature:%f,quality:%d\n", temperature, quality);
            }
            usleep(U_SLEEP_TIME * 10);
        }
        // count++;
        usleep(U_SLEEP_TIME * 10);
    }
}

static void FeedFishTask(){
    int count_sec = 0;
    while(1){
        while(g_app_cb.slot_to_feed<=0) {usleep(100);}
        count_sec = g_app_cb.feed_time;
        count_sec++;
        // printf("[TEST]ticks:%d\n",count_sec);
        if(count_sec >= g_app_cb.slot_to_feed*60){
            count_sec = 0 ;
            char data[10] = "feed\n";
            IoTUartWrite(HI_UART_IDX_1, data, strlen(data));
            printf("Feed  OK!");
        }
        
        g_app_cb.feed_time = count_sec;
        usleep(US_PER_MSECOND * 1000);
    }
    
}

static void IotMainTaskEntry(void)
{
    mid_MsgQueue = osMessageQueueNew(MSGQUEUE_COUNT, MSGQUEUE_SIZE, NULL);
    if (mid_MsgQueue == NULL)
    {
        printf("Failed to create Message Queue!\n");
    }

    osThreadAttr_t attr;

    attr.name = "CloudMainTaskEntry";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CLOUD_TASK_STACK_SIZE * 5;
    attr.priority = CLOUD_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)CloudMainTaskEntry, NULL, &attr) == NULL)
    {
        printf("Failed to create CloudMainTaskEntry!\n");
    }
    attr.stack_size = SENSOR_TASK_STACK_SIZE;
    attr.priority = SENSOR_TASK_PRIO;
    attr.name = "UartTask";
    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr) == NULL)
    {
        printf("Failed to create UartTask!\n");
    }
    attr.name = "UartPrintTask";
    attr.stack_size = CLOUD_TASK_STACK_SIZE;
    if (osThreadNew((osThreadFunc_t)UartPrintTask, NULL, &attr) == NULL)
    {
        printf("Failed to create UartPrintTask!\n");
    }
    attr.name = "FeedFishTask";
    if (osThreadNew((osThreadFunc_t)FeedFishTask, NULL, &attr) == NULL)
    {
        printf("Failed to create FeedFishTask!\n");
    }
}


APP_FEATURE_INIT(IotMainTaskEntry);