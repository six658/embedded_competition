#include "stdio.h"
#include "string.h"
#include "soc_osal.h"
#include "securec.h"
#include "osal_debug.h"
#include "cmsis_os2.h"
#include "bsp/io_mode_init.h"
#include "bsp/hal_bsp_sgp30.h"
#include "bsp/hal_bsp_ssd1306.h"
#include "bsp/hal_bsp_pcf8574.h"
#include "app_init.h"
#include "osal_task.h"

#include "bsp/hal_bsp_nfc.h"
#include "bsp/hal_bsp_nfc_to_wifi.h"
#include "bsp/wifi_connect.h"
#include "bsp/mqtt.h"
#include "watchdog.h"
#include "bsp/oled_show_log.h"
#include "bsp/hal_bsp_sht20.h"

osThreadId_t Task1_ID; // 任务1设置为低优先级任务
osThreadId_t Task2_ID;
osThreadId_t Task3_ID;
osThreadId_t Task4_ID;
osThreadId_t Task5_ID;

#define SEC_MAX 60
#define MIN_MAX 60
#define HOUR_MAX 24
#define TEMP_THRESHOLD_HIGH 30.0  // 温度上限阈值
#define TEMP_THRESHOLD_LOW 20.0   // 温度下限阈值
void my_peripheral_init(void);
uint8_t adcchannel = 5;
float temperature;
float humidity;
extern uint8_t oled_page;  // OLED页面索引，0表示温湿度页面，1表示其他传感器页面
#define TASK_DELAY_TIME (100 * 1000) // us
char g_response_buf[] =
    "{\"result_code\": 0,\"response_name\": \"beep\",\"paras\": {\"result\": \"success\"}}"; // 响应json

char g_buffer[512] = {0}; // 发布数据缓冲区

void sensor_collect_task(void *argument)
{
    unused(argument);
    // 等待 MQTT 连接成功，若未连接则每隔 100 个时间单位检查一次
    while (!mqtt_conn) {
        osDelay(100);
    }
    float temp, humi;
    while (1) {
        // 显示数据
        oled_show();
#if (DEIVER_BOARD)
        // 读取io拓展芯片引脚状态
        PCF8574_Read(&systemdata.pcf8574_int_io);
#endif
        SGP30_ReadData(&systemdata.CO2, &systemdata.TVOC); // 获取CO2和TVOC数据
        SHT20_ReadData(&temp, &humi); // 获取温湿度数据
        temperature = temp;
        humidity = humi;
        printf("%d  %d  %d  %.2f  %.2f\n", systemdata.CO2, systemdata.TVOC, systemdata.GAS_MIC, temperature, humidity);
        sys_msg_data.CO2 = systemdata.CO2;
        sys_msg_data.TVOC = systemdata.TVOC;
        sys_msg_data.GAS = systemdata.GAS_MIC;
        sys_msg_data.temperature = temperature;
        sys_msg_data.humidity = humidity;
        uapi_gpio_toggle(GPIO_13);
        osal_msleep(500);
    }
}

/* 主任务 */
void main_task(void *argument)
{
    unused(argument);
    // 调用 nfc_connect_wifi_init 函数进行 NFC 连接 Wi-Fi 初始化
    if (nfc_connect_wifi_init() == -1) {
        return;
    }
    // 调用 mqtt_connect 函数进行 MQTT 连接
    mqtt_connect();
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

        // 定时上报传感器数据
        sprintf(g_buffer, MQTT_DATA_SEND, sys_msg_data.CO2, sys_msg_data.TVOC, sys_msg_data.GAS, sys_msg_data.temperature, sys_msg_data.humidity);
        mqtt_publish(MQTT_DATATOPIC_PUB, g_buffer);
        
        osDelay(20);
    }
}

