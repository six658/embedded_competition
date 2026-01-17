#include "stdio.h"
#include "string.h"
#include "soc_osal.h"
#include "securec.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "bsp/bsp_init.h"
#include "bsp/hal_bsp_nfc.h"
#include "bsp/hal_bsp_nfc_to_wifi.h"
#include "bsp/hal_bsp_ap3216.h"
#include "bsp/hal_bsp_bmps.h"
#include "bsp/wifi_connect.h"
#include "bsp/sle_client.h"
#include "bsp/mqtt.h"
#include "bsp/hal_bsp_sht20.h"
#include "app_init.h"
#include "osal_task.h"
#include "watchdog.h"
#include "product.h"
#include "bts_le_gap.h"
#include "uart.h"
#include "pinctrl.h"

osThreadId_t Task1_ID;
osThreadId_t Task2_ID;
osThreadId_t Task3_ID;
osThreadId_t Task4_ID;
osThreadId_t Wifi_ID;

char g_response_buf[] =
    "{\"services\": [{\"service_id\": \"control\",\"properties\": {\"humidity\" : \"%.1f\",\"temperature\" : "
        "\"%.1f\",\"fan\" : \"%s\" , \"fan_level\" : \"%d\",  \"autoMode\" : \"%s\" ,     \"alsData\" : \"%d\" ,   \"is_Body\" : \"%s\" , "
        "\"lamp_statu\" : \"%s\" ,\"temp_threshold\" : \"%d\" , \"ps_threshold\" : \"%d\" ,   \"beep\" : \"%s\" ,\"isFire\" : \"%d\"}}]}";

char g_buffer[512] = {0}; // 发布数据缓冲区

uint8_t display_flag;


void display_task(void)
{
    // 等待 MQTT 连接成功，若未连接则每隔 100 个时间单位检查一次
    while (!mqtt_conn) {
        osDelay(100);
    }

    // 根据 MQTT 连接状态绘制相应的图片
    if (mqtt_conn == 1) {
        LCD_DrawPicture(296, 0, 320, 24, (uint8_t *)conn_wifi);
    } else {
        LCD_DrawPicture(296, 0, 320, 24, (uint8_t *)no_wifi);
    }

    ili9341_FillFrame(0,14,98,31,LIGHTBLUE);

    ili9341_FillFrame(39,55,64,66,LIGHTBLUE);
    ili9341_FillFrame(39,68,64,79,LIGHTBLUE);
    ili9341_FillFrame(39,81,64,92,LIGHTBLUE);
    ili9341_FillFrame(39,94,64,105,LIGHTBLUE);

    ili9341_FillFrame(149,55,174,66,LIGHTBLUE);
    ili9341_FillFrame(149,68,174,79,LIGHTBLUE);
    ili9341_FillFrame(109,94,140,105,LIGHTBLUE);

    ili9341_FillFrame(209,68,230,80,LIGHTBLUE);
    ili9341_FillFrame(209,94,230,106,LIGHTBLUE);

    ili9341_FillFrame(67,119,92,137,LIGHTBLUE);
    ili9341_FillFrame(67,143,92,161,LIGHTBLUE);
    ili9341_FillFrame(67,167,92,185,LIGHTBLUE);
    ili9341_FillFrame(67,191,92,209,LIGHTBLUE);

    ili9341_FillFrame(154,119,179,137,LIGHTBLUE);
    ili9341_FillFrame(154,143,179,161,LIGHTBLUE);
    ili9341_FillFrame(154,167,179,185,LIGHTBLUE);
    ili9341_FillFrame(162,191,179,209,LIGHTBLUE);

    ili9341_FillFrame(209,143,255,161,LIGHTBLUE);
    ili9341_FillFrame(282,167,315,185,LIGHTBLUE);
    ili9341_FillFrame(285,191,315,209,LIGHTBLUE);


    LCD_DrawPicture(0, 44, 320, 47, (uint8_t *)blackline);
    LCD_DrawPicture(0, 110, 320, 113, (uint8_t *)blackline);
    
    // 设置显示标志为 1，表示显示初始化完成
    display_flag = 1;
    sys_msg_data.temperature=20.0;
    while (1) {
        // 若有触摸事件，则进行触摸扫描并重置计数
        if (ft6336_on_touch_count) {
            FT6336_scan();
            ft6336_on_touch_count = 0;
        }
        // 调用 lcd_display 函数进行 LCD 显示更新
        lcd_display();

        osal_mdelay(100);
    }
}

