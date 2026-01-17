#include "hi_io.h"
#include <cJSON.h>
#include <stdio.h>
#include <hi_mux.h>
#include <stdint.h>
#include <hi_mem.h>
#include <unistd.h>
#include <string.h>
#include "hi_i2c.h"
#include "iot_pwm.h"
#include "iot_adc.h"
#include <hi_uart.h>
#include <hi_task.h>
#include "iot_log.h"
#include <hi_gpio.h>
#include <iot_uart.h>
#include "iot_i2c.h"
#include "iot_main.h"
#include "iot_gpio.h"
#include <hi_stdlib.h>
#include "ohos_init.h"
#include "iot_errno.h"
#include "cmsis_os2.h"
#include "iot_config.h"
#include "hi_wifi_api.h"
#include "iot_profile.h"
#include "iot_gpio_ex.h"
#include "oled_ssd1306.h"
#include "iot_watchdog.h"
#include <app_demo_uart.h>
#include <hi_types_base.h>
#include <hi_early_debug.h>
#include "wifi_connecter.h"
#include "hisignalling_protocol.h"

#include "aht10_BH1750.h"

#include "uart_control.h"

#include "pid.h"

#include "pwm.h"
#include "AHT10.h"
int b=0;    //判断AI视觉模块传送的植株病症信息
int a=1;    //判断是否开启设备
int flag=0;
double setlux=150;
double settemp=28;
#define TAKE_THE_INITIATIVE_TO_REPORT   //执行上报任务
#define CN_COMMADN_INDEX          "commands/request_id="
#define DEVICE_STATE              "device"
#define FLAG_STATE              "warning"
#define LIGHT_STATE               "light"
#define TEMPERATURE_STATE         "temperature"
#define DEVICE_STATE_ON_STATE     "1"
#define DEVICE_STATE_OFF_STATE    "0"
osSemaphoreId_t signal1;    //信号令牌1
osSemaphoreId_t signal2;    //信号令牌2
unsigned char uartReadBuff[8] = {36, 24, 66, 78, 43, 23, 156, 35};

/************配置cJCON*************/
static void *cJsonMalloc(size_t sz)
{
    return hi_malloc(0, sz);
}

static void cJsonFree(const char *p)
{
    hi_free(0, p);
}

void cJsonInit(void)
{
    cJSON_Hooks  hooks;
    hooks.malloc_fn = cJsonMalloc;
    hooks.free_fn = cJsonFree;
    cJSON_InitHooks(&hooks);

    return;
}

/************uart通信*************/
UartDefConfig uartDefConfig = {0};

/*初始化复用GPIO5、GPIO6为通信RXD、TXD*/
static void Uart1GpioCOnfig(void)
{
    IoSetFunc(HI_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_UART1_TXD);
    IoSetFunc(HI_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_UART1_RXD);
}

int SetUartRecvFlag(UartRecvDef def)
{
    if (def == UART_RECV_TRUE) {
        uartDefConfig.g_uartReceiveFlag = HI_TRUE;
    } else {
        uartDefConfig.g_uartReceiveFlag = HI_FALSE;
    }
    
    return uartDefConfig.g_uartReceiveFlag;
}

int GetUartConfig(UartDefType type)
{
    int receive = 0;

    switch (type) {
        case UART_RECEIVE_FLAG:
            receive = uartDefConfig.g_uartReceiveFlag;
            break;
        case UART_RECVIVE_LEN:
            receive = uartDefConfig.g_uartLen;
            break;
        default:
            break;
    }
    return receive;
}

void ResetUartReceiveMsg(void)
{
    (void)memset_s(uartDefConfig.g_receiveUartBuff, sizeof(uartDefConfig.g_receiveUartBuff),
        0x0, sizeof(uartDefConfig.g_receiveUartBuff));
}

unsigned char *GetUartReceiveMsg(void)
{
    return uartDefConfig.g_receiveUartBuff;
}

