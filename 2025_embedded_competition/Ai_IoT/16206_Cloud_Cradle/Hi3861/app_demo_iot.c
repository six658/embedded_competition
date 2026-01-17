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
#include <math.h>
#include <hi_task.h>
#include <string.h>
#include <hi_wifi_api.h>
#include <hi_mux.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "ohos_init.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "cmsis_os2.h"
#include "iot_profile.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_adc.h"
#include "iot_errno.h"
#include "oled_ssd1306.h"
#include "iot_i2c.h"
#include "cJSON.h"
#include "gnss.h"
#include "app_demo_histreaming.h"
#include "global_variable.h"
#include "sgp30.h"
#include "motor.h"
#define NUM 1
#define STACK_SIZE 4096
#define AHT20_BAUDRATE (50 * 1000)
#define AHT20_I2C_IDX 0
#define TAKE_THE_INITIATIVE_TO_REPORT
#define ONE_SECOND (1000)

/* oc request id */
#define CN_COMMADN_INDEX "commands/request_id="
#define OLED_I2C_BAUDRATE (400 * 1000)
typedef void (*FnMsgCallBack)(hi_gpio_value val);
#define CN_IOT_TASK_STACKSIZE 0x1000
#define CN_IOT_TASK_PRIOR 25
#define KEY_INTERRUPT_PROTECT_TIME (40)

void GPIO8Callback()
{
    unsigned int currentGpio8Tick = hi_get_tick();
    static unsigned int lastGpio8Tick = 0;
    unsigned int tickInterval = currentGpio8Tick - lastGpio8Tick;
    lastGpio8Tick = currentGpio8Tick;

    if (tickInterval < KEY_INTERRUPT_PROTECT_TIME)
    {
        return HI_NULL;
    }
    interrupt = 1;
    printf("gpio8 interrupt \r\n");
}

typedef struct FunctionCallback
{
    hi_bool stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack msgCallBack;
} FunctionCallback;

