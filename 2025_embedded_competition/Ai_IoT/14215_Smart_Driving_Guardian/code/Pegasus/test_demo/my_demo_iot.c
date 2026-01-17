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
#include "iot_i2c.h"
#include "hi_uart.h"
#include "cmsis_os2.h"
#include "wifi_connecter.h"
#include "bsp_gps.h"
#include "bsp_bh1750.h"
#include "bsp_sg90.h"
#include "bsp_uart.h"
#include "bsp_led.h"
#include "bsp_aht20.h"
#include "oled_ssd1306.h"
#include "bsp_hx711.h"

typedef struct SensorData 
{
	float Light;                        //光照值
    float Temperture;                   //温度
    float Humidity;                     //湿度
    float Weight;                       //重量
    double latitude;                    //纬度
    double longitude;                   //经度
} Sensor;


#define TAKE_THE_INITIATIVE_TO_REPORT
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
/* oc report HiSpark attribute */
#define TRAFFIC_LIGHT_LED_ON_PAYLOAD          "ON"
#define TRAFFIC_LIGHT_LED_OFF_PAYLOAD         "OFF"
#define TRAFFIC_LIGHT_DOOR_ON_PAYLOAD         "ON"        //门
#define TRAFFIC_LIGHT_DOOR_OFF_PAYLOAD        "OFF"       
#define TRAFFIC_LIGHT_WINDOW_ON_PAYLOAD       "ON"      //窗
#define TRAFFIC_LIGHT_WINDOW_OFF_PAYLOAD      "OFF"
#define TRAFFIC_LIGHT_FAN_ON_PAYLOAD          "ON"      //风扇
#define TRAFFIC_LIGHT_FAN_OFF_PAYLOAD         "OFF"
#define TRAFFIC_LIGHT_WET_ON_PAYLOAD          "ON"     //加湿器
#define TRAFFIC_LIGHT_WET_OFF_PAYLOAD         "OFF"
#define TRAFFIC_LIGHT_WRAN_OFF_PAYLOAD        "OFF"    //警告

#define TASK_SLEEP_1000MS (2000)

#define OLED_BAUDRATE (400 * 1000)     //i2c速率
#define OLED_I2C_IDX 0

Sensor SensorValue;
int Door_state,Window_state,Led_state,Fan_state , Wet_state , Warn_state;

/**
 * 传感器采集并且显示
 */
static void Sensor_Task(void)
{
    unsigned short temperatureStr[6] = {0};
    unsigned short humidityStr[6] = {0};
    unsigned short lightStr[6] = {0};

    OledInit();
    LED_Init();
    OledFillScreen(0);  //全屏填充
    IoTI2cInit(OLED_I2C_IDX, OLED_BAUDRATE);      //初始化i2c0，速度为400hz（硬件最高为400hz，软件为100hz）
    IoTI2cSetBaudrate(OLED_I2C_IDX, 400*1000);

    BH1750Init();           //光照初始化 
    unsigned char uartReadBuff[120] = {0};
    int len;
    while(1)
    {
        SensorValue.Light = BH1750ReadLux();                                            //光照值获取,保留1为小数
        GetAht20SensorData();
        SensorValue.Temperture = GetAhtSensorValue(AHT_TEMPERATURE);                    //温度获取
        SensorValue.Humidity = GetAhtSensorValue(AHT_HUMIDITY);                       //湿度获取
        OLED_ShowCompactSensorData(0, 0, SensorValue.Temperture, SensorValue.Humidity, SensorValue.Light);  //oled显示函数
        if(SensorValue.Temperture > 32.0 )
        {
            UART1_Send_Data((unsigned char *)"HOOT");
        }
        
        hi_sleep(300);                                                                //300s获取
    }

}

//获取经纬度，放在别的任务中会卡死
static void GPS_Task(void)
{
    GPS_Init();             //GPS初始化
    unsigned char uartReadBuff[120] = {0};
    int len;
    while(1)
    {
        len = UART2_Read_Data(uartReadBuff , sizeof(uartReadBuff));

        if(len > 0)
        {
            ParseGNGGAData(uartReadBuff);                                                   //GPS获取函数
            SensorValue.longitude = longitude;                                              //经度获取s
            SensorValue.latitude = latitude;                                                //纬度获取
            //printf("longitude: %.6f , latitude: %.6f \r\n" , SensorValue.longitude , SensorValue.latitude);
        }
        hi_sleep(500);                                                                //500s获取
    }

}