static hi_void *UartDemoTask(char *param)
{
    hi_u8 uartBuff[UART_BUFF_SIZE] = {0};
    hi_unref_param(param);
    printf("Initialize uart demo successfully, please enter some datas via DEMO_UART_NUM port...\n");
    Uart1GpioCOnfig();
    for (;;) {
        uartDefConfig.g_uartLen = IoTUartRead(DEMO_UART_NUM, uartBuff, UART_BUFF_SIZE);
        if ((uartDefConfig.g_uartLen > 0) && (uartBuff[0] == 0xaa) && (uartBuff[1] == 0x55)) {
            if (GetUartConfig(UART_RECEIVE_FLAG) == HI_FALSE) {
                (void)memcpy_s(uartDefConfig.g_receiveUartBuff, uartDefConfig.g_uartLen,
                    uartBuff, uartDefConfig.g_uartLen);
                (void)SetUartRecvFlag(UART_RECV_TRUE);
            }
        }
        TaskMsleep(20); /* 20:sleep 20ms */
    }
    return HI_NULL;
}

hi_u8   g_sendUartBuff[UART_BUFF_SIZE];
UartDefConfig recConfig  = {0};

/* Log level look up table */
static const char *hisignallingLevelNames[] = {
    "TRACE",
    "DEBUG",
    "INFO",
    "WARN",
    "ERROR",
    "FATAL"
};
/* get hisignaling log level */
const char *HisignallingLevelNum (HisignallingLogType hisignallingLevel)
{
    if (hisignallingLevel >= HISIGNALLING_LEVEL_MAX) {
        return "NULL";
    } else {
        return hisignallingLevelNames[hisignallingLevel];
    }
}
#define RIGHT_MOVE_8_BIT (8)
#define RIGHT_MOVE_16_BIT (16)
#define RIGHT_MOVE_24_BIT (24)
/* hisignal Hi3861 message package */
static hi_u32 HisignallingDataPackage(HisignallingProtocalType *buf, hi_u32 len, hi_u8 *hisignallingDataBuf)
{
    hi_u32 crcCheckSend = 0;
    hi_u32 packageLen = 0;

    memcpy_s(hisignallingDataBuf, HISGNALLING_MSG_FRAME_HEADER_LEN,
        buf->frameHeader, HISGNALLING_MSG_FRAME_HEADER_LEN);
    memcpy_s(&hisignallingDataBuf[HISGNALLING_MSG_FRAME_HEADER_LEN],
        len, buf->hisignallingMsgBuf, len);
    memcpy_s(&hisignallingDataBuf[HISGNALLING_MSG_FRAME_HEADER_LEN + len],
        HISIGNALLING_MSG_HEADER_LEN, &(buf->endOfFrame), HISIGNALLING_MSG_HEADER_LEN);
    hisignallingDataBuf[len + HISIGNALLING_MSG_HEADER_TAIL_LEN] =
        (hi_u8) ((crcCheckSend & 0xff000000)>>RIGHT_MOVE_24_BIT);
    hisignallingDataBuf[len + HISIGNALLING_MSG_HEADER_TAIL_LEN + 1] = /* 1: addr offset */
        (hi_u8) ((crcCheckSend & 0x00ff0000)>>RIGHT_MOVE_16_BIT);
    hisignallingDataBuf[len + HISIGNALLING_MSG_HEADER_TAIL_LEN + 2] = /* 2: addr offset */
        (hi_u8) ((crcCheckSend & 0x0000ff00)>>RIGHT_MOVE_8_BIT);
    hisignallingDataBuf[len + HISIGNALLING_MSG_HEADER_TAIL_LEN + 3] = /* 3: addr offset */
        (hi_u8)crcCheckSend;
    packageLen = len + HISIGNALLING_MSG_HEADER_TAIL_LEN + HISGNALLING_MSG_CRC32_LEN;
    return packageLen;
}

