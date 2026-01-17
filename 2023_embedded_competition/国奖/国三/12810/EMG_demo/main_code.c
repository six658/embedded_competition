#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <math.h>
#include <stdint.h>

#include "cmsis_os2.h"
#include "ohos_init.h"
#include "lwip/sockets.h"
#include "wifi_connect.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_adc.h"
#include "hi_adc.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "hi_errno.h"
#include "hi_i2c.h"
#include "oled_ssd1306.h"

#include "E53_IA1.h"
#include "oc_mqtt.h"
#include "emg.h"
#include "mathax.h"


#define MSGQUEUE_COUNT 16 // number of Message Queue Objects
#define MSGQUEUE_SIZE 10
#define CLOUD_TASK_STACK_SIZE (1024 * 10)
#define CLOUD_TASK_PRIO 24
#define SENSOR_TASK_STACK_SIZE (1024 * 2)
#define SENSOR_TASK_PRIO 25
#define TASK_DELAY_3S 3

#define w 10//每帧长度
#define inc 10//每次位移
#define IEMGlow 0.026//肌电信号积分值0.026
#define IEMGhigh 0.0416//0.0416
#define ZCRlow 2000//过零点最小值
#define minlen 10//活动段最小帧数
#define minsilence 7//活动段中非活动段的最大帧数
#define maxcodata 1000//每次活动最大量

#define IOT_I2C_IDX_BAUDRATE (400 * 1000)
#define CW2015_I2C_IDX 0
#define IOT_PWM_PORT_PWM3   3
#define CW2015_READ_ADDR     (0xC5)
#define CW2015_WRITE_ADDR    (0xC4)
#define WRITELEN  2
#define CW2015_HIGHT_REGISTER 0x02
#define CW2015_LOW_REGISTER   0x03
#define CW2015_WAKE_REGISTER  0x0A
#define DELYA_US20            20

#define CLIENT_ID "64ae60e2b84c1334befacecd_9829302911_0_0_2023071716"
#define USERNAME "64ae60e2b84c1334befacecd_9829302911"
#define PASSWORD "d5ff5cf8de9ed8d0ff08f975adf6a9c4678750455445e95b42933b636a8af83e"

SAMPLE_FREQUENCY sampleRate = SAMPLE_FREQ_1000HZ;
NOTCH_FREQUENCY humFreq = NOTCH_FREQ_50HZ;

static int ActiveCNT=0;//检测到的活动个数
static int StandActivCNT=0;//标准活动的个数
static float StandTEMG=20;
static int flag11=1;

uint32_t Cw20_WriteRead(uint8_t reg_high_8bit_cmd, uint8_t send_len, uint8_t read_len)
{
    uint32_t status = 0;
    uint32_t ret = 0;
    uint8_t recvData[888] = { 0 };
    hi_i2c_data i2c_write_cmd_addr = { 0 };
    uint8_t send_user_cmd[1] = {reg_high_8bit_cmd};
    memset(recvData, 0x0, sizeof(recvData));
    i2c_write_cmd_addr.send_buf = send_user_cmd;
    i2c_write_cmd_addr.send_len = send_len;

    i2c_write_cmd_addr.receive_buf = recvData;
    i2c_write_cmd_addr.receive_len = read_len;

    status = hi_i2c_writeread(CW2015_I2C_IDX, CW2015_READ_ADDR, &i2c_write_cmd_addr);
    if (status != IOT_SUCCESS) {
        printf("I2cRead() failed, %0X!\n", status);
        return status;
    }
    ret = recvData[0];
    return ret;
}

uint32_t Cw20_Write(uint8_t addr, uint8_t writedata, uint32_t buffLen)
{
    uint8_t buffer[2] = {addr, writedata};
    uint32_t retval = IoTI2cWrite(CW2015_I2C_IDX, CW2015_WRITE_ADDR, buffer, buffLen);
    if (retval != IOT_SUCCESS) {
        printf("IoTI2cWrite(%02X) failed, %0X!\n", buffer[0], retval);
        return retval;
    }
    printf("IoTI2cWrite(%02X)\r\n", buffer[0]);
    return IOT_SUCCESS;
}

void FunKeyTask(void)
{
    // 获取实时的按键状态
    GetFunKeyState();
}

static int g_buttonState = 0;
static void OnFuncKeyPressed(char *arg)
{
    (void) arg;
    g_buttonState = 1;
}

static int mode=1;
void GetFunKeyState(void)
{
    while (1) {
        if (g_buttonState == 1) {
            ActiveCNT=0;
        StandActivCNT=0;
            g_buttonState = 0;
            if(mode==1){
                mode=2;
                StandTEMG=12;
                printf("mode:%d\n",mode);
            }
            else if(mode==2){
                mode=3;
                StandTEMG==31;
                printf("mode:%d\n",mode);
            }
            else{
                mode=1;
                StandTEMG=20;
                printf("mode:%d\n",mode);
            }
        }
        usleep(20000);
    }
}

