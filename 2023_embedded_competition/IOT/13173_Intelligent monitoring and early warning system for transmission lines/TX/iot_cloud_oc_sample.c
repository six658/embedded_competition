#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"

#include "wifi_connect.h"
#include "lwip/sockets.h"


#include "oc_mqtt.h"
#include "E53_IA1.h"
#include <math.h>

#include "wifiiot_gpio_ex.h"
#include "wifiiot_errno.h"
#include "wifiiot_adc.h"
#include "wifiiot_gpio.h"
#include "hi_time.h"
#include "wifiiot_errno.h"

#include "wifiiot_i2c.h"
#include "wifiiot_i2c_ex.h"
#include <time.h>
#include "wifiiot_uart.h"

#define MSGQUEUE_OBJECTS 16 // number of Message Queue Objects
#define UART_BUFF_SIZE_1 64
#define UART_BUFF_SIZE_2 1000


typedef struct
{ // object data type
    char *Buf;
    uint8_t Idx;
} MSGQUEUE_OBJ_t;

MSGQUEUE_OBJ_t msg;
osMessageQueueId_t mid_MsgQueue; // message queue id

#define CLIENT_ID "zy-wifi_0_0_2023070712"
#define USERNAME "zy-wifi"
#define PASSWORD "1f8c6527e28acf52f24a6fc046bfbf1089a8b003c489efc788a2fb0901737cee"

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
    int Wind_velocity;
    int Voltage;
    int Current;
    int Power;
    int Alarm;
    int Temp_01;
    int Temp_02;
    int Line_status;
    int Temp;
    int Humi;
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
    int Relay;
} app_cb_t;
static app_cb_t g_app_cb;

//应该延时了1us吧
void delay_us(int num)
{
    while(num--)
    {
        for(int i=0;i<25;i++){}
    }
}

WifiIotGpioValue inputdata={0};
WifiIotGpioValue outputdata={0};
int DHT11RstAndCheck(void)
{
    int timer = 0;
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_10,WIFI_IOT_IO_FUNC_GPIO_10_GPIO);
    IoSetPull(WIFI_IOT_IO_NAME_GPIO_10, WIFI_IOT_IO_PULL_UP);
    GpioSetDir(WIFI_IOT_GPIO_IDX_10,WIFI_IOT_GPIO_DIR_OUT);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, 0);
    osDelay(2U);
    GpioSetOutputVal(WIFI_IOT_GPIO_IDX_10, 1);
     delay_us(30);     	       //拉高20~40us  
    GpioSetDir(WIFI_IOT_GPIO_IDX_10,WIFI_IOT_GPIO_DIR_IN);
    GpioGetInputVal(WIFI_IOT_GPIO_IDX_10,&inputdata);
    int num=0;
    while(inputdata&&num<=100)
    {
        num++;
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_10,&inputdata);
    }
    if(num>100)return 0;
    while(!inputdata&&timer<=100)
    {
        timer++;
        delay_us(1);
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_10,&inputdata);
    }
 
    if (timer>100 || timer<20) //判断响应时间
    {
        return 0;
    }
    timer = 0;
    while(inputdata&&timer<=100)
    {
        timer++;
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_10,&inputdata);
        delay_us(1);
    }
    if (timer>100 || timer<20) //检测响应信号之后的高电平
    {
        return 0;
    }
    return 1;
}
 
 
// /*读取一字节数据，返回值-读到的数据*/
int DHT11ReadByte(void)
{
    uint8_t i;
    int byt = 0;
    for (i=0; i<8; i++)
    {
        GpioGetInputVal(WIFI_IOT_GPIO_IDX_10,&inputdata);
        int num=0;
        while (inputdata&&num<=100)  //等待低电平，数据位前都有50us低电平时隙
        {
            GpioGetInputVal(WIFI_IOT_GPIO_IDX_10,&inputdata);
            num++;
        }
        num=0;
        while (!inputdata&&num<=100) //等待高电平，开始传输数据位
        {
            GpioGetInputVal(WIFI_IOT_GPIO_IDX_10,&inputdata);
            num++;
        }
        num=0;
        while(inputdata&&num<=80)
        {
            GpioGetInputVal(WIFI_IOT_GPIO_IDX_10,&inputdata);
            num++;
        }
        byt <<= 1;         //因高位在前，所以左移byt，最低位补0
        if (num>30)      //将总线电平值读取到byt最低位中
        {
            byt |= 0x01;
        }
    }
 
    return byt;
}
 
// /*读取一次数据，返回值：Humi-湿度整数部分数据,Temp-温度整数部分数据；返回值: -1-失败，1-成功*/
int DHT11ReadData(int *Humi, int *Temp)
{
    //printf("access\n");
    int sta = 0;
    uint8_t i;
    int buf[5];
 
    if (DHT11RstAndCheck())         //检测响应信号
    {
        for(i=0;i<5;i++)            //读取40位数据
        {
            buf[i]=DHT11ReadByte(); //读取1字节数据
        }
        if(buf[0]+buf[1]+buf[2]+buf[3] == buf[4]) //校验成功
        {
            *Humi = buf[0];         //保存湿度整数部分数据
            *Temp = buf[2];         //保存温度整数部分数据
        }
        sta = 1;
    }
    else //响应失败返回-1
    {
        *Humi = 0xFF; //响应失败返回255
        *Temp = 0xFF; //响应失败返回255
        sta = -1;
    }
    return sta;    
}