/* hisignal Hi3861 message recevice */
HisignallingErrorType HisignallingMsgReceive(hi_u8 *buf, hi_u32 len)
{
    IoTProfileService service;
    IoTProfileKV property;

    hi_u32 crcCheckReceived = 0;
    unsigned char testBuff[7] = {0xaa, 0x55, 0x0, 0x2, 0x0, 0x8, 0xff};
    if (buf == HI_NULL && len > 0) {
        HISIGNALLING_LOG_FATAL("received buf is null");
        return HISGNALLING_RET_VAL_MAX;
    }

    /* 输出回显收到的数据 */
    if ((buf[0] == HISIGNALLING_MSG_FRAME_HEADER_1) && (buf[1] == HISIGNALLING_MSG_FRAME_HEADER_2)&& (buf[7] == 0xff)) 
    {
        for (int i = 0; i < 8; i++) {
            printf("%d\r\n", buf[i]);
            HISIGNALLING_LOG_INFO("0x%x\r\n", buf[i]);
            if(buf[6]==2)
            {
                b=1;
            }else if(buf[6]==3)
            {
                b=2;
            }else if(buf[6]==4)
            {
                b=3;
            }
        }
    }

    return HISIGNALLING_RET_VAL_CORRECT;
}
/* hisignal Hi3861 message send */
hi_u32 HisignallingMsgSend(char *buf, hi_u32 dataLen)
{
    HisignallingProtocalType hisignallingMsg = {0};
    hi_u8 hisignallingSendBuf[HISIGNALLING_MSG_BUFF_LEN] = {0};
    hi_u32 hisignallingPackageLen = 0;
    hi_u32 writeDataLen = 0;

    hisignallingMsg.frameHeader[0]= HISIGNALLING_MSG_FRAME_HEADER_1;
    hisignallingMsg.frameHeader[1]= HISIGNALLING_MSG_FRAME_HEADER_2;
    (void)memcpy_s(hisignallingMsg.hisignallingMsgBuf, dataLen, buf, dataLen);
    hisignallingMsg.endOfFrame = HISIGNALLING_MSG_FRAME_TAIL;

    hisignallingPackageLen = HisignallingDataPackage(&hisignallingMsg, dataLen, hisignallingSendBuf);
    if (!hisignallingPackageLen) {
        HISIGNALLING_LOG_ERROR("hisignaling_data_package failed\r\n");
        return HI_ERR_FAILURE;
    }
    if (*hisignallingSendBuf == NULL) {
        HISIGNALLING_LOG_ERROR("hisignal send buf is null!\r\n");
        return HI_ERR_FAILURE;
    }
    writeDataLen = IoTUartWrite(HI_UART_IDX_1, hisignallingSendBuf, hisignallingPackageLen);
    if (!writeDataLen) {
        HISIGNALLING_LOG_ERROR("hi_uart_write failed\r\n");
        return HI_ERR_FAILURE;
    }
    return HI_ERR_SUCCESS;
}

int SetUartReceiveFlag(void)
{
    return recConfig.g_uartReceiveFlag;
}

hi_void *HisignallingMsgHandle(char *param)
{
    unsigned char *recBuff = NULL;
    Uart1GpioCOnfig();

    while (1) {
        (void)memset_s(g_sendUartBuff, sizeof(g_sendUartBuff) / sizeof(g_sendUartBuff[0]),
            0x0, sizeof(g_sendUartBuff)/sizeof(g_sendUartBuff[0]));
        if (GetUartConfig(UART_RECEIVE_FLAG) == HI_TRUE) {
            /* 接收数据 */
            HisignallingMsgReceive(GetUartReceiveMsg(), GetUartConfig(UART_RECVIVE_LEN));
            (void)SetUartRecvFlag(UART_RECV_FALSE);
            ResetUartReceiveMsg();
        }
        TaskMsleep(HISGNALLING_FREE_TASK_TIME);
    }
}


/* CPU Sleep time Set */
unsigned int TaskMsleep1(unsigned int ms)
{
    if (ms <= 0) {
        return HI_ERR_FAILURE;
    }
    return hi_sleep((hi_u32)ms);
}


// < this is the callback function, set to the mqtt, and if any messages come, it will be called (这是回调函数，设置为mqtt，如果出现任何消息，将调用它)
// < The payload here is the json string (这里的有效负载是json字符串)