void CW2015Init(void)
{
    /*
     * 初始化I2C设备0，并指定波特率为400k
     * Initialize I2C device 0 and specify the baud rate as 400k
     */
    IoTI2cInit(CW2015_I2C_IDX, IOT_I2C_IDX_BAUDRATE);
    /*
     * 设置I2C设备0的波特率为400k
     * Set the baud rate of I2C device 0 to 400k
     */
    IoTI2cSetBaudrate(CW2015_I2C_IDX, IOT_I2C_IDX_BAUDRATE);
    /*
     * 设置GPIO13的管脚复用关系为I2C0_SDA
     * Set the pin reuse relationship of GPIO13 to I2C0_ SDA
     */
    IoSetFunc(IOT_IO_NAME_GPIO_13, IOT_IO_FUNC_GPIO_13_I2C0_SDA);
    /*
     * 设置GPIO14的管脚复用关系为I2C0_SCL
     * Set the pin reuse relationship of GPIO14 to I2C0_ SCL
     */
    IoSetFunc(IOT_IO_NAME_GPIO_14, IOT_IO_FUNC_GPIO_14_I2C0_SCL);
    /* 使电量检测模块从sleep mode变为wake up mode,0x00代表唤醒,0x11代表沉睡,2代表2bit控制 */
    /* Change the power detection module from sleep mode to wake up mode. */
    /* 0x00 represents wake-up, 0x11 represents deep sleep, and 2 bit control */
    Cw20_Write(CW2015_WAKE_REGISTER, 0x00, 2);

    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_11, IOT_GPIO_DIR_IN);
    IoSetPull(IOT_IO_NAME_GPIO_11,1);
    IoTGpioRegisterIsrFunc(IOT_IO_NAME_GPIO_11, IOT_INT_TYPE_EDGE,IOT_GPIO_EDGE_FALL_LEVEL_LOW, OnFuncKeyPressed, NULL);
}

static void CW2015Task(void)
{
    static char line[32] = {0};
    static char line1[32] = {0};
    static char line2[32] = {0};
    static char line3[32] = {0};
    static char line4[32] = {0};
    static char line5[32] = {0};
    static char line6[32] = {0};   
    float voltage = 0.0;
    int activecounter=0;
    CW2015Init();
    OledInit();
    OledFillScreen(0);
    while (1) {
   
       /* int ret = snprintf(line, sizeof(line), "voltage: %.2f", voltage);
        if (ret != 13) { // 需要显示的字符串长度为13，The length of the string to be displayed is 13
            printf("GetVoltage failed\r\n");
        }
        /* 在OLED屏幕的第20列5行显示1行 */
        /* Display 1 row in the 20th column and 5 rows of OLED screen */
        /*OledShowString(20, 1, line, 1);
        usleep(DELYA_US20);*/
        if(mode==1){
           int ret=snprintf(line1,sizeof(line1),"mode:BendUp");
           OledShowString(20,1,line1,1);
        }
        else if(mode==2){
           int ret=snprintf(line2,sizeof(line2),"mode:SideUp");
           OledShowString(20,1,line2,1);
        }
        else if(mode==3){
           int ret=snprintf(line3,sizeof(line3),"mode:Rowing");
           OledShowString(20,1,line3,1);
        }
        snprintf(line4,sizeof(line4),"activeCnt: %d",ActiveCNT);
        OledShowString(20,3,line4,1);

        snprintf(line5,sizeof(line5),"stdardCnt: %d",StandActivCNT);
        OledShowString(20,5,line5,1);
        
        if(flag11==1){
        snprintf(line6,sizeof(line6),"ISstdard?:Yes");
        OledShowString(20,7,line6,1);
        }
        else{
         snprintf(line6,sizeof(line6),"ISstdard?:No!");
        OledShowString(20,7,line6,1);
        }
        
        usleep(DELYA_US20);
    }
}

static void adcInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_5);
    IoSetFunc(IOT_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_5, IOT_GPIO_DIR_IN);
    EMGflitersinit(sampleRate, humFreq);
}

static float GetadcData(IotAdcChannelIndex idx)
{
    unsigned short data = 0;
    int ret = 0;
    ret = AdcRead(idx, &data, IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, 0xff);
    if (ret != IOT_SUCCESS) {
        printf("hi_adc_read failed\n");
    }
    return (float)data;
}

//判断活动是否标准