//获取风速值函数
static float Get_Wind_velocity(void)
{
    unsigned short voltage;
    AdcRead(WIFI_IOT_ADC_CHANNEL_6, &voltage, WIFI_IOT_ADC_EQU_MODEL_8, WIFI_IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    return (float)voltage * 1.8 * 4 * 2 / 4096.0;
}

//报警系统和PLC复位初始化函数
static void Beep_Init(void)
{
    GpioInit();
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_IO_FUNC_GPIO_8_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_8, WIFI_IOT_GPIO_DIR_OUT);
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_IO_FUNC_GPIO_14_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_14, WIFI_IOT_GPIO_DIR_OUT); 
    //PLC-IO复位口初始化
    IoSetFunc(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_IO_FUNC_GPIO_0_GPIO);
    GpioSetDir(WIFI_IOT_IO_NAME_GPIO_0, WIFI_IOT_GPIO_DIR_OUT); 
}

uint8_t uart_buff[UART_BUFF_SIZE_1] = {0};
uint8_t *uart_buff_ptr = uart_buff;
//PLC模块通信函数
static void Send_Message_PLC(const char *data)
{
    //uint8_t uart_buff[UART_BUFF_SIZE] = {0};
    //uint8_t *uart_buff_ptr = uart_buff;
    WifiIotUartAttribute uart_attr = 
    {
            .baudRate = 9600,
            .dataBits = 8,
            .stopBits = 1,
            .parity = 0,
    };
    UartInit(WIFI_IOT_UART_IDX_1, &uart_attr, NULL);
    UartWrite(WIFI_IOT_UART_IDX_1, (unsigned char *)data, strlen(data));

    UartRead(WIFI_IOT_UART_IDX_1, uart_buff_ptr, UART_BUFF_SIZE_1);
    printf("Uart1 read data:%s\r\n", uart_buff_ptr);
}


static void deal_report_msg(report_t *report)
{
    oc_mqtt_profile_service_t service;
    oc_mqtt_profile_kv_t   Wind_velocity;
    oc_mqtt_profile_kv_t   Temp_01;
    oc_mqtt_profile_kv_t   Temp_02;
    oc_mqtt_profile_kv_t   Temp;
    oc_mqtt_profile_kv_t   Humi;
    oc_mqtt_profile_kv_t   Voltage;
    oc_mqtt_profile_kv_t   Current;
    oc_mqtt_profile_kv_t   Power;
    oc_mqtt_profile_kv_t   Alarm;
    oc_mqtt_profile_kv_t   Line_status;

    service.event_time = NULL;
    service.service_id = "zy-wifi";
    service.service_property = &Wind_velocity;
    service.nxt = NULL;

    Wind_velocity.key = "Wind_velocity";
    Wind_velocity.value = &report->Wind_velocity;
    Wind_velocity.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Wind_velocity.nxt = &Temp_01;

    Temp_01.key = "Temp_01";
    Temp_01.value = &report->Temp_01;
    Temp_01.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Temp_01.nxt = &Temp_02;

    Temp_02.key = "Temp_02";
    Temp_02.value = &report->Temp_02;
    Temp_02.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Temp_02.nxt = &Temp;

    Temp.key = "Temp";
    Temp.value = &report->Temp;
    Temp.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Temp.nxt = &Humi;

    Humi.key = "Humi";
    Humi.value = &report->Humi;
    Humi.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Humi.nxt = &Voltage;

    Voltage.key = "Voltage";
    Voltage.value = &report->Voltage;
    Voltage.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Voltage.nxt = &Current;

    Current.key = "Current";
    Current.value = &report->Current;
    Current.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Current.nxt = &Power;

    Power.key = "Power";
    Power.value = &report->Power;
    Power.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Power.nxt = &Alarm;

    Alarm.key = "Alarm";
    Alarm.value = &report->Alarm;
    Alarm.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Alarm.nxt = &Line_status;

    Line_status.key = "Line_status";
    Line_status.value = &report->Line_status;
    Line_status.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    Line_status.nxt = NULL;

    oc_mqtt_profile_propertyreport(USERNAME, &service);
    return;
}