static void DemoMsgRcvCallBack(int qos, const char *topic, const char *payload)
{
    IOT_LOG_DEBUG("RCVMSG:QOS:%d TOPIC:%s PAYLOAD:%s\r\n", qos, topic, payload);
    //云端下发命令后，板端的操作处理 
    if (strstr(payload, DEVICE_STATE) != NULL) {
        if (strstr(payload, DEVICE_STATE_OFF_STATE) != NULL) {
            a=0;
        } else {
            a=1;
        }
    }

    if (strstr(payload, FLAG_STATE) != NULL) {
        if (strstr(payload, "0") != NULL) {
            flag=0;
        } else {
            flag=1;
        }
    }

    if (strstr(payload, TEMPERATURE_STATE) != NULL) {
        if (strstr(payload, "28") != NULL) {
            settemp = 28;
        } 
        else if (strstr(payload, "30") != NULL)
        {
            settemp = 30;
        }
        else if (strstr(payload, "25") != NULL)
        {
            settemp = 25;
        }
        else if (strstr(payload, "20") != NULL)
        {
            settemp = 20;
        }
        else if (strstr(payload, "35") != NULL)
        {
            settemp = 35;
        }
        else if (strstr(payload, "32") != NULL)
        {
            settemp = 32;
        }
        else if (strstr(payload, "36") != NULL)
        {
            settemp = 36;
        }
        else if (strstr(payload, "40") != NULL)
        {
            settemp = 40;
        }
    }

    if (strstr(payload, LIGHT_STATE) != NULL) {
        if (strstr(payload, "100") != NULL) {
            setlux = 100;
        } 
        else if (strstr(payload, "500") != NULL)
        {
            setlux = 500;
        }
        else if (strstr(payload, "300") != NULL)
        {
            setlux = 300;
        }
        else if (strstr(payload, "800") != NULL)
        {
            setlux = 800;
        }
        else if (strstr(payload, "1000") != NULL)
        {
            setlux = 1000;
        }
        else if (strstr(payload, "1500") != NULL)
        {
            setlux = 800;
        }
        else if (strstr(payload, "2000") != NULL)
        {
            setlux = 60;
        }
        
    }
    return HI_NULL;


   /* if (strstr(payload, LIGHT_STATE) != NULL) {
        if (strstr(payload, "0") != NULL) {
            setlux=0;
        } else {
            setlux=1;
        }
    }
    return HI_NULL;*/
}

void AHT10_I2Cinit(void)
{
    uint32_t retval = 0;
    hi_io_set_func(HI_IO_NAME_GPIO_0, HI_IO_FUNC_GPIO_0_I2C1_SDA);
    hi_io_set_func(HI_IO_NAME_GPIO_1, HI_IO_FUNC_GPIO_1_I2C1_SCL);
    hi_i2c_init(HI_I2C_IDX_1, 400*1000);
}

/* publish sample 发布例程*/
hi_void IotPublishSample(void)
{

    uint32_t retval = 0;
    int state=0;
    float temp = 0.0, humi = 0.0, light = 0.0, lux = 0.0;
    unsigned short humidityStr[4] = {0};
    unsigned short temperatureStr[4] = {0};
    unsigned short lightStr[5] = {0};

    I2CTask(&temp, &humi, &light);

    lux = light;

    pidpwm1(lux, temp, humi);

    IoTProfileService service;
    IoTProfileKV property0;
    IoTProfileKV property;
    IoTProfileKV property2;
    IoTProfileKV property3;
    IoTProfileKV property4;
    
    /* the data of temperature */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "temperature";
    property.iValue = (int)temp;

    (void*)FlaotToString(temp, temperatureStr);
    OledShowString(50,2,temperatureStr,1);

    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

     /* the data of humidity */
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_INT;
    property.key = "humidity";
    property.iValue = (int)humi;

    (void*)FlaotToString(humi, humidityStr);
    OledShowString(50,3,humidityStr,1);

    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

     /* the data of light_intensity */
    memset_s(&property0, sizeof(property0), 0, sizeof(property0));
    property0.type = EN_IOT_DATATYPE_INT;
    property0.key = "light_intensity";
    property0.iValue = (int)light;

    (void*)FlaotToString(light, lightStr);
    OledShowString(50,4,lightStr,1);

    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property0;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    //report the state of plant
    memset_s(&property4, sizeof(property4), 0, sizeof(property4));
    property4.type = EN_IOT_DATATYPE_STRING;
    property4.key = "plant_status";
    if(b==0)
    {
        property4.value = "health";
    }else if(b==1)
    {
        property4.value = "type1 ";
    }else if(b==2)
    {
        property4.value = "type2 ";
    }else if(b==3)
    {
        property4.value = "type3 ";
    }

    OledShowString(55,7,property4.value,1);

    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property4;
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

}

// < this is the demo main task entry,here we will set the wifi/cjson/mqtt ready and
// < wait if any work to do in the while
void DemoEntryTask(void)
{
    /* 主动上报 */
#ifdef TAKE_THE_INITIATIVE_TO_REPORT
        /* 用户可以在这调用发布函数进行发布，需要用户自己写调用函数 */
    IotPublishSample(); // 发布例程
#endif
    TaskMsleep1(1000);
    return NULL;
}