static float result[maxcodata]={0};
static int flag=0;
static int status = 0;//状态
static int counter = 0;//活动段计数
static int silence = 0; //非活动段计数
//检测活动段
static void DecActive(float iemg,float zcr,float data[])
{
        if (status==0||status == 1) {
			if (iemg > IEMGhigh) {
				status = 2;
				counter = counter + 1;
				silence = 0;
                ConectArry(data,result,counter+silence);
			}
			else if (iemg > IEMGlow || zcr > ZCRlow) {
				status = 1;
				counter = counter + 1;
                ConectArry(data,result,counter+silence);
				//emgbegin = (emgbegin<i)? emgbegin : i;
			}
			else {
				status = 0; 
			    counter = 0;
                zero(result);
                }
	    }
	    else if (status == 2) {
			if (iemg > IEMGlow || zcr > ZCRlow) {
				counter = counter + 1;
                ConectArry(data,result,counter+silence);
			}
			else if (silence < minsilence-1) {
				silence = silence + 1;
                ConectArry(data,result,counter+silence);
			}
			else if (counter >= minlen) {
				status = 3;
			}
			else {
				status = 0;
                silence=0;
                counter=0;
			}
		}
		else if(status==3){
			status = 0;
            flag=1;
		}
	
}

typedef struct { // object data type
    char *Buf;
    uint8_t Idx;
} MSGQUEUE_OBJ_t;

MSGQUEUE_OBJ_t msg;
osMessageQueueId_t mid_MsgQueue; // message queue id
typedef enum {
    en_msg_cmd = 0,
    en_msg_report,
} en_msg_type_t;

typedef struct {
    char *request_id;
    char *payload;
} cmd_t;

typedef struct {
    int lum;
    int temp;
    int hum;
} report_t;


typedef struct {
    en_msg_type_t msg_type;
    union {
        cmd_t cmd;
        report_t report;
    } msg;
} app_msg_t;

typedef struct {
    int connected;
    int led;
    int motor;
} app_cb_t;
static app_cb_t g_app_cb;

