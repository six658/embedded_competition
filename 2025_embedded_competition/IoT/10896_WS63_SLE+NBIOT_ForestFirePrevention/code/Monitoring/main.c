#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "common_def.h"
#include <stdio.h>
#include "HX711.h"
#include "DHT11.h"
#include "watchdog.h"
#include "systick.h"
#include "AD.h"
#include "securec.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "SLE_Server.h"
#include "debug_print.h"
#include "gpio.h"
#include "string.h"
#include "sle_errcode.h"
#include "SLE_Server.h"
#include "SLE_Server_adv.h"
osMutexId_t sensor_mutex;

#define WATCHDOG_TIMEOUT_MS 10000
#define SLE_LED_SER_TASK_PRIO 24
#define SLE_LED_SER_STACK_SIZE 0x2000
osThreadId_t Server_Data_Collection_ID;               // 任务1的线程ID
osThreadId_t Server_SLE_ID;                           // 任务2的线程ID
float Humidity = 0.0, Temperature = 0.0, HX711 = 0.0; // 湿度和温度数据
unsigned char DHT11_Data[4];                          // DHT11传感器读取的原始数据
uint16_t MQ2 = 0, SoilHumidity = 0, Flame = 0, Photosensitive = 0;

void exchange(void)
{
    osMutexAcquire(sensor_mutex, osWaitForever);
    SLE_MQ2 = MQ2;
    SLE_SoilHumidity = SoilHumidity;
    SLE_Flame = Flame;
    SLE_Photosensitive = Photosensitive;
    SLE_Humidity = Humidity;
    SLE_Temperature = Temperature;
    SLE_HX711 = HX711;
    osMutexRelease(sensor_mutex);
}

void Server_Data_Collection(const char *argument)
{
    unused(argument);
    uapi_systick_init();
    uapi_watchdog_init(WATCHDOG_TIMEOUT_MS);
    ADC_Init();
    HX711_Init();
    DHT11_Init();

    while (1)
    {
        osDelay(200);
        uapi_watchdog_kick();
        HX711 = HX711_ReadData();
        DHT11_Read_Byte(DHT11_Data);
        Humidity = DHT11_Data[0] + DHT11_Data[2] / 10.0f;
        Temperature = DHT11_Data[1] + DHT11_Data[3] / 10.0f;
        MQ2 = ADC_Read(0, 10);
        SoilHumidity = ADC_Read(1, 10);
        Flame = ADC_Read(2, 10);
        Photosensitive = ADC_Read(3, 10);
        printf("Sensors:  MQ2=%d, Soil=%d, Flame=%d, Light=%d\r\n",
               MQ2, SoilHumidity, Flame, Photosensitive);
        exchange();
        uapi_watchdog_kick();
    }
}

static int Server_SLE(const char *arg)
{
    unused(arg);
    (void)osal_msleep(5000);
    printf("[SLE Server] try enable.\r\n");
    if (enable_sle() != ERRCODE_SUCC)
    {
        printf("[SLE Server] sle enable fail !\r\n");
        return -1;
    }
    if (example_sle_conn_register_cbks() != ERRCODE_SUCC)
    {
        printf("[SLE Server] sle conn register cbks fail !\r\n");
        return -1;
    }
    if (example_sle_ssaps_register_cbks() != ERRCODE_SUCC)
    {
        printf("[SLE Server] sle ssaps register cbks fail !\r\n");
        return -1;
    }
    if (example_sle_server_add() != ERRCODE_SUCC)
    {
        printf("[SLE Server] sle server add fail !\r\n");
        return -1;
    }
    if (example_sle_server_adv_init() != ERRCODE_SUCC)
    {
        printf("[SLE Server] sle server adv fail !\r\n");
        return -1;
    }
    printf("[SLE Server] init ok\r\n");
    uapi_watchdog_kick();
    return 0;
}

/**
 * @description: 内核事件示例初始化函数
 * @param {void} 无参数
 * @return {void} 无返回值
 */
static void kernel_Server_example(void)
{

    /* 配置任务1属性并创建任务 */
    osThreadAttr_t attr;
    attr.name = "Server_Data_Collection";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x9000;
    attr.priority = osPriorityHigh;
    sensor_mutex = osMutexNew(NULL);
    Server_Data_Collection_ID = osThreadNew((osThreadFunc_t)Server_Data_Collection, NULL, &attr);
    if (Server_Data_Collection_ID != NULL)
    {
        printf("ID = %d, Create Server_Data_Collection_ID is OK!\r\n", Server_Data_Collection_ID);
    }

    attr.name = "Server_SLE";
    attr.priority = osPriorityNormal;
    attr.stack_size = 0x6000;
    Server_SLE_ID = osThreadNew((osTimerFunc_t)Server_SLE, NULL, &attr);
    if (Server_SLE_ID != NULL)
    {
        printf("ID = %d, Create Server_SLE_ID is OK!\r\n", Server_SLE_ID);
    }
}

/* 运行内核事件示例 */
app_run(kernel_Server_example);