/* 电机控制任务 */
void motor_control_task(void *argument)
{
    unused(argument);
    while (1) {
        if (temperature > TEMP_THRESHOLD_HIGH) {
            oled_page = 1;  // 电机正转
        } else if (temperature < TEMP_THRESHOLD_LOW) {
            oled_page = 2;  // 电机反转
        } else {
            oled_page = 3;  // 电机停止
        }

#if (DEIVER_BOARD)         // 如果定义了 DEIVER_BOARD 宏，使用 PCF8574 芯片控制电机
        if (oled_page == 1) // 如果 oled_page 为 1，表示电机正转
        {
            tmp_io.bit.p2 = 1;
            tmp_io.bit.p6 = 0;
            PCF8574_Write(tmp_io.all);
        } else if (oled_page == 2) // 如果 oled_page 为 2，表示电机反转
        {
            tmp_io.bit.p2 = 0;
            tmp_io.bit.p6 = 1;
            PCF8574_Write(tmp_io.all);
        } else if (oled_page == 3) // 如果 oled_page 为 3，表示电机停
        {
            tmp_io.bit.p2 = 0;
            tmp_io.bit.p6 = 0;
            PCF8574_Write(tmp_io.all);
            oled_page = 0;
        }
#else // 如果未定义 DEIVER_BOARD 宏，使用 PWM 通道控制电机
        if (oled_page == 1) {
            uapi_pwm_open(PWM1_CHANNEL, &PWM_HIGH); // 打开 PWM1 通道并设置为高电平
            uapi_pwm_open(PWM0_CHANNEL, &PWM_LOW);  // 打开 PWM0 通道并设置为低电平
            uapi_pwm_start(PWM1_CHANNEL);           // 启动 PWM1 通道
            uapi_pwm_start(PWM0_CHANNEL);           // 启动 PWM0 通道
        } else if (oled_page == 2) {
            uapi_pwm_open(PWM1_CHANNEL, &PWM_LOW);
            uapi_pwm_open(PWM0_CHANNEL, &PWM_HIGH);
            uapi_pwm_start(PWM1_CHANNEL);
            uapi_pwm_start(PWM0_CHANNEL);
        } else if (oled_page == 3) {
            uapi_pwm_open(PWM1_CHANNEL, &PWM_LOW);
            uapi_pwm_open(PWM0_CHANNEL, &PWM_LOW);
            uapi_pwm_start(PWM1_CHANNEL);
            uapi_pwm_start(PWM0_CHANNEL);
            oled_page = 0;
        }
#endif
        osal_msleep(100);
    }
}

/* IO读取 */
void get_sensor_io_task(void *argument)
{
    unused(argument);
    while (1) {
#if (DEIVER_BOARD) // 如果定义了 DEIVER_BOARD 宏，从 PCF8574 芯片读取传感器状态

        if (systemdata.pcf8574_int_io & 0x10) { // 如果 PCF8574 的引脚状态的第 4 位为 1，表示火焰传感器关闭
            systemdata.flame_status = SENSOR_OFF;
        } else {
            systemdata.flame_status = SENSOR_ON;
        }
        if (systemdata.pcf8574_int_io & 0x80) { // 如果 PCF8574 的引脚状态的第 7 位为 1，表示气体传感器关闭
            systemdata.gas_status = SENSOR_OFF;
        } else {
            systemdata.gas_status = SENSOR_ON;
        }

#else // 如果未定义 DEIVER_BOARD 宏，直接读取  ADC 数据
        if (uapi_gpio_get_val(USER_FLAME) == 1) { // 如果火焰传感器对应的 GPIO 引脚为高电平，表示火焰传感器关闭
            systemdata.flame_status = SENSOR_OFF;
        } else {
            systemdata.flame_status = SENSOR_ON;
        }
        adc_port_read(adcchannel, &systemdata.GAS_MIC); // 调用 adc_port_read 函数读取气体传感器的 ADC 数据

#endif
        osal_msleep(400);
    }
}
/* 外设初始化 */
void my_peripheral_init(void)
{
    user_led_init();
    SSD1306_Init(); // OLED 显示屏初始化
    SSD1306_CLS();  // 清屏
    SGP30_Init();
    SHT20_Init();
#if (DEIVER_BOARD) // 如果定义了 DEIVER_BOARD 宏，初始化 PCF8574 芯片
    PCF8574_Init();
#else // 如果未定义 DEIVER_BOARD 宏，初始化 PWM 和传感器 IO
    user_pwm_init();
    sensor_io_init();
#endif

    user_key_init();
    uapi_watchdog_disable();
}
static void smart_agriculture_demo(void)
{
    printf("Enter smart_agriculture_demo()!\r\n");
    my_peripheral_init();
    osThreadAttr_t attr;
    attr.name = "motor_control_task";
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
    Task2_ID = osThreadNew((osThreadFunc_t)motor_control_task, NULL, &attr);
    if (Task2_ID != NULL) {
        printf("ID = %d, Create Task2_ID is OK!\r\n", Task2_ID);
    }
    Task3_ID = osThreadNew((osThreadFunc_t)sensor_collect_task, NULL, &attr);
    if (Task3_ID != NULL) {
        printf("ID = %d, Create Task3_ID is OK!\r\n", Task3_ID);
    }
    Task4_ID = osThreadNew((osThreadFunc_t)get_sensor_io_task, NULL, &attr);
    if (Task4_ID != NULL) {
        printf("ID = %d, Create Task4_ID is OK!\r\n", Task4_ID);
    }
    Task5_ID = osThreadNew((osThreadFunc_t)mqtt_report_task, NULL, &attr);
    if (Task5_ID != NULL) {
        printf("ID = %d, Create Task5_ID is OK!\r\n", Task5_ID);
    }
}
app_run(smart_agriculture_demo);


