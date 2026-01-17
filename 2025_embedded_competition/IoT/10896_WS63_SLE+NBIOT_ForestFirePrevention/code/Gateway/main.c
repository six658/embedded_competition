#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include "common_def.h"
#include <stdio.h>
#include "SSD1306.h"
#include "watchdog.h"
#include "systick.h"
#include "securec.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "SLE_Client.h"
#include "debug_print.h"
#include "gpio.h"
#include "string.h"
#include "NBIOT.h"
#include "sle_errcode.h"

/* 全局变量定义 */
#define SLE_LED_CLI_TASK_PRIO 24
#define SLE_LED_CLI_STACK_SIZE 0x2000
osThreadId_t Client_Data_Collection_ID; // 任务1的线程ID
osThreadId_t Client_SLE_ID;             // 任务2的线程ID
osThreadId_t Client_NBIOT_ID;           // 任务3的线程ID
osThreadId_t timer_id;
float Humidity, Temperature, HX711; // 湿度和温度数据
uint16_t MQ2 = 0, SoilHumidity = 0, Flame = 0, Photosensitive = 0;
int i = 0;

void Client_Data_Collection(const char *argument)
{
    unused(argument);
    uapi_systick_init();
    OLED_Init();
    OLED_ShowString(0, 0, "ZL:", OLED_6X8);
    OLED_ShowString(0, 10, "WD:", OLED_6X8);
    OLED_ShowString(0, 18, "SD:", OLED_6X8);
    OLED_ShowString(0, 34, "MQ:", OLED_6X8);
    OLED_ShowString(0, 42, "TR:", OLED_6X8);
    OLED_ShowString(68, 10, "HY:", OLED_6X8);
    OLED_ShowString(68, 18, "GM:", OLED_6X8);
    while (1)
    {
        HX711 = dataA[0];
        Temperature = dataA[2];
        Humidity = dataA[1];
        MQ2 = dataB[0];
        SoilHumidity = dataB[1];
        Flame = dataB[2];
        Photosensitive = dataB[3];
        osDelay(100);
        OLED_ShowFloatNum(26, 0, HX711, 4, 1, OLED_6X8);
        OLED_ShowFloatNum(26, 10, Temperature, 2, 1, OLED_6X8);
        OLED_ShowFloatNum(26, 18, Humidity, 2, 1, OLED_6X8);
        OLED_ShowNum(26, 34, MQ2, 4, OLED_6X8);
        OLED_ShowNum(26, 42, SoilHumidity, 4, OLED_6X8);
        OLED_ShowNum(90, 10, Flame, 4, OLED_6X8);
        OLED_ShowNum(90, 18, Photosensitive, 4, OLED_6X8);
        OLED_Update();
        uapi_watchdog_kick();
    }
}

void timer_callback(void *argument)
{
    unused(argument);
    i += 1;
}

static int Client_SLE(const char *arg)
{
    unused(arg);
    osDelay(500);
    printf("[SLE Client] try enable.\r\n");
    example_sle_seek_cbk_register();
    example_sle_connect_cbk_register();
    example_sle_ssapc_cbk_register();
    if (sle_announce_seek_register_callbacks(&g_seek_cbk) != ERRCODE_SUCC)
    {
        printf("[SLE Client] sle announce seek register callbacks fail !\r\n");
        return -1;
    }
    if (sle_connection_register_callbacks(&g_connect_cbk) != ERRCODE_SUCC)
    {
        printf("[SLE Client] sle connection register callbacks fail !\r\n");
        return -1;
    }
    if (ssapc_register_callbacks(&g_ssapc_cbk) != ERRCODE_SUCC)
    {
        printf("[SLE Client] sle ssapc register callbacks !\r\n");
        return -1;
    }
    if (enable_sle() != ERRCODE_SUCC)
    {
        printf("[SLE Client] sle enable fail !\r\n");
        return -1;
    }
    return 0;
}

static void Client_NBIOT(const char *arg)
{
    unused(arg);
    osDelay(100);
    NBIOT_Serial_Init();
    NBIOT_Init();
    while (1)
    {
        osDelay(20);
        if (i == 5)
        {
            NBIOT_OneJson_Float_Send(1, "CurrentTemperature", Temperature);
            osDelay(50);
            NBIOT_OneJson_Float_Send(2, "RelativeHumidity", Humidity);
            osDelay(50);
            NBIOT_OneJson_Float_Send(3, "Weight", HX711);
            osDelay(50);
            NBIOT_OneJson_UInt_Send(4, "TMoisture", SoilHumidity);
            osDelay(50);
            NBIOT_OneJson_UInt_Send(5, "FlameIntensity", Flame);
            osDelay(50);
            NBIOT_OneJson_UInt_Send(6, "MQ2ADC", MQ2);
            osDelay(50);
            NBIOT_OneJson_UInt_Send(7, "Photosensitive", Photosensitive);
            osDelay(50);
            uapi_watchdog_kick();
            i = 0;
        }
    }
}

/**
 * @description: 内核事件示例初始化函数
 * @param {void} 无参数
 * @return {void} 无返回值
 */
static void kernel_Client_example(void)
{

    osThreadAttr_t attr;
    attr.name = "Client_Data_Collection";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x6000;
    attr.priority = osPriorityBelowNormal;

    Client_Data_Collection_ID = osThreadNew((osThreadFunc_t)Client_Data_Collection, NULL, &attr);
    if (Client_Data_Collection_ID != NULL)
    {
        printf("ID = %d, Create Client_Data_Collection_ID is OK!\r\n", Client_Data_Collection_ID);
    }

    attr.name = "Client_SLE";
    attr.priority = osPriorityNormal;
    attr.stack_size = 0x6000;
    Client_SLE_ID = osThreadNew((osTimerFunc_t)Client_SLE, NULL, &attr);
    if (Client_SLE_ID != NULL)
    {
        printf("ID = %d, Create Client_SLE_ID is OK!\r\n", Client_SLE_ID);
    }

    attr.name = "Client_NBIOT";
    attr.priority = osPriorityNormal;
    attr.stack_size = 0x6000;
    Client_NBIOT_ID = osThreadNew((osTimerFunc_t)Client_NBIOT, NULL, &attr);
    if (Client_NBIOT_ID != NULL)
    {
        printf("ID = %d, Create Client_NBIOT_ID is OK!\r\n", Client_NBIOT_ID);
    }
    timer_id = osTimerNew(timer_callback, osTimerPeriodic, NULL, NULL);
    if (timer_id != NULL)
    {
        printf("ID=%d,Create timer1 is OK\r\n", timer_id);
        osStatus_t TimerStatus = osTimerStart(timer_id, 2000U);
        if (TimerStatus != osOK)
        {
            printf("osTimerStart error\r\n");
        }
    }
}

/* 运行内核事件示例 */
app_run(kernel_Client_example);