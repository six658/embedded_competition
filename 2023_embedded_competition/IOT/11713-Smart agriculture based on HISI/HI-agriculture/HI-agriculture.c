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

#include "wifi_connect.h"
#include <queue.h>
#include <oc_mqtt_al.h>
#include <oc_mqtt_profile.h>
#include "E53_IA1.h"
#include <dtls_al.h>
#include <mqtt_al.h>
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_errno.h"
#include "wifiiot_i2c.h"
#include "wifiiot_i2c_ex.h"
#include "nfc.h"
#include "wifiiot_uart.h"
#include "hi_uart.h"
#include "hi_io.h"
#include "E53_SC2.h"

#define UART_BUFF_SIZE 1024     //接收缓冲大小
#define UART_TIMEOUT_MS 20      //接收超时时间

#define CONFIG_WIFI_SSID          "**"                            //修改为自己的WiFi 热点账号
#define CONFIG_WIFI_PWD           "**"                        //修改为自己的WiFi 热点密码
#define CONFIG_APP_SERVERIP       "***"
#define CONFIG_APP_SERVERPORT     "***"
#define CONFIG_APP_DEVICEID       "***"       //替换为注册设备后生成的deviceid
#define CONFIG_APP_DEVICEPWD      "***"                                   //替换为注册设备后生成的密钥
#define CONFIG_APP_LIFETIME       60     ///< seconds
#define CONFIG_QUEUE_TIMEOUT      (5*1000)
#define MSGQUEUE_OBJECTS 16 // number of Message Queue Objects

#define TEXT "Welcome to HarmoyOS_Agriculture!"
#define WEB "***"

E53_SC2_Data_TypeDef E53_SC2_Data;
int X = 0, Y = 0, Z = 0, Cover_Status2 = 0,jia_x=0,jia_y=0,jia_z=0,wendu=0;
int Start = 0;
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
    // int  bat_value;

    int acce_x;
    int acce_y;
    int acce_z;   

    char bat_value[5];
    char vol[5];
    char smokevalue[5];
    char soil[5];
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
    int                          BEEP;
    int                         charge;
    int                         pump;
    int                         status;
}app_cb_t;
static app_cb_t  g_app_cb;

int Infrared_Status = 1;
#define FLAGS_MSK1 0x00000001U
osEventFlagsId_t evt_id;
// static void Beep_Alarm(char *arg)//??????????????????????????
// {
//     (void)arg;
//     osEventFlagsSet(evt_id, FLAGS_MSK1);
// }

unsigned char  buf[64];
void HMISends(const  char *buf1)		  //发送字符串
{

     UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)buf1, strlen(buf1));
}
unsigned char  huiche[2]={'\r','\n'};
void HMISend_3bit(unsigned char buf1)	//连续发三个十六进制数
{		 
	uint8_t i;
	 for(i=0;i<3;i++)
	 {
       UartWrite(WIFI_IOT_UART_IDX_1, &buf1, 1);
    //    UartWrite(WIFI_IOT_UART_IDX_1, huiche, 2);
	 }
}
void HMISendstart(void)//串口屏初始化函数
	{
		sprintf((char *)buf,"page page1");//串口屏
        HMISends((char *)buf);
		HMISend_3bit(0xff);
        Start =1 ;
	}

    
