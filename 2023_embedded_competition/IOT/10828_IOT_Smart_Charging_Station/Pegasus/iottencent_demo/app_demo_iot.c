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
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <hi_task.h>
#include <hi_wifi_api.h>
#include <hi_mux.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "hi_uart.h"
#include "iot_gpio_ex.h"

/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
#define ONE_SECOND                          (1000)
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
#define DEVICE_CONTROL                      "ControlMode"
#define DEVICE_ON_STATE                     "DEVICE_ON"
#define DEVICE_OFF_STATE                    "DEVICE_OFF"
#define UART_BUFF_SIZE 65
#define battery_set  3
#define rank 3
int Set_voltage,Set_current,output_voltage,output_current;
int output_power;
long int output_open_WH;
int input_voltage,opentime_hour,opentime_minute,opentime_second;
int inner_temperature,output_switch;
int battery,charge_rest_time;
int check;
int g_ligthStatus = -1;
int device_Status = -1;
int switch1 = 1;
int capacity = 10000;//单位：m
uint16_t appointment_battery_capacity = 8000;
uint16_t charge_battery_capacity = 30;
uint16_t OE_Set_voltage;
uint16_t OE_Set_current;
int fare,price_per_kWh = 1;
int waiter_capacity[3] = {5000,10000};
int waiter_battery[3] = {40,30,};
int waiter_time[3];//单位:分钟
int wait_people;
int size = sizeof(waiter_battery) / sizeof(waiter_battery[0]);
uint32_t uartLen = 0;

typedef void (*FnMsgCallBack)(hi_gpio_value val);

typedef struct FunctionCallback {
    hi_bool  stop;
    hi_u32 conLost;
    hi_u32 queueID;
    hi_u32 iotTaskID;
    FnMsgCallBack    msgCallBack;
}FunctionCallback;
FunctionCallback g_functinoCallback;

/* CPU Sleep time Set */
unsigned int TaskMsleep(unsigned int ms)
{
    if (ms <= 0) {
        return HI_ERR_FAILURE;
    }
    return hi_sleep((hi_u32)ms);
}

static void DeviceConfigInit(hi_gpio_value val)
{
    hi_io_set_func(HI_IO_NAME_GPIO_9, HI_IO_FUNC_GPIO_9_GPIO);
    hi_gpio_set_dir(HI_GPIO_IDX_9, HI_GPIO_DIR_OUT);
    hi_gpio_set_ouput_val(HI_GPIO_IDX_9, val);
}

static int  DeviceMsgCallback(FnMsgCallBack msgCallBack)
{
    g_functinoCallback.msgCallBack = msgCallBack;
    return 0;
}

static void wechatControlDeviceMsg(hi_gpio_value val)
{
    DeviceConfigInit(val);
}

// < this is the callback function, set to the mqtt, and if any messages come, it will be called
// < The payload here is the json string
void device_on(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, 1);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, 1);
}