/**
 * @brief  传感器采集任务
 * @note
 * @retval None
 */
void sensor_collect_task(void *argument)
{
    unused(argument);
    // 等待显示任务初始化完成，若未完成则每隔 100 个时间单位检查一次
    while (!display_flag) {
        osDelay(100);
    }

    while(1)
    {
        AP3216C_ReadData(&sys_msg_data.irData2, &sys_msg_data.alsData2, &sys_msg_data.psData2);
        SHT20_ReadData(&sys_msg_data.temperature2,&sys_msg_data.humidity2);
        
        if(sys_msg_data.selectedMode==1)
        {
            memset(touch_send_command, 0, sizeof(touch_send_command));
            my_peripheral_statues.isLamp_livingroomOn = (sys_msg_data.alsData2 < sys_msg_data.threshold_value.als_threshold_value ? 1 : 0);
            if(my_peripheral_statues.isLamp_livingroomOn)
            {
                sprintf_s(touch_send_command, sizeof(touch_send_command), "isLamp_livingroomOn_ON");
            }
            else
            {
                sprintf_s(touch_send_command, sizeof(touch_send_command), "isLamp_livingroomOn_OFF");
            }
            
            touch_sle_send_command.value = (uint8_t *)touch_send_command;
            touch_sle_send_command.value_len = strlen((char *)touch_send_command);
            client_send_command(touch_sle_send_command);
        }
        osal_mdelay(100);
    }
}

void main_task(void *argument)
{
    unused(argument);
    user_led_init();
    user_beep_init();
    user_pwm_init();
    app_spi_init_pin();
    app_spi_master_init_config();
    ili9341_init();
    osDelay(50);
    FT6336_init();
    AP3216C_Init();
    // 建立星闪连接
    sle_client_init();
    // 建立 WiFi 连接
    nfc_connect_wifi_init();
    osal_mdelay(1000);
    // 建立 MQTT 连接
    mqtt_connect();
    osal_mdelay(1000);
    while (1) {
        osal_mdelay(200);
    }
}

void mqtt_report_task(void *argument)
{
    unused(argument);
    while (1) { // 响应平台命令部分
        if (g_cmdFlag) {
            sprintf(g_buffer, MQTT_CLIENT_RESPONSE, g_response_id);
            // 设备响应命令
            mqtt_publish(g_buffer, g_response_buf);
            g_cmdFlag = 0;
            memset(g_response_id, 0, sizeof(g_response_id) / sizeof(g_response_id[0]));
        }
        osDelay(20);
    }
}

/* 外设初始化 */
void my_peripheral_init(void)
{
    KEY_Init();
    app_uart_init_config();
    sys_msg_data.threshold_value.als_threshold_value = 300;
    sys_msg_data.threshold_value.ps_threshold_value = 5;
    sys_msg_data.threshold_value.temperatureThresholdMax = 26.0;
    sys_msg_data.threshold_value.humidityThresholdMax = 40.0;
    uapi_watchdog_disable();
}
static void smart_home(void)
{
    printf("Enter smart_farm_demo()!\r\n");
    my_peripheral_init();
    osThreadAttr_t attr;
    attr.name = "Task1";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 0x2000;
    attr.priority = osPriorityNormal;

    Task1_ID = osThreadNew((osThreadFunc_t)main_task, NULL, &attr);
    if (Task1_ID != NULL) {
        printf("ID = %d, Create Task1_ID is OK!\r\n", Task1_ID);
    }
   
    Task2_ID = osThreadNew((osThreadFunc_t)sensor_collect_task, NULL, &attr);
    if (Task2_ID != NULL) {
        printf("ID = %d, Create Task2_ID is OK!\r\n", Task2_ID);
    }
    Task3_ID = osThreadNew((osThreadFunc_t)mqtt_report_task, NULL, &attr);
    if (Task3_ID != NULL) {
        printf("ID = %d, Create Task3_ID is OK!\r\n", Task3_ID);
    }
    Task4_ID = osThreadNew((osThreadFunc_t)display_task, NULL, &attr);
    if (Task4_ID != NULL) {
        printf("ID = %d, Create Task4_ID is OK!\r\n", Task4_ID);
    }
}
app_run(smart_home);