void oc_cmd_rsp_cb(uint8_t *recv_data, size_t recv_size, uint8_t **resp_data, size_t *resp_size)
{
    app_msg_t *app_msg;

    int ret = 0;
    app_msg = malloc(sizeof(app_msg_t));
    app_msg->msg_type = en_msg_cmd;
    app_msg->msg.cmd.payload = (char *)recv_data;

    printf("recv data is %.*s\n", recv_size, recv_data);
    ret = osMessageQueuePut(mid_MsgQueue, &app_msg, 0U, 0U);
    if (ret != 0)
    {
        free(recv_data);
    }
    *resp_data = NULL;
    *resp_size = 0;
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
    if (0 == strcmp(cJSON_GetStringValue(obj_cmdname), "Control_line"))
    {
        obj_paras = cJSON_GetObjectItem(obj_root, "paras");
        if (NULL == obj_paras)
        {
            goto EXIT_OBJPARAS;
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "Relay");
        if (NULL == obj_para)
        {
            goto EXIT_OBJPARA;
        }
        ///< operate the LED here
        if (0 == strcmp(cJSON_GetStringValue(obj_para), "ON"))
        {
            g_app_cb.Relay = 1;
            printf("Relay On!");
        }
        else
        {
            g_app_cb.Relay = 0;
            printf("Relay Off!");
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
    Beep_Init();
    //报警系统初始关闭
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 1);//Beep
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 0);//Led
    GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_0, 1);//PLC
    uint32_t ret = WifiConnect("zytd", "12345678");

    device_info_init(CLIENT_ID, USERNAME, PASSWORD);
    oc_mqtt_init();
    oc_set_cmd_rsp_cb(oc_cmd_rsp_cb);

    while (1)
    {
        app_msg = NULL;
        (void)osMessageQueueGet(mid_MsgQueue, (void **)&app_msg, NULL, 0U);
        if (NULL != app_msg)
        {
            switch (app_msg->msg_type)
            {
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

static int task_sensor_entry(void)
{
    app_msg_t *app_msg;
    while (1)
    {
        app_msg = malloc(sizeof(app_msg_t));
        float Wind_velocity = Get_Wind_velocity();
        Wind_velocity = Wind_velocity*6 - 2.5;
        printf("Wind_velocity:%.3f m/s\n", Wind_velocity);
        int Temp = 0;
        int Humi = 0;
        DHT11ReadData(&Humi,&Temp);
        printf("temp:%d hum:%d\r\n",  Temp, Humi);
        int Alarm = 0;
        //在线路正常运行的时候出现的电流过大
        if(Wind_velocity > 6)
        {
            //本地报警系统开启
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);//Led
        }
        //导线温度异常报警
        if(Temp > 40 )
        {
            //本地报警系统开启
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 0);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 1);//Led
        }
        else
        {
            //报警系统关闭
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_8, 1);//Beep
            GpioSetOutputVal(WIFI_IOT_IO_NAME_GPIO_14, 0);//Led
        }
        float Voltage = 0;
        float Current = 0;
        float Power = 0;
        float Temp_01 = 0;
        float Temp_02 = 0;
        int Line_status = 0;
        int Realy = g_app_cb.Relay;
        int ret = 0;
        //数据编码发送到从机
        char str[4];
        sprintf(str,"%d",Realy);
        printf("data is %s\r\n",str);
        Send_Message_PLC(str);
        //接受到从机的数据，解析上传
        char str1[UART_BUFF_SIZE_1];
        sprintf(str1, "%s", uart_buff_ptr);
        ret = sscanf(str1, "%f,%f,%f,%f,%f,%d,%d", &Voltage, &Current, &Temp_01, &Temp_02, &Power, &Alarm, &Line_status);
        printf("1.ret=%d, buf1=%f, buf2=%f, buf3=%f, buf4=%f, buf5=%f, digit1=%d digit2=%d\r\n", ret, Voltage, Current, Temp_01, Temp_02, Power, Alarm, Line_status); 
        if (NULL != app_msg)
        {
            app_msg->msg_type = en_msg_report;
            app_msg->msg.report.Wind_velocity = Wind_velocity*100;
            app_msg->msg.report.Temp = Temp;
            app_msg->msg.report.Humi = Humi;
            app_msg->msg.report.Voltage = Voltage*100;
            app_msg->msg.report.Current = Current*1000;
            app_msg->msg.report.Power = Power;
            app_msg->msg.report.Temp_01 = Temp_01;
            app_msg->msg.report.Temp_02 = Temp_02;
            app_msg->msg.report.Line_status = Line_status;
            app_msg->msg.report.Alarm =  Alarm;
            if (0 != osMessageQueuePut(mid_MsgQueue, &app_msg, 0U, 0U))
            {
                free(app_msg);
            }
        }   
        sleep(2);
    }
    return 0;
}

static void OC_Demo(void)
{
    mid_MsgQueue = osMessageQueueNew(MSGQUEUE_OBJECTS, 10, NULL);
    if (mid_MsgQueue == NULL)
    {
        printf("Falied to create Message Queue!\n");
    }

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
    attr.stack_size = 10240;
    attr.priority = 25;
    attr.name = "task_sensor_entry";
    if (osThreadNew((osThreadFunc_t)task_sensor_entry, NULL, &attr) == NULL)
    {
        printf("Falied to create task_sensor_entry!\n");
    }
}

APP_FEATURE_INIT(OC_Demo);