void device_Off(void)
{
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_0, 0);
    IoTGpioSetOutputVal(IOT_IO_NAME_GPIO_1, 0);
}
static void DemoMsgRcvCallBack(int qos, const char *topic, const char *payload)
{
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* 云端下发命令后，板端的操作处理 */
    if (strstr(payload, DEVICE_CONTROL) != NULL) {
        if (strstr(payload, DEVICE_OFF_STATE) != NULL) {
            wechatControlDeviceMsg(HI_GPIO_VALUE1);
            device_on();
        } else {
            wechatControlDeviceMsg(HI_GPIO_VALUE0);
            device_Off();
        }
    }
    return HI_NULL;
}
hi_void IotPublishSample_wait(void)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        /* wait_time0 */
        .reportAction.user_wait_time0 = "wait_time0",
        .reportAction.user_wait_time0Data= waiter_time[0],
        /* report wait_time1*/
        .reportAction.user_wait_time1 = "wait_time1",
        .reportAction.user_wait_time1Data = waiter_time[1],
        /* report wait_time2 */
        .reportAction.user_wait_time2 = "wait_time2",
        .reportAction.user_wait_time2Data = waiter_time[2],
        /* report rank */
        .reportAction.user_rank = "rank",
        .reportAction.user_rankData = rank, 
    };
    /* profile report */
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}
hi_void IotPublishSample_switch(void)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        /* report output_switch */
        .reportAction.device_output_switch = "output_switch",
        .reportAction.device_output_switchData = output_switch,
        /* report opentime_hour */
        .reportAction.device_opentime_hour = "opentime_hour",
        .reportAction.device_opentime_hourData = opentime_hour, 
        /* report opentime_minute */
        .reportAction.device_opentime_minute = "opentime_minute",
        .reportAction.device_opentime_minuteData = opentime_minute, 
        /* report opentime_second */
        .reportAction.device_opentime_second = "opentime_second",
        .reportAction.device_opentime_secondData= opentime_second, 

    };
    /* profile report */
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}
hi_void IotPublishSample_Set(void)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        /* report Set_voltage */
        .reportAction.device_Set_voltage = "Set_voltage",
        .reportAction.device_Set_voltageData = Set_voltage, 
        /* report Set_current */
        .reportAction.device_Set_current = "Set_current",
        .reportAction.device_Set_currentData = Set_current, 
    };
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}
hi_void IotPublishSample_output(void)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        /* report output_power */
        .reportAction.device_output_power = "output_power",
        .reportAction.device_output_powerData = output_power, 
        /* report output_open_WH */
        .reportAction.device_output_power = "output_open_WH",
        .reportAction.device_output_open_WHData = output_open_WH, 
        /* report output_voltage*/
        .reportAction.device_output_power = "output_voltage",
        .reportAction.device_output_voltageData = output_voltage, 
        /* report output_current */
        .reportAction.device_output_power = "output_current",
        .reportAction.device_output_currentData = output_current, 
    };
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}
hi_void IotPublishSample_input(void)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        /* report input_voltage */
        .reportAction.device_input_voltage = "input_voltage",
        .reportAction.device_input_voltageData= input_voltage,
        /* report inner_temperature */
        .reportAction.device_inner_temperature = "inner_temperature",
        .reportAction.device_inner_temperatureData = inner_temperature, 
    };
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}
hi_void IotPublishSample_user(void)
{
    /* reported attribute */
    WeChatProfile weChatProfile = {
        /* report battery */
        .reportAction.battery = "battery",
        .reportAction.batteryData = battery, 
        /* report charge_rest_time*/
        .reportAction.charge_rest_time = "charge_rest_time",
        .reportAction.charge_rest_timeData = charge_rest_time, 
        /* report fare */
        .reportAction.fare = "fare",
        .reportAction.fareData = fare, 
    };
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}
//云端下发数据
hi_void IotReceiveSample_device(void)
{
    WeChatProfile weChatProfile = {
    };
    if (device_Status == HI_TRUE) {
        //1:充电桩装置开启
        weChatProfile.receiveAction.device_on = "device_on";
        weChatProfile.receiveAction.device_on_Status = 1; 
        //收到来自小程序用户预约的需要充电的电池容量
        weChatProfile.receiveAction.appointment_battery_capacity = "appointment_battery_capacity";
        weChatProfile.receiveAction.appointment_battery_capacityData = appointment_battery_capacity;
        //电池当前的电量
        weChatProfile.receiveAction.charge_battery_capacity = "charge_battery_capacity";
        weChatProfile.receiveAction.charge_battery_capacityData = charge_battery_capacity;
        //运维人员设置电压
        weChatProfile.receiveAction.OE_Set_voltage = "OE_Set_voltage";
        weChatProfile.receiveAction.OE_Set_voltageData = OE_Set_voltage;  
        //运维人员设置电流
        weChatProfile.receiveAction.OE_Set_current = "OE_Set_current";
        weChatProfile.receiveAction.OE_Set_currentData = OE_Set_current;    
    } else if (device_Status == HI_FALSE) {
        //0：充电桩装置关闭
        weChatProfile.receiveAction.device_on = "device_off";
        weChatProfile.receiveAction.device_on_Status = 1; 
    } else {
        weChatProfile.receiveAction.device_on = "device";
        weChatProfile.receiveAction.device_on_Status = 0; 
    }
    IoTProfilePropertyReport(CONFIG_USER_ID, &weChatProfile);
}
//返回等待的人数
int Count(int arr[],int size){
    int count = 0;
    for (int i = 0; i < size; i++){
        if(arr[i] > 0 ){
                count++;
            }
        }
        return count;
}
// < this is the demo main task entry,here we will set the wifi/cjson/mqtt ready and
// < wait if any work to do in the while
static hi_void *DemoEntry(const char *arg)
{
    WifiStaReadyWait();
    cJsonInit();
    IoTMain();
    /* 云端下发回调 */
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    IotReceiveSample_device();
    /* 主动上报 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) { 
    const char* read_hexString = "01 03 00 00 00 13 04 07 ";//发布获取充电桩信息的十六进制字符串
    unsigned char read_uartData[UART_BUFF_SIZE] = {0};
    unsigned char read_hexValue = 0;
    int read_dataIndex = 0;
    // 将每个两位16进制HEX转换为256进制HEX值
    int read_hexLen = strlen(read_hexString);
    for (int j= 0;j < read_hexLen; j += 3) {
        // 读取两位16进制HEX字符并转换为对应的256进制HEX值
        sscanf(&read_hexString[j], "%2hhx", &read_hexValue );
        read_uartData[read_dataIndex++] = read_hexValue;
    }
    IoTUartWrite(HI_UART_IDX_1, read_uartData, read_dataIndex);
        unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
        uartLen = IoTUartRead(1, uartReadBuff, UART_BUFF_SIZE); 
        check = (unsigned char)uartReadBuff[0];//判断是否发布例程
        Set_voltage = (unsigned char)uartReadBuff[3] * 256 + (unsigned char)uartReadBuff[4];//计算设定电压
        Set_current = (unsigned char)uartReadBuff[5] * 256 + (unsigned char)uartReadBuff[6];//计算设定电流
        output_voltage = (unsigned char)uartReadBuff[7] * 256 + (unsigned char)uartReadBuff[8];//计算输出电压
        output_current = (unsigned char)uartReadBuff[9] * 256 + (unsigned char)uartReadBuff[10];//计算输出电流
        output_power = (unsigned char)uartReadBuff[11] * 256 + (unsigned char)uartReadBuff[12];//计算输出功率
        output_open_WH = (unsigned char)uartReadBuff[17] * 16277216+(unsigned char)uartReadBuff[18] * 65536+(unsigned char)uartReadBuff[19] * 256 + (unsigned char)uartReadBuff[20];//计算输出开启的千瓦时单位：毫瓦时
        input_voltage = (unsigned char)uartReadBuff[13] * 256 + (unsigned char)uartReadBuff[14];//计算输入电压
        opentime_hour = (unsigned char)uartReadBuff[23] * 256 + (unsigned char)uartReadBuff[24];//计算开启时间：时
        opentime_minute = (unsigned char)uartReadBuff[25] * 256 + (unsigned char)uartReadBuff[26];//计算开启时间：分
        opentime_second = (unsigned char)uartReadBuff[27] * 256 + (unsigned char)uartReadBuff[28];//计算开启时间：秒
        inner_temperature = (unsigned char)uartReadBuff[29] * 256 + (unsigned char)uartReadBuff[30] - 273;//计算充电桩内部温度
        output_switch = (unsigned char)uartReadBuff[39] * 256 + (unsigned char)uartReadBuff[40];//充电桩的开关
        if ( (output_voltage / battery_set) >= 0 && (output_voltage / battery_set) <= 322 ){
             battery = 0;
        }
        else if ((output_voltage / battery_set) > 322 && (output_voltage / battery_set) <= 356 ){
             battery = 5;
        }
        else if ((output_voltage / battery_set) > 356 && (output_voltage / battery_set) <= 372){
             battery = 10;
        }
        else if ((output_voltage / battery_set) > 372 && (output_voltage / battery_set) <= 375 ){
             battery = 20;
        }
        else if ((output_voltage / battery_set) > 375 && (output_voltage / battery_set) <= 378){
             battery = 30;
        }
        else if ((output_voltage / battery_set) > 378 && (output_voltage / battery_set) <= 380){
             battery = 40;
        }
        else if ((output_voltage / battery_set) > 380 && (output_voltage / battery_set) <= 385){
             battery = 50;
        }
        else if ((output_voltage / battery_set) > 385 && (output_voltage / battery_set) <= 390){
             battery = 60;
        }
        else if ((output_voltage / battery_set) > 390 && (output_voltage / battery_set) <= 396){
             battery = 70;
        }
        else if ((output_voltage / battery_set) > 396 && (output_voltage / battery_set) <= 402){
             battery = 80;
        }
        else if ((output_voltage / battery_set) > 402 && (output_voltage / battery_set) <= 413){
             battery = 90;
        }
        else if ( (output_voltage / battery_set) > 413 ){
             battery = 100;
        }//判断当前电池的电量处于哪个区间
        charge_rest_time = (capacity * (1-battery/100)) /   output_current / 10 * 60 ;//计算电池待充满时间单位：分钟
        fare = output_open_WH * price_per_kWh * 0.00001;//计算充电费用
        waiter_time[0] = charge_rest_time + (waiter_capacity[0] * (1-waiter_battery[0]/100)) / Set_current / 10 * 60;//第一个人需等待的时间
        waiter_time[1] = charge_rest_time + (waiter_capacity[0] * (1-waiter_battery[0]/100)) / Set_current / 10 * 60 + (waiter_capacity[1] * (1-waiter_battery[1]/100)) / Set_current / 10 * 60; //第二个人需等待的时间
        waiter_time[2] = charge_rest_time + (waiter_capacity[0] * (1-waiter_battery[0]/100)) / Set_current / 10 * 60 + (waiter_capacity[1] * (1-waiter_battery[1]/100)) / Set_current / 10 * 60 +(waiter_capacity[2] * (1-waiter_battery[2]/100)) / Set_current / 10 * 60; //第三个人需等待的时间 
        waiter_capacity[2] = appointment_battery_capacity;
        waiter_battery[2] = charge_battery_capacity;
        if(waiter_battery[0] == 100){
               waiter_battery[0] = waiter_battery[1];
               waiter_battery[1] = waiter_battery[2];
               waiter_capacity[0] = waiter_capacity[1];
               waiter_capacity[1] = waiter_capacity[2];
               waiter_time[0] = waiter_time[1];
               waiter_time[1] = waiter_time[2];
        }
        wait_people = Count(waiter_battery,size);
        if (check == 1){
        /* 用户可以在这调用发布函数进行发布，需要用户自己写调用函数 */
        IotPublishSample_wait(); // 发布例程
        IotPublishSample_switch();
        IotPublishSample_Set();
        IotPublishSample_output();
        IotPublishSample_input();
        IotPublishSample_user();
        }
#endif
        TaskMsleep(ONE_SECOND);
    }
    return NULL;
}

// < This is the demo entry, we create a task here,
// and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 25
#define CN_IOT_TASK_NAME "IOTDEMO"

static void AppDemoIot(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "IOTDEMO";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = CN_IOT_TASK_STACKSIZE;
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[mqtt] Falied to create IOTDEMO!\n");
    }
}

SYS_RUN(AppDemoIot);