FunctionCallback g_functinoCallback;
void parseCommand(const char *command)
{
    if (strcmp(command, "on") == 0)
    {
        reportFlag = 1;
        UploadData("status", "on");
    }
    else if (strcmp(command, "off") == 0)
    {
        reportFlag = 0;
        UploadData("status", "off");
    }
    else if (strcmp(command, "openwindow") == 0)
    {
        OpenWindow();
    }
    else if (strcmp(command, "closewindow") == 0)
    {
        CloseWindow();
    }
    else if (strcmp(command, "adults") == 0)
    {
        osMutexAcquire(peopleReadMutex, osWaitForever);
        char valuebuffer[11] = {0};
        snprintf(valuebuffer, sizeof(valuebuffer), "adults:%d", g_adults);
        OledShowString(0, 5, valuebuffer, 1);
        osMutexRelease(peopleReadMutex);
    }
    else if (strcmp(command, "children") == 0)
    {
        osMutexAcquire(peopleReadMutex, osWaitForever);
        char valuebuffer[10] = {0};
        snprintf(valuebuffer, sizeof(valuebuffer), "ch:%d    ", g_children);
        OledShowString(0, 5, valuebuffer, 1);
        osMutexRelease(peopleReadMutex);
    }

    else if (strcmp(command, "demo alert") == 0)
    {
        serviceUploadData("alert", "alertType", "demo alert");
    }
    else
    {
        printf("Invalid command: %s\n", command);
    }
}
static void MsgRcvCallBack(int qos, const char *topic, const char *payload)
{
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);

    // 解析payload中的content字段
    cJSON *root = cJSON_Parse(payload);
    if (root != NULL)
    {
        cJSON *content = cJSON_GetObjectItem(root, "content");
        if (content != NULL && cJSON_IsString(content))
        {
            printf("Content: %s\r\n", content->valuestring);

            OledShowString(0, 0, content->valuestring, 1);
            parseCommand(content->valuestring);
        }
        cJSON_Delete(root);
    }
    else
    {
        printf("Failed to parse JSON payload\r\n");
    }

    return HI_NULL;
}
hi_void UploadData(const char *key, const char *value)
{
    IoTProfileService service;
    IoTProfileKV property;
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = key;
    property.value = value;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "hispark";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_USER_ID, &service);
}
hi_void serviceUploadData(const char *serviceID, const char *key, const char *value)
{
    IoTProfileService service;
    IoTProfileKV property;
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = key;
    property.value = value;
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = serviceID;
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_USER_ID, &service);
}
static int tempCount = 0;
static int co2Count = 0;
uint64_t temperature_sum = 0;
uint64_t co2_sum = 0;
static osMutexId_t tempBufMutex = NULL;
static osMutexId_t co2BufMutex = NULL;
static float tempValue = 0.0f;
static unsigned short data = 0;
static void DataCollectTask(void *arg)
{
    char tempStr[32] = {0};
    char co2Str[32] = {0};
    uint16_t co2Value = 0;
    uint16_t tvocValue = 0;
    unsigned int ret;
    Sgp30Init();

    while (1)
    {
        ret = AdcRead(IOT_ADC_CHANNEL_5, &data, IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
        printf("ADC Read value is %d \r\n", data);
        if (ret == IOT_SUCCESS)
        {
            osMutexAcquire(tempBufMutex, osWaitForever);
            double result = 1615026.806 * pow(data, -1.630222641);
            snprintf(tempStr, sizeof(tempStr), "temp:%.1fC   ", result);
            OledShowString(0, 3, tempStr, 1);
            osMutexRelease(tempBufMutex);
            // Read CO2 and TVOC
            if (Sgp30MeasureAirQuality(&co2Value, &tvocValue) == IOT_SUCCESS)
            {
                snprintf(co2Str, sizeof(co2Str), "CO2:%dppm   ", co2Value);
                OledShowString(0, 4, co2Str, 1);
                printf("CO2: %dppm, TVOC: %dppb\n", co2Value, tvocValue);

                // 存储CO2数据到缓冲区
                osMutexAcquire(co2BufMutex, osWaitForever);
                co2_sum += co2Value;
                co2Count += 1;
                osMutexRelease(co2BufMutex);
            }

            // osMutexAcquire(locationUploadMutex, osWaitForever);
            // if (readyread)
            // {
            //     OledShowString(0, 5, locationStr, 1);
            // }
            // osMutexRelease(locationUploadMutex);

            osMutexAcquire(tempBufMutex, osWaitForever);
            temperature_sum += result * 100;
            tempCount += 1;
            osMutexRelease(tempBufMutex);
        }
        updateMotorState();
        TaskMsleep(reportPeriod);
    }
}

static void DataUploadTask(void *arg)
{
    extern int g_connected;
    char tempStr[64] = {0};
    char co2AvgStr[16] = {0};
    uint16_t co2Value = 0;
    uint16_t tvocValue = 0;

    while (1)
    {
        if (interrupt)
        {
            interrupt = 0;
            printf("interrupt = 1\r\n");
            osMutexAcquire(locationUploadMutex, osWaitForever);
            if (readyread)
            {
                UploadData("location", locationStr);
                osMutexRelease(locationUploadMutex);
                TaskMsleep(reportPeriod);
            }
            else
            {
                osMutexRelease(locationUploadMutex);
            }

            serviceUploadData("alert", "alertType", "leaving");
            TaskMsleep(reportPeriod);
        }
        if (reportFlag == 1 && g_connected == 1)
        {
            osMutexAcquire(peopleReadMutex, osWaitForever);
            char *valuebuffer[10] = {0};
            snprintf(valuebuffer, sizeof(valuebuffer), "%d|%d", g_adults, g_children);
            UploadData("People", valuebuffer);
            osMutexRelease(peopleReadMutex);
            TaskMsleep(reportPeriod);
            static int alertCnt = 0;
            unsigned short p_data = 0;
            AdcRead(IOT_ADC_CHANNEL_0, &p_data, IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
            osMutexAcquire(peopleReadMutex, osWaitForever);
            if (g_adults == 0 && g_children > 0)
            {
                if (p_data < 800)
                {
                    alertCnt = 5;
                }
                if (alertCnt == 5)
                {
                    interrupt = 1;
                }
                else if (alertCnt < 5)
                {
                    alertCnt++;
                }
                else
                {
                    interrupt = 0;
                }
            }
            else
            {
                alertCnt = 0;
            }
            osMutexRelease(peopleReadMutex);
            osMutexAcquire(co2BufMutex, osWaitForever);
            // Get temperature data
            if (co2Count > 0)
            {

                unsigned int co2Avg = co2_sum / co2Count;
                co2_sum = 0;  // 重置CO2总和
                co2Count = 0; // 重置CO2计数
                snprintf(co2AvgStr, sizeof(co2AvgStr), "%d", co2Avg);
                if (alertCnt == 5)
                {
                    if (co2Avg > 800)
                    {
                        OpenWindow();
                    }
                }
                UploadData("co2", co2AvgStr); // 上传CO2平均值
                TaskMsleep(reportPeriod);
            }
            osMutexRelease(co2BufMutex);
            // Get location data
            osMutexAcquire(locationUploadMutex, osWaitForever);
            if (readyread)
            {
                UploadData("location", locationStr);
                TaskMsleep(reportPeriod);
            }
            osMutexRelease(locationUploadMutex);
            osMutexAcquire(tempBufMutex, osWaitForever);
            if (tempCount > 0)
            {
                int avg_temp = temperature_sum / tempCount;
                snprintf(tempStr, sizeof(tempStr), "%d", avg_temp);
                if (alertCnt == 5)
                {
                    if (avg_temp > 2800)
                    {
                        OpenWindow();
                    }
                }
                temperature_sum = 0; // 重置温度总和
                tempCount = 0;       // 重置温度计数
            } // Format and upload temperature data
            osMutexRelease(tempBufMutex);
            UploadData("temperature", tempStr);
            TaskMsleep(reportPeriod);
        }
        TaskMsleep(reportPeriod);
    }
}
#define UART_BUFF_SIZE 100
#define U_SLEEP_TIME 100000
#define bufferSize 100
void parseGNSS(char *data)
{
    static char buffer[bufferSize];
    static int index = 0;
    static int GNRMCCmdIdx = 0;
    const char *GNRMC = "$GNRMC"; // GNRMC命令前缀
    if (data == NULL)
    {
        return;
    }
    int Idx = 0;
    if (GNRMCCmdIdx != 6)
    {
        for (; data[Idx] != '\0'; Idx++)
        {
            if (data[Idx] != GNRMC[GNRMCCmdIdx])
            {
                GNRMCCmdIdx = 0;
                continue;
            }
            GNRMCCmdIdx++;
            if (GNRMCCmdIdx == 6) // 检查是否到达GNRMC命令的末尾
            {
                break;
            }
        }
    }
    for (Idx += 2; Idx < strlen(data); Idx++)
    {
        if (data[Idx] == '\n' || data[Idx] == '\r')
        {
            buffer[index] = '\0';
            printf("Received GNSS Data:$GNRMC,%s\n", buffer);
            parseGNRMCData(buffer, &rmcData);
            index = 0;
            GNRMCCmdIdx = 0;
            if (Idx < strlen(data) - 1 && data[Idx + 1] != '\0') // 检查是否还有后续数据
                parseGNSS(data + Idx + 1);                       // 递归调用处理下一个数据
            return;                                              // 处理完一条GNRMC数据后退出
        }
        else
        {
            buffer[index++] = data[Idx];
            if (index >= bufferSize - 1) // 防止缓冲区溢出
            {
                GNRMCCmdIdx = 0;
                index = 0;
                if (Idx < strlen(data) - 1 && data[Idx + 1] != '\0') // 检查是否还有后续数据
                    parseGNSS(data + Idx + 1);
                return; // 缓冲区满，退出处理
            }
        }
    }
}
void UartGpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_UART1_RXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_6);
    IoSetFunc(IOT_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_UART1_TXD);
}
void UartConfig(void)
{
    uint32_t ret;
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS)
    {
        printf("Init Uart Failed Error No : %d\n", ret);
        return;
    }
}