static void deal_report_msg(report_t *report)
{
    oc_mqtt_profile_service_t    service;
    oc_mqtt_profile_kv_t         temperature;
    oc_mqtt_profile_kv_t         humidity;
    oc_mqtt_profile_kv_t         luminance;
    oc_mqtt_profile_kv_t         Voltage;
    oc_mqtt_profile_kv_t         led;
    oc_mqtt_profile_kv_t         motor;
    oc_mqtt_profile_kv_t         BEEP;
    oc_mqtt_profile_kv_t         bat_value;
    oc_mqtt_profile_kv_t status;
    oc_mqtt_profile_kv_t smokevalue;
    oc_mqtt_profile_kv_t soil;
    oc_mqtt_profile_kv_t Accel_x;
    oc_mqtt_profile_kv_t Accel_y;
    oc_mqtt_profile_kv_t Accel_z;
    oc_mqtt_profile_kv_t status2;     
    oc_mqtt_profile_kv_t  charge;
    oc_mqtt_profile_kv_t  pump;

    if(g_app_cb.connected != 1){
        return;
    }
    service.event_time = NULL;
    service.service_id = "smart_agriculture";
    service.service_property = &Accel_x;
    service.nxt = NULL;

    Accel_x.key = "Accel_x";
    Accel_x.value = &report->acce_x;
    Accel_x.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Accel_x.nxt = &Accel_y;

    Accel_y.key = "Accel_y";
    Accel_y.value = &report->acce_y;
    Accel_y.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Accel_y.nxt = &Accel_z;

    Accel_z.key = "Accel_z";
    Accel_z.value = &report->acce_z;
    Accel_z.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Accel_z.nxt = &bat_value;
    
    bat_value.key = "bat_value";
    bat_value.value = &report->bat_value;
    bat_value.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    bat_value.nxt = &temperature;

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
    luminance.nxt = &smokevalue;

    // Voltage.key = "Voltage";
    // Voltage.value = &report->vol;
    // Voltage.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    // Voltage.nxt = &smokevalue;    

    smokevalue.key = "smokevalue";
    smokevalue.value = &report->smokevalue;
    smokevalue.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    smokevalue.nxt = &soil;

    soil.key = "soil";
    soil.value = &report->soil;
    soil.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    soil.nxt = &led; 

    led.key = "LightStatus";
    led.value = g_app_cb.led?"ON":"OFF";
    led.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    led.nxt = &motor;

    motor.key = "MotorStatus";
    motor.value = g_app_cb.motor?"ON":"OFF";
    motor.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    motor.nxt = &BEEP;

    BEEP.key = "BEEPStatus";
    BEEP.value = g_app_cb.BEEP?"ON":"OFF";
    BEEP.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    BEEP.nxt = &charge;    
   
    charge.key = "charge";
    charge.value = g_app_cb.charge?"ING":"USE";
    charge.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    charge.nxt = &pump;

    pump.key = "pump";
    pump.value = g_app_cb.pump?"ON":"OFF";
    pump.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    pump.nxt = &status2;       
   ////////////////////////////////////////////////
    //////////////////////////////////////////
    status2.key = "Cover_Status2";
    status2.value = Cover_Status2 ? "Tilt" : "Level";
    status2.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    status2.nxt = &status;

    status.key = "Infrared_Status";
    status.value = Infrared_Status ? "Intrude" : "Safe";
    status.type = EN_OC_MQTT_PROFILE_VALUE_STRING;                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                                    
    status.nxt = NULL;

    oc_mqtt_profile_propertyreport(NULL,&service);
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
    if (0 == strcmp(cJSON_GetStringValue(obj_cmdname), "house_Control_light"))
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
    else if (0 == strcmp(cJSON_GetStringValue(obj_cmdname), "house_Control_Motor"))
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
    else if (0 == strcmp(cJSON_GetStringValue(obj_cmdname), "house_Control_BEEP"))
    {
        obj_paras = cJSON_GetObjectItem(obj_root, "Paras");
        if (NULL == obj_paras)
        {
            goto EXIT_OBJPARAS;
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "BEEP");
        if (NULL == obj_para)
        {
            goto EXIT_OBJPARA;
        }
        ///< operate the Motor here
        if (0 == strcmp(cJSON_GetStringValue(obj_para), "ON"))
        {
            g_app_cb.BEEP = 1;
            BEEP_StatusSet(ON);
            printf("BEEP On!\r\n");
        }
        else
        {
            g_app_cb.BEEP = 0;
            BEEP_StatusSet(OFF);
            printf("BEEP Off!\r\n");
        }
        cmdret = 0;
    }
    else if (0 == strcmp(cJSON_GetStringValue(obj_cmdname), "house_Control_pump"))
    {
        obj_paras = cJSON_GetObjectItem(obj_root, "Paras");
        if (NULL == obj_paras)
        {
            goto EXIT_OBJPARAS;
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "pump");
        if (NULL == obj_para)
        {
            goto EXIT_OBJPARA;
        }
        ///< operate the Motor here
        if (0 == strcmp(cJSON_GetStringValue(obj_para), "ON"))
        {
            g_app_cb.pump = 1;
            pump_StatusSet(ON);
            printf("BEEP On!\r\n");
        }
        else
        {
            g_app_cb.pump = 0;
            pump_StatusSet(OFF);
            printf("BEEP Off!\r\n");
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
    WifiConnect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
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
    HMISendstart();       
    while (1)
    {
        // osEventFlagsWait(evt_id, FLAGS_MSK1, osFlagsWaitAny, osWaitForever);
        app_msg = NULL;
        (void)queue_pop(g_app_cb.app_msg,(void **)&app_msg,0xFFFFFFFF);
        if(NULL != app_msg){
            switch(app_msg->msg_type){
                case en_msg_cmd:
                    deal_cmd_msg(&app_msg->msg.cmd);
                    break;
                case en_msg_report:
                    deal_report_msg(&app_msg->msg.report);
                    // Light_StatusSet(ON);
                    break;
                default:
                    break;
            }
            free(app_msg);  
        }
    }
    return 0;
}

static int task_sensor_entry(void)
{
    app_msg_t *app_msg;
    E53_IA1_Data_TypeDef data;

    WifiIotGpioValue charge = {0};  //充电
    WifiIotGpioValue Infrared_Status = {1};  //人体红外
    float  smokevalue;   //烟雾
    float  soil;
    float voltage;//电量
    float bat_value;
    E53_IA1_Init();//温湿 光照
    // E53_IS1_Read_Data(Beep_Alarm);
    E53_SC2_Init();
    /****传感器校准****/
    usleep(1000000);        // 开机1s后进行校准
    MQ2_PPM_Calibration();  // 校准传感器

    uint8_t ret;
    printf("I2C_NFC Test Start\n");
    ret = storeText(NDEFFirstPos, (uint8_t *)TEXT);
    if (ret != 1)
    {
        printf("NFC Write Data Falied :%d ", ret);
    }
    ret = storeUrihttp(NDEFLastPos, (uint8_t *)WEB);
    if (ret != 1)
    {
        printf("NFC Write Data Falied :%d ", ret);
    }

    uint8_t uart_buff[UART_BUFF_SIZE] = {0};
    uint8_t *uart_buff_ptr = uart_buff;
    uint32_t ret2;
    uint16_t rxlen;   
    hi_uart_attribute uart_attr = {
        .baud_rate = 115200,
        .data_bits = 8,
        .stop_bits = 1,
        .parity = 0,
    };
    //Initialize uart driver初始化
    // ret = UartInit(WIFI_IOT_UART_IDX_1, &uart_attr, NULL);
    ret2 = hi_uart_init(HI_UART_IDX_1, &uart_attr, NULL);
    if (ret2 != HI_ERR_SUCCESS)
    {
        printf("Failed to init uart! Err code = %d\n", ret2);
        return 0;
    }
    Light_StatusSet(ON);
    usleep(100000);
    Light_StatusSet(OFF); 
    while (1)
    {
        // Motor_StatusSet(ON);
        // BEEP_StatusSet(ON);
        // pump_StatusSet(ON);
        // Light_StatusSet(ON);
        app_msg = malloc(sizeof(app_msg_t));
        E53_IA1_Read_Data(&data);
        smokevalue = Get_MQ2_PPM();
        // smokevalue=10.1;
        soil= Soil_moisture();
        // soil=10.65;
        //获取电池电压值
        voltage=4.076;
        bat_value=91;
        // voltage = (GetVoltage2());
        // voltage = (GetVoltage2()* 1 / 4096.0);
        // bat_value = (((GetVoltage2()-31500)*100)/8500);//((当前adc-没电adc)*100)/满电减没电的adc差  1883
        // bat_value = BGET_at_Value();//((当前adc-没电adc)*100)/满电减没电的adc差 //写个假数据90先
    //    if(bat_value>100){
    //     bat_value = 100;
    //     }
    //     else if(bat_value<0){
    //     bat_value = 0;
    //     }  
        //检测陀螺仪加速度
        E53_SC2_Read_Data();
         if( X == 0 && Y == 0 && Z == 0)
        {
            X = (int)E53_SC2_Data.Accel[0]; Y = (int)E53_SC2_Data.Accel[1]; Z = (int)E53_SC2_Data.Accel[2];
        }
        else
        {
            if (X + 100 < E53_SC2_Data.Accel[0] || X - 100 > E53_SC2_Data.Accel[0] || Y + 100 < E53_SC2_Data.Accel[1] || Y - 100 > E53_SC2_Data.Accel[1] || Z + 100 < E53_SC2_Data.Accel[2] || Z - 100 > E53_SC2_Data.Accel[2])
            { Cover_Status2 = 1;
            // BEEP_StatusSet(ON);usleep(500000);BEEP_StatusSet(OFF); 
            }
            else { Cover_Status2 = 0; }
        }
        jia_x=(int)E53_SC2_Data.Accel[0]-150;
        jia_y=(int)E53_SC2_Data.Accel[1]+125;
        jia_z=(int)E53_SC2_Data.Accel[2]-1910;
        wendu=(int)data.Temperature -4;
        //测试检测充电状态
        // GpioGetOutputVal(WIFI_IOT_GPIO_IDX_8, &charge);
        g_app_cb.charge =charge;
        //检测有无人
         //  GpioGetOutputVal(WIFI_IOT_GPIO_IDX_4, &Infrared_Status);
         g_app_cb.status =Infrared_Status;
	    //  if(Infrared_Status == 1)
        //  {Light_StatusSet(ON);}
     	//  if(Infrared_Status == 0)
	    //  {Light_StatusSet(OFF); }     

        // if((smokevalue>300)||((int)data.Humidity>100)||(wendu>35)||((int)data.Lux>1000)){ 
        // Motor_StatusSet(ON);
        // BEEP_StatusSet(ON);usleep(500000);BEEP_StatusSet(OFF); 
        // }
        // // else{Motor_StatusSet(OFF);BEEP_StatusSet(OFF);}

        if(soil>55){pump_StatusSet(ON);usleep(5000000);pump_StatusSet(OFF);
        }
        // else{pump_StatusSet(OFF);}

        if(Start ==1){
            sprintf((char *)buf,"page1.t0.txt=\"%d\"", wendu);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff);    
            sprintf((char *)buf,"page1.t1.txt=\"%5.2f\"",  data.Humidity);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff);     
            sprintf((char *)buf,"page1.t2.txt=\"%5.2f\"",  data.Lux);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff);   
            sprintf((char *)buf,"page1.t5.txt=\"%5.2f\"", smokevalue);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff);    
            sprintf((char *)buf,"page1.t8.txt=\"%5.2f\"", voltage);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff);    
            sprintf((char *)buf,"page2.t0.txt=\"%d\"",jia_x);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff); 
            sprintf((char *)buf,"page2.t1.txt=\"%d\"",jia_y);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff);
            sprintf((char *)buf,"page2.t2.txt=\"%d\"", jia_z);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff); 
            sprintf((char *)buf,"page2.t5.txt=\"%5.2f\"", bat_value);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff); 
            sprintf((char *)buf,"page2.t6.txt=\"%5.2f\"", soil);//串口屏
            HMISends((char *)buf); 
            HMISend_3bit(0xff); 

            if(g_app_cb.led==1){sprintf((char *)buf,"page1.t3.txt=\"ON\"");HMISends((char *)buf); }//串口屏
            else{sprintf((char *)buf,"page1.t3.txt=\"OFF\"");HMISends((char *)buf); }
            HMISend_3bit(0xff);          
            if(g_app_cb.motor==1){sprintf((char *)buf,"page1.t4.txt=\"ON\"");HMISends((char *)buf); }//串口屏
            else{sprintf((char *)buf,"page1.t4.txt=\"OFF\"");HMISends((char *)buf); }
            HMISend_3bit(0xff);  
            if(g_app_cb.BEEP==1){sprintf((char *)buf,"page1.t7.txt=\"ON\"");HMISends((char *)buf); }//串口屏
            else{sprintf((char *)buf,"page1.t7.txt=\"OFF\"");HMISends((char *)buf); }
            HMISend_3bit(0xff);  
            if(g_app_cb.pump==1){sprintf((char *)buf,"page2.t7.txt=\"ON\"");HMISends((char *)buf); }//串口屏
            else{sprintf((char *)buf,"page2.t7.txt=\"OFF\"");HMISends((char *)buf); }
            HMISend_3bit(0xff);  

            if(g_app_cb.status==1){sprintf((char *)buf,"page1.t6.txt=\"Intrude\"");HMISends((char *)buf); }//串口屏
            else{sprintf((char *)buf,"page1.t6.txt=\"Safe\"");HMISends((char *)buf); }
            HMISend_3bit(0xff);  
            if(g_app_cb.charge==1){sprintf((char *)buf,"page2.t4.txt=\"charging\"");HMISends((char *)buf); }//串口屏
            else{sprintf((char *)buf,"page2.t4.txt=\"uncharged\"");HMISends((char *)buf); }
            HMISend_3bit(0xff);   
            if(Cover_Status2==1){sprintf((char *)buf,"page2.t3.txt=\"Tilt\"");HMISends((char *)buf); }//串口屏
            else{sprintf((char *)buf,"page2.t3.txt=\"Level\"");HMISends((char *)buf); }
            HMISend_3bit(0xff);                   
        } 
        
        if (NULL != app_msg)
        {
            app_msg->msg_type = en_msg_report;
            app_msg->msg.report.acce_x = jia_x;
            app_msg->msg.report.acce_y = jia_y;
            app_msg->msg.report.acce_z = jia_z;            
            app_msg->msg.report.hum = (int)data.Humidity;
            app_msg->msg.report.lum = (int)data.Lux;
            app_msg->msg.report.temp = wendu;
            sprintf(app_msg->msg.report.soil,"%.1f",soil);
            sprintf(app_msg->msg.report.smokevalue,"%.3f",smokevalue);
            // sprintf(app_msg->msg.report.vol,"%.3f",voltage);//电压
            sprintf(app_msg->msg.report.bat_value,"%.1f",bat_value);//电量百分比
            if(0 != queue_push(g_app_cb.app_msg,app_msg,CONFIG_QUEUE_TIMEOUT)){
                free(app_msg);
            }
        }
        sleep(3);
    }
    return 0;
}