//预警函数，引脚接错程序会崩溃
static void Warn_Task(void)
{
    Init_Hx711();
    Get_Maopi();	

    while (1)
    {

        SensorValue.Weight = Get_Weight()*2;	//计算放在传感器上的重物重量
        if(SensorValue.Weight>9000000) SensorValue.Weight = 0;
        //printf("weight = %.0f g\r\n", SensorValue.Weight);
        if(SensorValue.Weight > 15000)
        {
            Warn_state = 1;
            
        }  
        if(Warn_state == 1)
        {
            UART1_Send_Data((unsigned char *)"WARN");
        } 
        hi_sleep(600); 
    }
}
/**
 * 串口1任务
 */
static void UART_Task(void)
{
    unsigned char uartReadBuff[128] = {0};
    UART1_Init();       //串口初始化

    while(1)
    {
        UART1_Read_Data(uartReadBuff , sizeof(uartReadBuff));       //串口收到数据

        if(strstr(uartReadBuff , "WINDOW_ON") != NULL)
        {
            Window_ON();
            Window_state = 1;
        }
        if(strstr(uartReadBuff , "WINDOW_OFF") != NULL)
        {
            Window_OFF();
            Window_state = 0;
        }
        if(strstr(uartReadBuff , "FAN_ON") != NULL)
        {
            FAN_ON();
            Fan_state = 1;
        }
        if(strstr(uartReadBuff , "FAN_OFF") != NULL)
        {
            FAN_OFF();
            Fan_state = 0;
        }
        if(strstr(uartReadBuff , "Open"))  //开启警报
        {
            Warn_state = 1;
        }
        if(strstr(uartReadBuff , "Close"))  //关闭警报
        {
            Warn_state = 0;
        }
        SetupTrflControlModule();

        hi_sleep(500);                //0.5s一次
    }
}

/*
 * 云端下发指令进行控制
 */
static void TrafficLightMsgRcvCallBack(char *payload)
{
    unsigned char currentMode = 0;
    unsigned char currentType = 0;
    IOT_LOG_DEBUG("PAYLOAD:%s\r\n", payload);
    if(strstr(payload , "Led") != NULL)
    {
        if (strstr(payload, TRAFFIC_LIGHT_LED_ON_PAYLOAD) != NULL) 
        { // YELLOW LED
            LED_ON();
            Led_state = 1;
        } 
        else if (strstr(payload, TRAFFIC_LIGHT_LED_OFF_PAYLOAD) != NULL) 
        { 
            LED_OFF();
            Led_state = 0;
        }
        SetupTrflControlModule();
    }
        
    if(strstr(payload , "Door") != NULL)
    {
        if (strstr(payload, TRAFFIC_LIGHT_DOOR_ON_PAYLOAD) != NULL) 
        {
            Door_ON();
            Door_state = 1;
        } 
        else if (strstr(payload, TRAFFIC_LIGHT_DOOR_OFF_PAYLOAD) != NULL) 
        { 
            Door_OFF();
            Door_state = 0;
        } 
        SetupTrflControlModule();
    }
        
    if(strstr(payload , "Window") != NULL)
    {
        if(strstr(payload, TRAFFIC_LIGHT_WINDOW_ON_PAYLOAD) != NULL) 
        { 
            Window_ON();
            Window_state = 1;
        } 
        else if(strstr(payload, TRAFFIC_LIGHT_WINDOW_OFF_PAYLOAD) != NULL) 
        { 
            Window_OFF();
            Window_state = 0;
        }
        SetupTrflControlModule();
    }

    if(strstr(payload , "Fan") != NULL)
    {
        if(strstr(payload, TRAFFIC_LIGHT_FAN_ON_PAYLOAD) != NULL) 
        { 
            FAN_ON();
            Fan_state = 1;
        } 
        else if(strstr(payload, TRAFFIC_LIGHT_FAN_OFF_PAYLOAD) != NULL) 
        { 
            FAN_OFF();
            Fan_state = 0;
        }
        SetupTrflControlModule();
    }
    if(strstr(payload , "Wet") != NULL)
    {
        if(strstr(payload, TRAFFIC_LIGHT_WET_ON_PAYLOAD) != NULL) 
        { 
            WET_ON();
            Wet_state = 1;
        } 
        else if(strstr(payload, TRAFFIC_LIGHT_WET_OFF_PAYLOAD) != NULL) 
        { 
            WET_OFF();
            Wet_state = 0;
        }
        SetupTrflControlModule();
    } 
    if(strstr(payload , "Warn") != NULL)
    {
        if(strstr(payload, TRAFFIC_LIGHT_WRAN_OFF_PAYLOAD) != NULL) 
        { 
            Warn_state = 0;
        }
        SetupTrflControlModule();
    } 
}