static void GNSS_CollectTask(void)
{
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};

    while (1)
    {
        if (IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE) > 0)
        {
            parseGNSS((char *)uartReadBuff);
        }
        usleep(U_SLEEP_TIME);
    }
}

static hi_void *MainEntry(const char *arg)
{
    hi_gpio_init();

    uint32_t ret = IoTGpioRegisterIsrFunc(8, IOT_INT_TYPE_EDGE,
                                          IOT_GPIO_EDGE_FALL_LEVEL_LOW, GPIO8Callback, NULL); /* 8 */
    if (ret == IOT_SUCCESS)
    {
        printf(" register gpio8\r\n");
    }
    IoTGpioInit(13);  /* 初始化gpio13 */
    IoSetFunc(13, 6); /* gpio13使用6功能 */
    IoTGpioInit(14);  /* 初始化gpio14 */
    IoSetFunc(14, 6); /* gpio14使用6功能 */
    IoTI2cInit(0, OLED_I2C_BAUDRATE);
    OledInit();
    MotorInit();
    OledFillScreen(0);
    OledShowString(0, 1, "Network connecting...", 2);
    WifiStaReadyWait();
    OledFillScreen(0);
    cJsonInit();
    IoTMain();
    IoTSetMsgCallback(MsgRcvCallBack);
    UartGpioInit();
    UartConfig();
    osMutexAttr_t mutexAttr = {0};
    tempBufMutex = osMutexNew(&mutexAttr);
    co2BufMutex = osMutexNew(&mutexAttr);
    peopleReadMutex = osMutexNew(&mutexAttr);
    locationUploadMutex = osMutexNew(&mutexAttr);
    co2ReadMutex = osMutexNew(&mutexAttr);
    osThreadAttr_t attr = {0};
    attr.name = "DataCollect";
    attr.stack_size = NULL;
    attr.priority = 26;
    osThreadNew((osThreadFunc_t)DataCollectTask, NULL, &attr);
    attr.name = "TempUpload";
    attr.stack_size = 3072;
    attr.priority = 25;
    osThreadNew((osThreadFunc_t)DataUploadTask, NULL, &attr);
    attr.name = "GNSS_Collect";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 5 * 1024;
    attr.priority = 25;

    osThreadNew((osThreadFunc_t)GNSS_CollectTask, NULL, &attr);
    UploadData("status", "on");
    HistreamingOpen();

    return NULL;
}

SYS_RUN(MainEntry);