// static void Example_Task(void)
// {
//     // E53_IS1_Read_Data(Beep_Alarm);
//     WifiIotGpioValue Infrared_Status = {0};  //充电
//     while (1)
//     {   
//         // osEventFlagsWait(evt_id, FLAGS_MSK1, osFlagsWaitAny, osWaitForever);
//         // BEEP_StatusSet(ON);       
//         // Infrared_Status = 1;
//         // // HMISends("3366\r\n");          
//         // osDelay(500);
//         // BEEP_StatusSet(OFF);
//         // Infrared_Status = 0;

//          GpioGetOutputVal(WIFI_IOT_GPIO_IDX_4, &Infrared_Status);
//          g_app_cb.charge =Infrared_Status;
// 	     if(Infrared_Status == 1)
//          GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 1);
//      	 if(Infrared_Status == 0)
// 	     GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_2, 0);      
//          osDelay(500);

//     }
// }

static void OC_Demo(void)
{
    evt_id = osEventFlagsNew(NULL);
    if (evt_id == NULL)
    {
        printf("Falied to create EventFlags!\n");
    }
    osThreadAttr_t attr;

    attr.name = "task_main_entry";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 2048 * 6;
    attr.priority = 24;
    if (osThreadNew((osThreadFunc_t)task_main_entry, NULL, &attr) == NULL)
    {
        printf("Falied to create task_main_entry!\n");
    }

    // attr.stack_size = 2048;
    attr.stack_size = 2048 * 5;
    attr.priority = 25;
    attr.name = "task_sensor_entry";
    if (osThreadNew((osThreadFunc_t)task_sensor_entry, NULL, &attr) == NULL)
    {
        printf("Falied to create task_sensor_entry!\n");
    }

    // attr.name = "Example_Task";
    // attr.stack_size = 2048* 3;
    // attr.priority = 23;
    // if (osThreadNew((osThreadFunc_t)Example_Task, NULL, &attr) == NULL)
    // {
    //     printf("Falied to create Example_Task!\n");
    // }

}

APP_FEATURE_INIT(OC_Demo);