// /< this is the callback function, set to the mqtt, and if any messages come, it will be called
// /< The payload here is the json string
static void DemoMsgRcvCallBack(int qos, const char *topic, char *payload)
{
    const char *requesID;
    char *tmp;
    IoTCmdResp resp;
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    /* app 下发的操作 */
    TrafficLightMsgRcvCallBack(payload);            //这是你自己定义的业务逻辑（如控制红绿灯）。它会解析 payload（可能是 JSON），并执行对应的设备控制逻辑。
    tmp = strstr(topic, CN_COMMADN_INDEX);          //查找 topic 中是否包含命令前缀（如 "command/"）。若包含，说明是平台下发的控制命令。
    if (tmp != NULL) {
        // /< now you could deal your own works here --THE COMMAND FROM THE PLATFORM
        // /< now er roport the command execute result to the platform
        requesID = tmp + strlen(CN_COMMADN_INDEX);
        resp.requestID = requesID;
        resp.respName = NULL;
        resp.retCode = 0;   ////< which means 0 success and others failed
        resp.paras = NULL;
        (void)IoTProfileCmdResp(CONFIG_DEVICE_PWD, &resp);      //向平台上报处理结果。
    }
    return;
}

static char latitudeStr[40], longitudeStr[40];

void SetupTrflControlModule(void)
{
    IoTProfileService service;
    IoTProfileKV Door, Window, Led, Temperture, Humidity;
    IoTProfileKV Light , Latitude, Longitude , Fan , Wet , Warn;  

    
    snprintf(latitudeStr, sizeof(latitudeStr), "%.7f", SensorValue.latitude);
    snprintf(longitudeStr, sizeof(longitudeStr), "%.7f", SensorValue.longitude);

    //车门
    memset_s(&Door, sizeof(Door), 0, sizeof(Door));
    Door.type = EN_IOT_DATATYPE_STRING;
    Door.key = "Door";
    Door.value = (Door_state == 1) ? "ON" : "OFF";

    // 车窗
    memset_s(&Window, sizeof(Window), 0, sizeof(Window));
    Window.type = EN_IOT_DATATYPE_STRING;
    Window.key = "Window";
    Window.value = (Window_state == 1) ? "ON" : "OFF";

    // 小灯
    memset_s(&Led, sizeof(Led), 0, sizeof(Led));
    Led.type = EN_IOT_DATATYPE_STRING;
    Led.key = "Led";
    Led.value = (Led_state == 1) ? "ON" : "OFF";

    // 风扇
    memset_s(&Fan, sizeof(Fan), 0, sizeof(Fan));
    Fan.type = EN_IOT_DATATYPE_STRING;
    Fan.key = "Fan";
    Fan.value = (Fan_state == 1) ? "ON" : "OFF";

    // 加湿器
    memset_s(&Wet, sizeof(Wet), 0, sizeof(Wet));
    Wet.type = EN_IOT_DATATYPE_STRING;
    Wet.key = "Wet";
    Wet.value = (Wet_state == 1) ? "ON" : "OFF";

    //是否警报
    memset_s(&Warn, sizeof(Warn), 0, sizeof(Warn));
    Warn.type = EN_IOT_DATATYPE_STRING;
    Warn.key = "Warn";
    Warn.value = (Warn_state == 1) ? "ON" : "OFF";

    // 温度
    memset_s(&Temperture, sizeof(Temperture), 0, sizeof(Temperture));
    Temperture.type = EN_IOT_DATATYPE_INT;
    Temperture.key = "Temperture";
    Temperture.iValue = (int)SensorValue.Temperture;

    // 湿度
    memset_s(&Humidity, sizeof(Humidity), 0, sizeof(Humidity));
    Humidity.type = EN_IOT_DATATYPE_INT;
    Humidity.key = "Humidity";
    Humidity.iValue = (int)SensorValue.Humidity;

    //光照值
    memset_s(&Light, sizeof(Light), 0, sizeof(Light));
    Light.type = EN_IOT_DATATYPE_INT;
    Light.key = "Light";
    Light.iValue = (int)SensorValue.Light;

    //纬度值
    memset_s(&Latitude, sizeof(Latitude), 0, sizeof(Latitude));
    Latitude.type = EN_IOT_DATATYPE_STRING;
    Latitude.key = "Latitude";
    Latitude.value = latitudeStr;

    //经度值
    memset_s(&Longitude, sizeof(Longitude), 0, sizeof(Longitude));
    Longitude.type = EN_IOT_DATATYPE_STRING;
    Longitude.key = "Longitude";
    Longitude.value = longitudeStr;

    

    // 组织链表
    Door.nxt = &Window;
    Window.nxt = &Led;
    Led.nxt = &Fan;
    Fan.nxt = &Wet;
    Wet.nxt = &Warn;
    Warn.nxt = &Temperture;
    Temperture.nxt = &Humidity;
    Humidity.nxt = &Light;
    Light.nxt = &Latitude;
    Latitude.nxt = &Longitude;
    Longitude.nxt = NULL;


    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "TrafficLight";
    service.serviceProperty = &Door;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);
}