static void ReportMsg(report_t *report)
{
    oc_mqtt_profile_service_t service;
    oc_mqtt_profile_kv_t temperature;
    oc_mqtt_profile_kv_t humidity;
    oc_mqtt_profile_kv_t luminance;
    oc_mqtt_profile_kv_t led;
    oc_mqtt_profile_kv_t motor;

    service.event_time = NULL;
    service.service_id = "EMG";
    service.service_property = &temperature;
    service.nxt = NULL;

    temperature.key = "ActiveCNT";
    temperature.value = &report->temp;
    temperature.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    temperature.nxt = &humidity;

    humidity.key = "StandActivCNT";
    humidity.value = &report->hum;
    humidity.type = EN_OC_MQTT_PROFILE_VALUE_INT;
    humidity.nxt = &luminance;

    luminance.key = "ISstandard";
    luminance.value = (flag11==1)?"YES":"NO";
    luminance.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    luminance.nxt = NULL;

    /*led.key = "LightStatus";
    led.value = g_app_cb.led ? "ON" : "OFF";
    led.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    led.nxt = &motor;

    motor.key = "MotorStatus";
    motor.value = g_app_cb.motor ? "ON" : "OFF";
    motor.type = EN_OC_MQTT_PROFILE_VALUE_STRING;
    motor.nxt = NULL;*/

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
    if (ret != 0) {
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
    if (obj_root == NULL) {
        oc_cmdresp(cmd, cmdret);
    }

    obj_cmdname = cJSON_GetObjectItem(obj_root, "command_name");
    if (obj_cmdname == NULL) {
        cJSON_Delete(obj_root);
    }
    if (strcmp(cJSON_GetStringValue(obj_cmdname), "EMG_Typeselect") == 0) {
        obj_paras = cJSON_GetObjectItem(obj_root, "paras");
        if (obj_paras == NULL) {
            cJSON_Delete(obj_root);
        }
        obj_para = cJSON_GetObjectItem(obj_paras, "Type");
        if (obj_para == NULL) {
            cJSON_Delete(obj_root);
        }
        ///< operate the LED here
        if (strcmp(cJSON_GetStringValue(obj_para), "Standingbent") == 0) {
            StandTEMG=15;
            ActiveCNT=0;StandActivCNT=0;
            printf("Type:Standingbent!");
        }
        else if (strcmp(cJSON_GetStringValue(obj_para), "Sideflatlift") == 0){
            StandTEMG=15;
            ActiveCNT=0;StandActivCNT=0;
            printf("Type:Sideflatlift");
        }
        else if (strcmp(cJSON_GetStringValue(obj_para), "Rowing") == 0){
            StandTEMG=15;
            ActiveCNT=0;StandActivCNT=0;
            printf("Rowing");
        }

        cmdret = 0;
    } 

    cJSON_Delete(obj_root);
}

static void adcTask(void)
{
    float voltage;//模拟信号的值
    float dataAfterFilter;///滤波后信号
    float envlope;///包络线
    static int Threshold=3000;//噪声阈值
    static int n=0;//采集点
    static float data[10];//采集数据
    static float iemg=0;//肌电积分值
    static float zcr=0;// 过零点

    static float sumiemg=0;

    adcInit();

    while (1) {
        voltage=GetadcData(IOT_ADC_CHANNEL_2);//读取模拟信号
        
        dataAfterFilter = EMGflitersupdata(voltage);//滤波
        envlope=(dataAfterFilter)*(dataAfterFilter);//包络
        envlope=(envlope>Threshold)?envlope:0;//去噪
        //printf("%0.1f\n",envlope);
        data[n]=envlope/30000;//归一化
        iemg+=data[n];
        if(n<9){ zcr+=data[n+1]-data[n];}
        n=n+1;
        if(n==9){
            n=0;
            sumiemg=sumiemg+iemg;
            DecActive(iemg,zcr,data);
            if(flag==1){
                ActiveCNT++;
                  printf("ActiveCNT:%d\n",ActiveCNT);
                
                if(sumiemg>StandTEMG){
                    StandActivCNT++;
                    flag11=1;
                }else{
                    flag11=2;
                }
                //FEA=Featurextr(result,10*(silence+counter)); 
                /*printf("%f,%f,%f\n",FEA.EMG_IEMG,FEA.EMG_STD,FEA.EMG_MPF);
                int ret=Isstandard((counter+silence), FEA.EMG_IEMG,FEA.EMG_STD,FEA.EMG_MPF);
                if(ret==1){
                    StandActivCNT++;
                }*/
                silence=0;
                counter=0;
                flag=0;
                  printf("NO.%d sumiemg:%0.2f\n",ActiveCNT,sumiemg);
                sumiemg=0;
            }
            
           //printf("iemg:%f\n",iemg);
             printf("counter:%d,silence:%d\n",counter,silence);

           iemg=0;
           zcr=0;
            
        }

        
        usleep(500); // wait 500 us
        //TaskMsleep(1000);
    }
}

static int CloudMainTaskEntry(void)
{
    app_msg_t *app_msg;

    uint32_t ret = WifiConnect("华为畅享20 Plus 5G", "9829302910.w");

    device_info_init(CLIENT_ID, USERNAME, PASSWORD);
    oc_mqtt_init();
    oc_set_cmd_rsp_cb(MsgRcvCallback);

    while (1) {
        app_msg = NULL;
        (void)osMessageQueueGet(mid_MsgQueue, (void **)&app_msg, NULL, 0U);
        if (app_msg != NULL) {
            switch (app_msg->msg_type) {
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
    }
    return 0;
}

static int SensorTaskEntry(void)
{
    int ret;
    app_msg_t *app_msg;
    
    while (1) {

        app_msg = malloc(sizeof(app_msg_t));
        //printf("SENSOR:lum:%.2f temp:%.2f hum:%.2f\r\n", data.Lux, data.Temperature, data.Humidity);
        if (app_msg != NULL) {
            app_msg->msg_type = en_msg_report;
            app_msg->msg.report.temp = ActiveCNT;
            app_msg->msg.report.hum = StandActivCNT;
            if (osMessageQueuePut(mid_MsgQueue, &app_msg, 0U, 0U) != 0) {
                free(app_msg);
            }
        }
        sleep(TASK_DELAY_3S);
    }
    return 0;
 
}

static void IotMainTaskEntry(void)
{
    mid_MsgQueue = osMessageQueueNew(MSGQUEUE_COUNT, MSGQUEUE_SIZE, NULL);
    if (mid_MsgQueue == NULL) {
        printf("Failed to create Message Queue!\n");
    }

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
    attr.name = "adcTask";
    attr.stack_size = 5 * 1024; // 堆栈大小5*1024，stack size 5*1024
    //attr.priority = osPriorityNormal;
    if (osThreadNew((osThreadFunc_t)adcTask, NULL, &attr) == NULL) {
        printf("[LSM6DSTask] Failed to create LSM6DSTask!\n");
    }
    attr.name = "CW2015Task";
    if (osThreadNew((osThreadFunc_t)CW2015Task, NULL, &attr) == NULL) {
        printf("[CW2015Task] Failed to create CW2015TaskSampleTask!\n");
    }
    attr.name = "FunKeyTask";
    if (osThreadNew((osThreadFunc_t)FunKeyTask, NULL, &attr) == NULL) {
          printf("[CW2015Task] Failed to create CW2015TaskSampleTask!\n");
    }
               
}

APP_FEATURE_INIT(IotMainTaskEntry);