static hi_void *DemoEntry(const char *arg)
{
    IoTProfileService service;
    IoTProfileKV property;

    WifiStaReadyWait();
    cJsonInit();
    IoTMain();
    while (1) 
    {

    /* 云端下发回调 */
    IoTSetMsgCallback(DemoMsgRcvCallBack);
    // 获取信号量令牌
    osSemaphoreAcquire(signal1, osWaitForever);

    //report the state of device
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property;
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "device";
    property.value = "ON";
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    DemoEntryTask();

    if(a==0)
    {
        osSemaphoreRelease(signal2);
    }else
    {
        osSemaphoreRelease(signal1);
    } 
    TaskMsleep1(1000);  

    }
}

void Task(const char *arg)
{
    (void)arg;
    IoTProfileService service;
    IoTProfileKV property;

    while (1) 
    {
    // 获取信号量令牌
    osSemaphoreAcquire(signal2, osWaitForever);
    /* 云端下发回调 */
    IoTSetMsgCallback(DemoMsgRcvCallBack);

    //确保关闭灯光和电机
    Lightstop();
    Motorstop();
    printf("turn off\r\n");
    OledShowString(50,2,"     ",1);
    OledShowString(50,3,"     ",1);
    OledShowString(50,4,"     ",1);

    //report the state of device
    memset_s(&service, sizeof(service), 0, sizeof(service));
    service.serviceID = "agriculture";
    service.serviceProperty = &property;
    memset_s(&property, sizeof(property), 0, sizeof(property));
    property.type = EN_IOT_DATATYPE_STRING;
    property.key = "device";
    property.value = "OFF";
    IoTProfilePropertyReport(CONFIG_DEVICE_ID, &service);

    if(a==1)
    {        
        osSemaphoreRelease(signal1);
        a=1;
    }else
    {
        osSemaphoreRelease(signal2);
    } 
    TaskMsleep1(1000); 

    }
}

static void AppDemoIot(void)
{
    hi_u32 ret;
    OledInit();
    OledFillScreen(0);
    OledShowString(20,1,"environment",1);
    OledShowString(1,2,"temp:",1);
    OledShowString(1,3,"humi:",1);
    OledShowString(1,4,"lux:",1);
    OledShowString(1,5,"motor:",1);
    OledShowString(1,6,"light:",1);
    OledShowString(1,7,"status:",1);
    IoTI2cInit(0, 400*1000);
    IoTWatchDogDisable();
    AHT10_I2Cinit();

    /* 初始化UART配置，波特率 115200，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */

    IotUartAttribute uartAttr = {
        .baudRate = 115200, /* baudRate: 115200 */
        .dataBits = 8, /* dataBits: 8bits */
        .stopBits = 1, /* stop bit */
        .parity = 0,
    };
    /* Initialize uart driver */
    ret = IoTUartInit(DEMO_UART_NUM, &uartAttr);

    /* Create a task to handle uart communication */
    osThreadAttr_t uart1;
    uart1.stack_size = 2048;
    uart1.priority = 25;
    uart1.name = (hi_char*)"uart demo";

    if (osThreadNew((osThreadFunc_t)UartDemoTask, NULL, &uart1) == NULL) {
        printf("Falied to create uart demo task!\n");
    }

    osThreadAttr_t hisignallingAttr;
    hisignallingAttr.stack_size = HISIGNALLING_MSG_TASK_STACK_SIZE;
    hisignallingAttr.priority = HISIGNALLING_MSG_TASK_PRIO;
    hisignallingAttr.name = (hi_char*)"hisignal msg task";

    if (osThreadNew((osThreadFunc_t)HisignallingMsgHandle, NULL, &hisignallingAttr) == NULL) {
        HISIGNALLING_LOG_ERROR("Failed to create hisignaling msg task\r\n");
        return HI_ERR_FAILURE;
    }

    osThreadAttr_t attr;
    attr.name = "IOTDEMO";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x1000;
    attr.priority = 25;

    if (osThreadNew((osThreadFunc_t)DemoEntry, NULL, &attr) == NULL) {
        printf("[mqtt] Falied to create IOTDEMO!\n");
    }

    attr.name = "Task";
    attr.priority = osPriorityNormal;
    if (osThreadNew(Task, NULL, &attr) == NULL) {
        printf("[Test] Failed to create Task!\n");
    }

    signal1 = osSemaphoreNew(1, 1, NULL);
    if (signal1 == NULL) {
    printf("Falied to create Semaphore1!\n");
    }

    signal2 = osSemaphoreNew(1, 0, NULL);
    if (signal2 == NULL) {
    printf("Falied to create Semaphore2!\n");
    }

}

SYS_RUN(AppDemoIot);