///< this is the demo main task entry,here we will set the wifi/cjson/mqtt ready ,and
///< wait if any work to do in the while
static void *DemoEntry(const char *arg)
{
    hi_watchdog_disable();
    FAN_Init();
    WET_Init();
    Door_OFF();
    Window_OFF();
    WifiStaReadyWait();
    CJsonInit();
    printf("cJsonInit init \r\n");
    IoTMain();
    IoTSetMsgCallback(DemoMsgRcvCallBack);  //处理
/* 主动上报 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
    while (1) 
    {
        // /< here you could add your own works here--we report the data to the IoTplatform
        hi_sleep(TASK_SLEEP_1000MS);
        // /< now we report the data to the iot platform
        SetupTrflControlModule();
    
    }
#endif
}



///< This is the demo entry, we create a task here, and all the works has been done in the demo_entry
#define CN_IOT_TASK_STACKSIZE  0x1000
#define CN_IOT_TASK_PRIOR 28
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
    attr.stack_size = 8*1024;
    attr.priority = CN_IOT_TASK_PRIOR;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[TrafficLight] Falied to create IOTDEMO!\n");
    }

    attr.name = "Sensor_Task";
    attr.stack_size = 3 * 1024; // 任务栈大小*1024 stack size 3*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)Sensor_Task, NULL, &attr) == NULL) {
        printf("[Sensor_Task] Falied to create Sensor_Task!\n");
    }

    attr.name = "UART_Task";
    attr.stack_size = 5 * 1024; // 任务栈大小*1024 stack size 5*1024
    attr.priority = 25;

    if (osThreadNew((osThreadFunc_t)UART_Task, NULL, &attr) == NULL) {
        printf("[UART_Task] Falied to create UART_Task!\n");
    }

    attr.name = "GPS_Task";
    attr.stack_size = 2 * 1024; // 任务栈大小*1024 stack size 2*1024
    attr.priority = 26;

    if (osThreadNew((osThreadFunc_t)GPS_Task, NULL, &attr) == NULL) {
        printf("[UART_Task] Falied to create GPS_Task!\n");
    }

    attr.name = "Warn_Task";
    attr.stack_size = 1 * 1024; // 任务栈大小*1024 stack size 1024
    attr.priority = 27;

    if (osThreadNew((osThreadFunc_t)Warn_Task, NULL, &attr) == NULL) {
        printf("[UART_Task] Falied to create Warn_Task!\n");
    }


}

SYS_RUN(AppDemoIot);