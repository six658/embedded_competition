/*
 * Copyright (c) HiSilicon (Shanghai) Technologies Co., Ltd. 2023-2023. All rights reserved.
 *
 * Description: SLE private service register sample of client.
 */
/**
 * Copyright (c) kidwjb
 *
 * Description: sle GATE demo. \n
 *              This file is a sle GATE demo. \n
 *
 * History: \n
 * 2025-04-08, Create file. \n
 */
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "osal_wait.h"
#include "app_init.h"
#include "sle_device_discovery.h"
#include "sle_connection_manager.h"
#include "sle_ssap_client.h"
#include "cmsis_os2.h"
#include "MQTTClientPersistence.h"
#include "MQTTClient.h"
#include "wifi_connect.h"
#include "lwip/sntp.h"
#include <sys/time.h>
#include "lwip/lwipopts_default.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"

//机械装置
#include "watchdog.h"
#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "gpio.h"
#include "hal_gpio.h"
#include "app_init.h"
#include "adc.h"
#include "i2c.h"
#include "osal_debug.h"
#include "ssd1306_fonts.h"
#include "ssd1306.h"
#include "systick.h"
#include "adc_porting.h"
#include "tcxo.h"
#include <time.h>



// OLED + I2C 引脚配置
#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SET_BANDRATE 400000

// HX711 引脚
#define HX711_SCK_PIN 2
#define HX711_DT_PIN 0

// 水泵 GPIO
#define SHUIBEN_IO 7
#define DIANJI_IO 9
#define DENG_IO 10
#define DENG_IO 10
#define BUZZER_IO 1


// HX711 校准参数

#define HX711_OFFSET 7942500
#define HX711_CALIB_VAL 7984237
#define CALIB_WEIGHT_G 100.0f

// 水泵电压阈值
#define PUMP_ON_THRESHOLD     2000
#define PUMP_OFF_THRESHOLD    2800

// 喂食逻辑参数
#define FEED_TRIGGER_WEIGHT 150.0f     // 小于该重量触发加粮
//#define DAILY_LIMIT 500.0f             // 每日最大吃掉克数限制
#define EAT_DETECT_DELTA 2.0f          // 吃粮判定最小变化（克）
#define LOOP_DELAY_MS 500              // OLED 刷新周期

//以上机械装置

#define SLE_SEEK_INTERVAL_DEFAULT 100
#define SLE_SEEK_WINDOW_DEFAULT 100
#define SLE_MTU_SIZE_DEFAULT 300
#define UUID_16BIT_LEN 2
#define UUID_128BIT_LEN 16
#define MSG_QUEUE_NUMBER 10
#define SLE_CONNNECT_MAX 8
#define DELAY_100MS 100
#define DELAY_200MS 200
#define DELAY_500MS 500
#define DELAY_5000MS 5000

#define SERVER_IP_ADDR "tcp://ba2ba719dd.st1.iotda-device.cn-north-4.myhuaweicloud.com" // 接入地址 hostname
#define SERVER_IP_PORT 8883                                // port 单片机一般使用MQTT，端口1883
#define CLIENT_ID "68172fd384adf27cda554cfa_147852369_0_0_2025052310"                // client_id

#define MQTT_CMDTOPIC_SUB "$oc/devices/68172fd384adf27cda554cfa_147852369_0_0_2025052310/sys/commands/set/#" // 平台下发命令  订阅主题

#define MQTT_DATATOPIC_PUB "$oc/devices/68172fd384adf27cda554cfa_147852369_0_0_2025052310/sys/properties/report"                 // 属性上报topic 发布主题
#define MQTT_CLIENT_RESPONSE "$oc/devices/68172fd384adf27cda554cfa_147852369_0_0_2025052310/sys/commands/response/request_id=%s" // 命令响应topic

#define DATA_SEVER_NAME "Switch"
#define DATA_ATTR_NAME "humidity"
#define DATA_ADC_SERVER_NAME "Sensor"
#define DATA_ADC_ATTR_NAME "temperature"
#define DATA_STEP_SERVER_NAME "StepService"
#define DATA_STEP_ATTR_NAME   "step_count"
#define DATA_WEIGHT_SERVER_NAME   "WeightService"
#define DATA_WEIGHT_ATTR_NAME     "weight_kg"
#define DATA_WATER_LEVEL_SERVER_NAME "WaterLevelService"
#define DATA_WATER_LEVEL_ATTR_NAME   "water_level_cm"
#define DATA_WENDU_SERVER_NAME "WenduService"
#define DATA_WENDU_ATTR_NAME   "wendu"
#define DATA_Motor_ATTR_NAME "LED_state"
#define DATA_LIGHT_SERVER_NAME "light"
#define DATA_LIGHT_ATTR_NAME "light_value"
#define DATA_IR_SERVER_NAME "ir"
#define DATA_IR_ATTR_NAME "ir_value"
#define DATA_STATUS_SERVER_NAME "status"
#define DATA_STATUS_ATTR_NAME "status_value"



#define MQTT_DATA_SEND \
    "{\"services\": [\
    {\"service_id\": \"%s\", \"properties\": {\"%s\": %.2f}},\
    {\"service_id\": \"%s\", \"properties\": {\"%s\": %.2f}},\
    {\"service_id\": \"%s\", \"properties\": {\"%s\": %d}},\
    {\"service_id\": \"%s\", \"properties\": {\"%s\": %.2f}},\
    {\"service_id\": \"%s\", \"properties\": {\"%s\":%d}},\
    {\"service_id\": \"%s\", \"properties\": {\"%s\": %.2f}},\
    {\"service_id\": \"%s\", \"properties\": {\"%s\":%d}},\
    {\"service_id\": \"%s\", \"properties\": {\"%s\":%d}},\
    {\"service_id\": \"%s\", \"properties\": {\"%s\": %d}}\
]}"


int daily_limit=500;
// 定义目标设备的唯一标识（示例地址，需替换为实际值）
const uint8_t TARGET_DEVICE_ADDR[6] = {0x01, 0x02, 0x03, 0x04, 0x05, 0x01}; // 替换为实际设备的完整6字节地址

// 全局连接状态标志
 bool g_target_device_connected = false;


int bool_to_int( bool flag) {
    if (flag == 1) {
        return 1;
    } else {
        return 0;  // 明确处理所有其他情况
    }
}


typedef enum {
    MODE_AUTO = 0,    // 自动模式（默认）
    MODE_MANUAL = 1   // 手动模式
} control_mode_t;

control_mode_t current_mode = MODE_AUTO;  // 当前模式


#define KEEP_ALIVE_INTERVAL 120
#define DELAY_TIME_MS 200
#define IOT

extern int MQTTClient_init(void);

#ifdef IOT
char *g_username = "68172fd384adf27cda554cfa_147852369";
char *g_password = "0511f20f7396a8a0d47492a4c271a18391f4c8f7144e4d8d1cb88daef71f296d";
#endif

enum {
    INDEX0,
    INDEX1,
    INDEX2,
    INDEX3,
    INDEX4,
    INDEX5,
    INDEX6,
    INDEX7,
    INDEX8,
    INDEX9,
    INDEX10,
    INDEX11,
    INDEX12,
    INDEX13,
    INDEX14,
    INDEX15,
};

bool pump_on = false;
bool eat_on = false;
uint16_t voltage = 0;

char g_send_buffer[512] = {0}; // 发布数据缓冲区
char g_response_id[100] = {0}; // 保存命令id缓冲区

char g_response_buf[] =
    "{\"result_code\": 0,\"response_name\": \"LED\",\"paras\": {\"result\": \"success\"}}"; // 响应json

volatile MQTTClient_deliveryToken deliveredToken;

MQTTClient client;

uint8_t g_cmdFlag = 0;

osMessageQueueId_t MsgQueue_ID; // 消息队列的ID

typedef struct {
    uint8_t data[100];
    uint8_t connect_id;
} notify_data_t; // 自定义消息

notify_data_t notify_data_put;
notify_data_t notify_data_get;


int status1=0;
float humidity  = 0;
float temp = 0;
uint16_t step = 0;
//float weight1; // 先声明
// 然后在函数中赋值
//void some_function(void) {
//    weight1 = weight;
//}
float weight =-210.0;
uint16_t voltag_1 = 0;

uint16_t water_level = 0;     // 水位（单位：cm）

float real_temp=0;

uint16_t light_sensor=0;
uint16_t ir_sensor =0;


sle_addr_t g_remote_addr = {0};
sle_announce_seek_callbacks_t sle_announce_seek_callbacks = {0};
sle_connection_callbacks_t sle_connection_callbacks = {0};
ssapc_callbacks_t ssapc_callbacks = {0};
uint16_t g_conn_id[SLE_CONNNECT_MAX] = {0};
uint8_t connect_num;
ssapc_find_service_result_t g_find_service_result = {0};
ssapc_find_property_result_t ssapc_find_property_result = {0};
static sle_addr_t g_sle_uart_remote_addr = {0};
uint8_t wifi_if_connect = 0;

uint8_t remote_addr_key[SLE_CONNNECT_MAX][2] = {0}; // 创建键值对



//机械控制函数
void app_i2c_init_pin(void) {
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
}

// HX711 初始化
void HX711_Init(void) {
    uapi_pin_set_mode(HX711_SCK_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(HX711_SCK_PIN, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(HX711_SCK_PIN, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(HX711_DT_PIN, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(HX711_DT_PIN, GPIO_DIRECTION_INPUT);
}

// HX711 获取原始数据
long HX711_GetData(void) {
    unsigned long Count = 0;
    uapi_gpio_set_val(HX711_SCK_PIN, GPIO_LEVEL_LOW);
    uapi_systick_delay_us(1);
    while (uapi_gpio_get_val(HX711_DT_PIN));
    for (int i = 0; i < 24; i++) {
        uapi_gpio_set_val(HX711_SCK_PIN, GPIO_LEVEL_HIGH);
        uapi_systick_delay_us(1);
        Count = Count << 1;
        uapi_gpio_set_val(HX711_SCK_PIN, GPIO_LEVEL_LOW);
        uapi_systick_delay_us(1);
        if (uapi_gpio_get_val(HX711_DT_PIN)) Count++;
    }
    uapi_gpio_set_val(HX711_SCK_PIN, GPIO_LEVEL_HIGH);
    uapi_systick_delay_us(1);
    uapi_gpio_set_val(HX711_SCK_PIN, GPIO_LEVEL_LOW);
    return (long)(Count ^ 0x800000);
}

// 获取重量（克）
float HX711_GetWeightGram(void) {
    long raw = HX711_GetData();
    return (float)(raw - HX711_OFFSET) * CALIB_WEIGHT_G / (HX711_CALIB_VAL - HX711_OFFSET);
}

// 主任务函数
void CombinedTask(void) {
    
    float daily_feed_total = 0.0f;
    float last_weight_for_eating = 0.0f;
    char buf[64];

    // 获取时间基准
    uint32_t start_time = uapi_systick_get_ms();  // 获取启动时间（毫秒）

    // 初始化
    app_i2c_init_pin();
    uapi_i2c_master_init(1, I2C_SET_BANDRATE, I2C_MASTER_ADDR);
    ssd1306_Init();
    ssd1306_Fill(Black);
    ssd1306_UpdateScreen();

    HX711_Init();
    uapi_pin_set_mode(SHUIBEN_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(SHUIBEN_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(SHUIBEN_IO, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(DIANJI_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(DIANJI_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(DIANJI_IO, GPIO_LEVEL_LOW);


    uapi_pin_set_mode(DENG_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(DENG_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(DENG_IO, GPIO_LEVEL_LOW);

    uapi_pin_set_mode(BUZZER_IO, HAL_PIO_FUNC_GPIO);
    uapi_gpio_set_dir(BUZZER_IO, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(BUZZER_IO, GPIO_LEVEL_LOW);



    uapi_adc_init(ADC_CLOCK_NONE);
    uint8_t adc_channel = CONFIG_ADC_CHANNEL;

    while (1) {
        uapi_watchdog_kick();



        // 获取当前时间
        uint32_t now_ms = uapi_systick_get_ms();
        if ((now_ms - start_time) >= 86400000) { // 24小时清零
            daily_feed_total = 0.0f;
            start_time = now_ms;
            osal_printk("Daily feed reset to 0.\r\n");
        }
        
        // 获取重量
        
        //status1 = bool_to_int(g_target_device_connected);
         //osal_printk("Status1: %d\r\n", status1);  // 输出 
        //osal_printk("g_target_device_connected (bool): %s\r\n", g_target_device_connected ? "true" : "false");


        weight = HX711_GetWeightGram();
        weight=weight-200;

        // 初始化基准重量
        if (last_weight_for_eating == 0.0f) {
            last_weight_for_eating = weight;
        }

        // 读取 ADC 电压
        adc_port_read(adc_channel, &voltage);

        // 水泵控制逻辑
// 在自动检测循环中
        if (current_mode == MODE_AUTO) {
            if (!pump_on && voltage < PUMP_ON_THRESHOLD && connect_num==2) {
                uapi_gpio_set_val(SHUIBEN_IO, GPIO_LEVEL_HIGH);
                pump_on = true;
                osal_printk("[AUTO] Water low, pump ON\r\n");
            } 
            else if (pump_on && voltage >= PUMP_OFF_THRESHOLD) {
                    uapi_gpio_set_val(SHUIBEN_IO, GPIO_LEVEL_LOW);
                    pump_on = false;
                    osal_printk("[AUTO] Water sufficient, pump OFF\r\n");
            }

        // 宠物吃粮检测（只统计减少 ≥1g 的部分）
        float delta_eat = last_weight_for_eating - weight;
        if (delta_eat >= EAT_DETECT_DELTA) {
            daily_feed_total += delta_eat;
            osal_printk("Pet ate %.1f g, total today: %.1f g\r\n", delta_eat, daily_feed_total);
            last_weight_for_eating = weight;
        } else if (delta_eat <= -EAT_DETECT_DELTA) {
            last_weight_for_eating = weight;
        }

        // 控制电机（加粮）逻辑
        if (!eat_on && weight < FEED_TRIGGER_WEIGHT && daily_feed_total < daily_limit&& connect_num==2) {
            uapi_gpio_set_val(DIANJI_IO, GPIO_LEVEL_HIGH);
            eat_on = true;
            osal_printk("Weight low, motor ON\r\n");
        } else if (eat_on && weight >= FEED_TRIGGER_WEIGHT) {
            uapi_gpio_set_val(DIANJI_IO, GPIO_LEVEL_LOW);
            eat_on = false;
            osal_printk("Weight sufficient, motor OFF\r\n");
        }

        // 超限后强制关机
        if (eat_on && daily_feed_total >= daily_limit) {
            uapi_gpio_set_val(DIANJI_IO, GPIO_LEVEL_LOW);
            eat_on = false;
            osal_printk("Daily limit reached, motor OFF\r\n");
        }
        }
        // OLED 显示
        ssd1306_Fill(Black);
        ssd1306_SetCursor(0, 0);
        snprintf(buf, sizeof(buf), "Weight: %.1f g", weight);
        ssd1306_DrawString(buf, Font_7x10, White);

        ssd1306_SetCursor(0, 16);
        snprintf(buf, sizeof(buf), "Water: %d mV", voltage);
        ssd1306_DrawString(buf, Font_7x10, White);

        ssd1306_SetCursor(0, 32);
        snprintf(buf, sizeof(buf), "Fed: %.1f/%d g", daily_feed_total, daily_limit);
        ssd1306_DrawString(buf, Font_7x10, White);

        ssd1306_UpdateScreen();
        uapi_systick_delay_ms(LOOP_DELAY_MS);
    }
}
//机械控制函数





//*******************sntp********************//
void time_convert(time_t *rawtime, uint8_t *send_time)
{
    uint8_t i = 0;
    uint64_t temp = (uint64_t)*rawtime;
    for (i = 0; i < 8; i++) {                       /*8: 一共个字节*/
        send_time[i] = temp >> (56 - i * 8) & 0xFF; /* 56位，一次8位*/
    }
}

int sntp_task(void)
{

    while (wifi_if_connect == 0) {
        osal_msleep(DELAY_100MS);
    }
    int ret;
    int server_num = 1;                 /*Number of SNTP servers available*/
    char *sntp_server = "pool.ntp.org"; /*sntp_server : List of the available servers*/
    struct timeval time_local;          /*Output Local time of server, which will be received in NTP
             response from server*/
    uint8_t send_time_data[11];
    send_time_data[INDEX0] = 0xAA;
    send_time_data[INDEX1] = 0x33;
    send_time_data[INDEX10] = 0xFF;
    ssapc_write_param_t param = {0};
    param.handle =
        2; /*2:
              必须是让句柄等于2才能够发送，这个是property的句柄值，但是这个程序不知为何无法正常接收到property句柄，所以直接赋值2*/
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    param.data_len = sizeof(send_time_data);
    memset(&time_local, 0, sizeof(time_local));
    // Start SNTP
    ret = lwip_sntp_start(server_num, &sntp_server, &time_local);
    if (ret != 0) {
        osal_printk("SNTP start failed with code: %d\r\n", ret);
        return ret;
    }

    // Print the received time from server
    osal_printk("Received time from server = [%li] sec [%li] u sec\r\n", time_local.tv_sec, time_local.tv_usec);
    struct timeval adjusted_time;
    adjusted_time.tv_sec = time_local.tv_sec + 8 * 3600; /*8 3600 :用于时间转换*/
    adjusted_time.tv_usec = time_local.tv_usec;
    if (settimeofday(&adjusted_time, NULL) == -1) {
        osal_printk("settimeofday FAIL\r\n");
        return -1;
    }

    while (1) {
        struct timeval current_time;
        if (gettimeofday(&current_time, NULL) == -1) {
            osal_printk("gettimeofday FAIL\r\n");
        }

        // Convert to local time
        time_t rawtime = current_time.tv_sec; // Get the time in seconds
        time_convert(&rawtime, &(send_time_data[INDEX2]));
        param.data = send_time_data;
        uint8_t i = 0;
        for (i = 0; i < connect_num; i++) {
            ssapc_write_req(0, g_conn_id[i], &param);
        }

        struct tm *local_time;
        // Convert to local time
        local_time = localtime(&rawtime);

        if (local_time == NULL) {
            printf("localtime failed\r\n");
            return -1;
        }

        // Print local time in YYYY-MM-DD format
        printf("Local time: %04d-%02d-%02d %02d:%02d:%02d\r\n",
               local_time->tm_year + 1900, // tm_year is years since 1900
               local_time->tm_mon + 1,     // tm_mon is months since January (0-11)
               local_time->tm_mday,        // Day of the month (1-31)
               local_time->tm_hour,        // Hour (0-23)
               local_time->tm_min,         // Minutes (0-59)
               local_time->tm_sec);        // Seconds (0-59)
        osal_msleep(DELAY_5000MS);
    }
    return ret;
}

//-----------------sntp----------------------//

//****************mqtt********************//
// 处理连接丢失回调函数
void connect_lost(void *context, char *cause)
{
    unused(context);
    osal_printk("connection lost : %s\r\n", cause);
}
//-----------------------------------//



// 接收消息处理//
void parse_after_equal(const char *input, char *output)
{
    const char *equalsign = strchr(input, '=');
    if (equalsign != NULL) {
        // 计算等号后面的字符串长度
        strcpy(output, equalsign + 1);
    }
}

// 处理接收到消息的回调函数
int message_arrive(void *context, char *topicName, int topicLen, MQTTClient_message *message)
{
    unused(context);
    unused(topicLen);
    ssapc_write_param_t param = {0};
    param.handle =
        2; /*2:
              必须是让句柄等于2才能够发送，这个是property的句柄值，但是这个程序不知为何无法正常接收到property句柄，所以直接赋值2*/
    param.type = SSAP_PROPERTY_TYPE_VALUE;
    uint8_t data[50];
    uint8_t len = sizeof(data);
    osal_printk("[Message receive topic]: %s\r\n", topicName);
    osal_printk("[Message] : %s \r\n", (char *)message->payload);
    // LED 控制

    if (strstr((char *)message->payload, "mode_manual") != NULL) {
        current_mode = MODE_MANUAL;
        
        osal_printk("切换到手动模式\r\n");
    }
    else if (strstr((char *)message->payload, "mode_auto") != NULL) {
        current_mode = MODE_AUTO;
        osal_printk("切换回自动模式\r\n");
    }


     // 处理max命令，设置daily_limit
    if (strstr((char *)message->payload, "max_") != NULL) {
    char *max_ptr = strstr((char *)message->payload, "max_");
    if (max_ptr != NULL) {
        char *num_start = max_ptr + 4; // 跳过"max_"四个字符（注意：下划线也占一个字符）
        // 跳过可能存在的空格（可选）
        while (*num_start == ' ') num_start++;
        // 检查剩余部分是否为有效数字
        if (isdigit(*num_start)) {
            int value = atoi(num_start);
            if (value > 0) {
                daily_limit = value;
                osal_printk("设置每日上限为: %d\r\n", daily_limit);
                sprintf_s((char *)data, sizeof(data), "Daily limit set to: %d", daily_limit);
            } else {
                osal_printk("错误：max_后的数值必须大于0\r\n");
            }
        } else {
            osal_printk("错误：max_后必须跟有效数字\r\n");
        }
    }
}

    // 处理max命令，设置daily_limit
    /*char *max_ptr = strstr((char *)message->payload, "max300");
    if (max_ptr != NULL) {
    // 跳过"max"和可能的空格
    char *num_start = max_ptr + 3;
    while (*num_start == ' ') num_start++;  // 跳过空格
    
    // 确保后面是有效的数字字符
    if (isdigit(*num_start)) {
        int value = atoi(num_start);
        if (value > 0) {
            daily_limit = value;
            osal_printk("设置每日上限为: %d\r\n", daily_limit);
            sprintf_s((char *)data, sizeof(data), "Daily limit set to: %d", daily_limit);
        } else {
            osal_printk("错误：max后的数值必须大于0\r\n");
        }
    } else {
        osal_printk("错误：max后必须跟有效数字\r\n");
    }
}*/



    if (current_mode == MODE_MANUAL) {
    if (strstr((char *)message->payload, "true") != NULL) {
        osal_printk("\r\n broker message is TRUE start motor!!! \r\n");
        sprintf_s((char *)data, sizeof(data), "LED State: true");
        uapi_gpio_set_val(DIANJI_IO, GPIO_LEVEL_HIGH);  // 启动电机
    } else if(strstr((char *)message->payload, "false") != NULL){
        osal_printk("\r\n broker message is FAUSE   stop motor!!! \r\n");
        sprintf_s((char *)data, sizeof(data), "LED State: false");
        uapi_gpio_set_val(DIANJI_IO, GPIO_LEVEL_LOW);   // 关闭电机
    }


    // 手动控制水泵（仅在手动模式下生效）
// 手动控制水泵（仅在手动模式下生效）
    
        if (strstr((char *)message->payload, "pumpon") != NULL) {
            uapi_gpio_set_val(SHUIBEN_IO, GPIO_LEVEL_HIGH);
            pump_on = true;
            osal_printk("[MANUAL] 手动开启水泵\r\n");
        } 
        else if (strstr((char *)message->payload, "pumpoff") != NULL) {
            uapi_gpio_set_val(SHUIBEN_IO, GPIO_LEVEL_LOW);
            pump_on = false;
            osal_printk("[MANUAL] 手动关闭水泵\r\n");
        }

        if (strstr((char *)message->payload, "ledon") != NULL) {
            uapi_gpio_set_val(DENG_IO, GPIO_LEVEL_HIGH);
            //pump_on = true;
            osal_printk("[MANUAL] 手动开启灯\r\n");
        } 
        else if (strstr((char *)message->payload, "ledoff") != NULL) {
            uapi_gpio_set_val(DENG_IO, GPIO_LEVEL_LOW);
            //pump_on = false;
            osal_printk("[MANUAL] 手动关闭灯\r\n");
        }

        if (strstr((char *)message->payload, "buzzeron") != NULL) {
            uapi_gpio_set_val(BUZZER_IO, GPIO_LEVEL_HIGH);
            //pump_on = true;
            osal_printk("[MANUAL] 手动开启蜂鸣器\r\n");
        } 
        else if (strstr((char *)message->payload, "buzzeroff") != NULL) {
            uapi_gpio_set_val(BUZZER_IO, GPIO_LEVEL_LOW);
            //pump_on = false;
            osal_printk("[MANUAL] 手动关闭蜂鸣器\r\n");
        }


    }
    
    uint8_t i = 0;
    for (i = 0; i <= connect_num; i++) {
        if (remote_addr_key[i][INDEX0] == 0x03) {
            osal_printk("find KEY-> uuid : %d  con_id : %d", remote_addr_key[i][INDEX0], remote_addr_key[i][INDEX0]);
            param.data_len = len;
            param.data = data;
            ssapc_write_req(0, remote_addr_key[i][INDEX0], &param); /*0 :client id */
            break;
        }
    }
    // 解析命令id
    parse_after_equal(topicName, g_response_id);
    g_cmdFlag = 1;
    memset((char *)message->payload, 0, message->payloadlen);

    return 1; // 1 表示消息已被处理
}
//----------------------------------------------//

// 处理消息传递完成回调函数
void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    osal_printk("Message with token value %d delivery confirmed\r\n", dt);

    deliveredToken = dt;
}

//------------------------------------------------//

// 订阅主题
int mqtt_subscribe(const char *topic)
{
    osal_printk("subscribe start!\r\n");
    MQTTClient_subscribe(client, topic, 1); /*1 : qos */
    return 0;
}
//--------------------------------------------//

// 发布主题

int mqtt_publish(const char *topic, char *msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int ret = 0;
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = 1;
    pubmsg.retained = 0;
    osal_printk("[payload]: %s,[topic]:%s\r\n", msg, topic);
    ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (ret != MQTTCLIENT_SUCCESS) {
        osal_printk("mqtt publish failed \r\n");
        return ret;
    }
    return ret;
}

//-------------------------------------------//

static errcode_t mqtt_connect(void)
{
    int ret;
    MQTTClient_connectOptions mqtt_connect_opt =
        MQTTClient_connectOptions_initializer; // MQTT 3.1.1 non-WebSockets,适用于嵌入式设备
    // 初始化mqtt客户端
    MQTTClient_init();

    // 创建mqtt客户端
    ret = MQTTClient_create(&client, SERVER_IP_ADDR, CLIENT_ID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (ret != MQTTCLIENT_SUCCESS) {
        osal_printk("Failed to create MQTT client,return code %d\r\n", ret);
        return ERRCODE_FAIL;
    }
    mqtt_connect_opt.keepAliveInterval = KEEP_ALIVE_INTERVAL;
    mqtt_connect_opt.cleansession = 1;

    #ifdef IOT
    mqtt_connect_opt.username = g_username;
    mqtt_connect_opt.password = g_password;
    #endif

    // 创建回调函数
    MQTTClient_setCallbacks(client, NULL, connect_lost, message_arrive, delivered);

    // 尝试连接
    if ((ret = MQTTClient_connect(client, &mqtt_connect_opt)) != MQTTCLIENT_SUCCESS) {
        osal_printk("[MQTT_Task] : Failed to connect ,return code %d\r\n", ret);
        MQTTClient_destroy(&client); // 连接失败时销毁客户端
        return ERRCODE_FAIL;
    }
    osal_printk("[MQTT_Task] : Connected to MQTT brocker\r\n");
    osDelay(DELAY_TIME_MS);

    // 订阅MQTT主题
    mqtt_subscribe(MQTT_CMDTOPIC_SUB);
    wifi_if_connect = 1;
    while (1) {
        // 相应平台命令部分
        osDelay(DELAY_TIME_MS); // 需要延时，否则会发布失败
        if (g_cmdFlag) {
            sprintf(g_send_buffer, MQTT_CLIENT_RESPONSE, g_response_id);
            // 设备响应命令
            mqtt_publish(g_send_buffer, g_response_buf);

            g_cmdFlag = 0;
            memset(g_response_id, 0, sizeof(g_response_id) / sizeof(g_response_id[INDEX0]));
        }

        // 属性上报部分
        osDelay(DELAY_TIME_MS);
        //some_function();
        // 发送LED状态
        uint8_t adc_channel = CONFIG_ADC_CHANNEL;
        adc_port_read(adc_channel, &voltag_1);
        water_level = voltag_1;
        memset(g_send_buffer, 0,
               sizeof(g_send_buffer) / sizeof(g_send_buffer[INDEX0])); // 要把buffer清零，不然上面buffer已有值会有些影响
        sprintf(g_send_buffer, MQTT_DATA_SEND, 
                DATA_SEVER_NAME,      DATA_ATTR_NAME,         humidity ,      // LED状态
                DATA_ADC_SERVER_NAME, DATA_ADC_ATTR_NAME,     temp,     // 电压值
                DATA_STEP_SERVER_NAME, DATA_STEP_ATTR_NAME,   step,        // 步数
                DATA_WEIGHT_SERVER_NAME, DATA_WEIGHT_ATTR_NAME, weight,    // 重量
                DATA_WATER_LEVEL_SERVER_NAME, DATA_WATER_LEVEL_ATTR_NAME, water_level, // 水位
                DATA_WENDU_SERVER_NAME,DATA_WENDU_ATTR_NAME,real_temp,//项圈温度
                DATA_LIGHT_SERVER_NAME, DATA_LIGHT_ATTR_NAME, light_sensor, // 新增：光敏数据
                DATA_IR_SERVER_NAME, DATA_IR_ATTR_NAME, ir_sensor,// 新增：红外数据
                DATA_STATUS_SERVER_NAME, DATA_STATUS_ATTR_NAME,connect_num           // 新增：是否在家                  
                );
                
        mqtt_publish(MQTT_DATATOPIC_PUB, g_send_buffer);
        osDelay(DELAY_TIME_MS);}



    return ERRCODE_SUCC;
}

void mqtt_task(void)
{
    wifi_connect();
    osal_msleep(DELAY_200MS);
    mqtt_connect();
}

//---------------mqtt---------------------//

//***************queue*******************//

void queue_notification_deal_task(void)
{
    
    osStatus_t status = 0;

while (1) {
    status = osMessageQueueGet(MsgQueue_ID, &notify_data_get, 0, 0);
    if (status == osOK) {
        osal_printk("con_id:%d queue deal :\r\n", notify_data_get.connect_id);
        
        // 打印原始数据（16进制格式）
        osal_printk("Raw Data: ");
        for (size_t i = 0; i < sizeof(notify_data_get.data); i++) {
            osal_printk("%02X ", notify_data_get.data[i]);
        }
        osal_printk("\r\n");
        
        // 解析数据包类型
        switch (notify_data_get.data[INDEX1]) {  // INDEX1为类型标识位






            case 0x11:  // 组合数据（温度+湿度+传感器数据）
    {
        // 解析温度数据
        uint8_t temp_int = notify_data_get.data[2];    // 温度整数部分
        uint8_t temp_frac = notify_data_get.data[3];   // 温度小数部分
        temp = temp_int + (temp_frac / 100.0f);
    
        // 解析红外数据
        ir_sensor = ((uint16_t)notify_data_get.data[4] << 8) | 
                    notify_data_get.data[5];  // 合并高8位和低8位
    
        // 解析湿度数据
        uint8_t humi_int = notify_data_get.data[6];    // 湿度整数部分
        uint8_t humi_frac = notify_data_get.data[7];   // 湿度小数部分
        humidity = humi_int + (humi_frac / 100.0f);
    
        // 解析光照数据
        light_sensor = ((uint16_t)notify_data_get.data[8] << 8) | 
                   notify_data_get.data[9];  // 合并高8位和低8位
    
        // 打印所有数据
        osal_printk("Temperature: %d.%02d °C | ", temp_int, temp_frac);
        osal_printk("Humidity: %d.%02d %% | ", humi_int, humi_frac);
        osal_printk("IR Sensor: %d | ", ir_sensor);
        osal_printk("Light Sensor: %d (Raw ADC)\r\n", light_sensor);
        break;
    }





            /*case 0x22:  // 湿度数据（带两位小数）
            {
                uint8_t humi_int = notify_data_get.data[2];    // 整数部分
                uint8_t humi_frac = notify_data_get.data[3];   // 小数部分
                humidity = humi_int + (humi_frac / 100.0f);
                osal_printk("Humidity: %d.%02d %%\r\n", humi_int, humi_frac);
                 light_sensor = ((uint16_t)notify_data_get.data[4] << 8) | 
                                       notify_data_get.data[5];  // 合并高8位和低8位
                osal_printk("Light Sensor: %d (Raw ADC)\r\n", light_sensor);
                break;
                break;
            }
            case 0x11:  // 温度数据（带两位小数）
            {
                uint8_t temp_int = notify_data_get.data[2];    // 整数部分
                uint8_t temp_frac = notify_data_get.data[3];  // 小数部分
                temp = temp_int + (temp_frac / 100.0f);
                osal_printk("Temperature: %d.%02d °C\r\n", temp_int, temp_frac);
                ir_sensor = ((uint16_t)notify_data_get.data[4] << 8) | 
                                    notify_data_get.data[5];  // 合并高8位和低8位
                osal_printk("IR Sensor: %d (Raw ADC)\r\n", ir_sensor);
                break;
            }*/
            case 0x33:  // LED控制指令（旧协议，保留兼容）
            {
                 // 处理步数信息，假设步数占用 notify_data_get.data[2] 和 notify_data_get.data[3]
                step = ((uint16_t)notify_data_get.data[2] << 8) | notify_data_get.data[3]; // 高在前，低在后
                osal_printk("Step: %d\r\n", step); // 打印步数
                break;
            }
            case 0x44:  // wendu值（旧协议，保留兼容）
            {

                uint16_t raw_temp = ((uint16_t)notify_data_get.data[3] << 8) |
                        notify_data_get.data[2];
                real_temp = raw_temp / 100.0f;
                uint16_t int_part = raw_temp / 100;
                uint16_t frac_part = raw_temp % 100;

                osal_printk("Wendu: %d.%02d °C\r\n", int_part, frac_part);                
                break;
            }
            case 0x55:  // 光敏数据（4位数，新协议）
            {
                 light_sensor = ((uint16_t)notify_data_get.data[2] << 8) | 
                                       notify_data_get.data[3];  // 合并高8位和低8位
                osal_printk("Light Sensor: %d (Raw ADC)\r\n", light_sensor);
                break;
            }
            case 0x66:  // 红外数据（4位数，新协议）
            {
                 ir_sensor = ((uint16_t)notify_data_get.data[2] << 8) | 
                                    notify_data_get.data[3];  // 合并高8位和低8位
                osal_printk("IR Sensor: %d (Raw ADC)\r\n", ir_sensor);
                break;
            }
            default:
                osal_printk("Unknown Data Type: 0x%02X\r\n", notify_data_get.data[INDEX1]);
                break;
        }
    }
    osal_msleep(DELAY_500MS); // 每500ms处理一次队列数据
}    
}


//---------------queue-------------------//

//**************notification*************//

void sle_notification_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *data, errcode_t status)
{
    unused(client_id);
    unused(status);

     // 打印原始数据（16进制）
    for (int i = 0; i < data->data_len; i++) {
        osal_printk("%02X ", data->data[i]); 
    }


    notify_data_put.connect_id = conn_id;
    memcpy_s(notify_data_put.data, sizeof(notify_data_put.data), data->data, data->data_len);
    osMessageQueuePut(MsgQueue_ID, &notify_data_put, 0, 0); // 将数据入队
}
//----------------notification--------------//

//***************seek******************//
void sle_scan_start(void)
{
    sle_seek_param_t sle_seek_param = {0};
    sle_seek_param.own_addr_type = 0;     // 本端地址类型
    sle_seek_param.filter_duplicates = 0; // 重复过滤开关，0：关闭，1：开启
    sle_seek_param.seek_filter_policy = SLE_SEEK_FILTER_ALLOW_ALL;
    sle_seek_param.seek_phys = SLE_SEEK_PHY_1M;
    sle_seek_param.seek_type[0] = SLE_SEEK_PASSIVE;
    sle_seek_param.seek_interval[0] = SLE_SEEK_INTERVAL_DEFAULT;
    sle_seek_param.seek_window[0] = SLE_SEEK_WINDOW_DEFAULT;
    sle_set_seek_param(&sle_seek_param);
    sle_start_seek();
}
void sle_enable_cbk(errcode_t status)
{
    if (status == 0) {
        osal_printk("sle enable: %d.\r\n", status);
        sle_scan_start();
    }
}
void sle_sample_seek_enable_cbk(errcode_t status)
{
    if (status == 0) {
        return;
    }
}
void sle_sample_seek_disable_cbk(errcode_t status)
{
    if (status == 0) {
        sle_connect_remote_device(&g_remote_addr);
    }
}
void sle_sample_seek_result_info_cbk(sle_seek_result_info_t *seek_result_data)
{
    if (seek_result_data != NULL) {
        (void)memcpy_s(&g_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
        sle_stop_seek();
    }
    memcpy_s(&g_sle_uart_remote_addr, sizeof(sle_addr_t), &seek_result_data->addr, sizeof(sle_addr_t));
    remote_addr_key[connect_num][INDEX0] = (uint8_t)seek_result_data->addr.addr[INDEX5];
}

void sle_seek_cbk_config(void)
{
    sle_announce_seek_callbacks.sle_enable_cb = sle_enable_cbk;
    sle_announce_seek_callbacks.seek_enable_cb = sle_sample_seek_enable_cbk;
    sle_announce_seek_callbacks.seek_disable_cb = sle_sample_seek_disable_cbk;
    sle_announce_seek_callbacks.seek_result_cb = sle_sample_seek_result_info_cbk;
}
//-------------------seek----------------//

//*******************connect********************//
void connect_state_changed_cbk(uint16_t conn_id,
                               const sle_addr_t *addr,
                               sle_acb_state_t conn_state,
                               sle_pair_state_t pair_state,
                               sle_disc_reason_t disc_reason)
{
    // 打印连接状态和地址（调试用）
    osal_printk("[ssap client] conn state changed conn_id:%d, addr:%02x:%02x:%02x:%02x:%02x:%02x\n", 
                conn_id, 
                addr->addr[0], addr->addr[1], addr->addr[2],
                addr->addr[3], addr->addr[4], addr->addr[5]);

    // 检查是否为目标设备
    bool is_target_device = (memcmp(addr->addr, TARGET_DEVICE_ADDR, 6) == 0);

    if (conn_state == SLE_ACB_STATE_CONNECTED) {
        if (is_target_device) {
            g_target_device_connected = true; // 标记目标设备已连接

            osal_printk("目标设备已连接！\r\n");
        }

        if (pair_state == SLE_PAIR_NONE) {
            sle_pair_remote_device(&g_remote_addr);
        }

        // 打印设备地址（调试用）
        osal_printk("Connected device addr: ");
        for (uint8_t i = 0; i < 6; i++) {
            osal_printk("%02x", addr->addr[i]);
        }
        osal_printk("\r\n");

        

        // 记录连接ID（通用逻辑，保留原有功能）
        g_conn_id[connect_num] = conn_id;
        remote_addr_key[connect_num][1] = conn_id;
        connect_num++;

        
    } 
    else if (conn_state == SLE_ACB_STATE_DISCONNECTED) {
        if (is_target_device||connect_num==1) {
            g_target_device_connected = false; // 标记目标设备断开
            osal_printk("目标设备已断开！\r\n");
            
            // 安全措施：关闭执行器
            uapi_gpio_set_val(DIANJI_IO, GPIO_LEVEL_LOW);  // 关闭电机
            uapi_gpio_set_val(SHUIBEN_IO, GPIO_LEVEL_LOW); // 关闭水泵
            pump_on=false;
            eat_on=false;
        




        // 通用断开逻辑
        connect_num--;
        sle_remove_paired_remote_device(addr);
        sle_scan_start();
        osal_printk("Device disconnected, reason: %d\r\n", disc_reason);}


        if (is_target_device == false) {
    // 目标设备的处理逻辑

        // 通用断开逻辑
        connect_num--;
        sle_remove_paired_remote_device(addr);
        sle_scan_start();
        osal_printk("Device disconnected, reason: %d\r\n", disc_reason);
        }

    }
    osal_printk("connect_num: %u\r\n", connect_num); // %u 用于无符号整数
    sle_start_seek(); // 重新开始扫描
}



void pair_complete_cbk(uint16_t conn_id, const sle_addr_t *addr, errcode_t status)
{
    osal_printk("[ssap client] pair complete conn_id:%d, addr:%02x***%02x%02x\n", conn_id, addr->addr[INDEX0],
                addr->addr[INDEX4], addr->addr[INDEX5]); /* 0 4 5: addr index */
    if (status == 0) {
        ssap_exchange_info_t info = {0};
        info.mtu_size = SLE_MTU_SIZE_DEFAULT;
        info.version = 1;
        ssapc_exchange_info_req(1, g_conn_id[connect_num], &info);
    }
}
void sle_connection_cbk_config(void)
{
    sle_connection_callbacks.connect_state_changed_cb = connect_state_changed_cbk; // 连接状态
    sle_connection_callbacks.pair_complete_cb = pair_complete_cbk;
}

//----------------------------connect-------------------------//

//*************************ssap****************************//
void exchange_info_cbk(uint8_t client_id, uint16_t conn_id, ssap_exchange_info_t *param, errcode_t status)
{
    osal_printk("[ssap client] pair complete client id:%d status:%d\n", client_id, status);
    osal_printk("[ssap client] exchange mtu, mtu size: %d, version: %d.\n", param->mtu_size, param->version);
    ssapc_find_structure_param_t find_param = {0};
    find_param.type = SSAP_FIND_TYPE_PRIMARY_SERVICE;
    find_param.start_hdl = 1;
    find_param.end_hdl = 0xFFFF;
    ssapc_find_structure(0, conn_id, &find_param);
}
void sle_sample_find_structure_cbk(uint8_t client_id,
                                   uint16_t conn_id,
                                   ssapc_find_service_result_t *service,
                                   errcode_t status)
{
    osal_printk("[ssap client] find structure cbk client: %d conn_id:%d status: %d \n", client_id, conn_id, status);
    osal_printk("[ssap client] find structure start_hdl:[0x%02x], end_hdl:[0x%02x], uuid len:%d\r\n",
                service->start_hdl, service->end_hdl, service->uuid.len);
    if (service->uuid.len == UUID_16BIT_LEN) {
        osal_printk("[ssap client] structure uuid:[0x%02x][0x%02x]\r\n", service->uuid.uuid[INDEX14],
                    service->uuid.uuid[INDEX15]); /* 14 15: uuid index */
    } else {
        for (uint8_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            osal_printk("[ssap client] structure uuid[%d]:[0x%02x]\r\n", idx, service->uuid.uuid[idx]);
        }
    }
    g_find_service_result.start_hdl = service->start_hdl;
    g_find_service_result.end_hdl = service->end_hdl;
    memcpy_s(&g_find_service_result.uuid, sizeof(sle_uuid_t), &service->uuid, sizeof(sle_uuid_t));
}
void sle_sample_find_property_cbk(uint8_t client_id,
                                  uint16_t conn_id,
                                  ssapc_find_property_result_t *property,
                                  errcode_t status)
{
    ssapc_find_property_result.handle = property->handle;
    osal_printk(
        "[ssap client] find property cbk, client id: %d, conn id: %d, operate indication: %d, "
        "descriptors count: %d status:%d.\n",
        client_id, conn_id, property->operate_indication, property->descriptors_count, status);
    for (uint16_t idx = 0; idx < property->descriptors_count; idx++) {
        osal_printk("[ssap client] find property cbk, descriptors type [%d]: 0x%02x.\n", idx,
                    property->descriptors_type[idx]);
    }
    if (property->uuid.len == UUID_16BIT_LEN) {
        osal_printk("[ssap client] find property cbk, uuid: %02x %02x.\n", property->uuid.uuid[INDEX14],
                    property->uuid.uuid[INDEX15]); /* 14 15: uuid index */
    } else if (property->uuid.len == UUID_128BIT_LEN) {
        for (uint16_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            osal_printk("[ssap client] find property cbk, uuid [%d]: %02x.\n", idx, property->uuid.uuid[idx]);
        }
    }
}

void find_structure_cmp_cbk(uint8_t client_id,
                            uint16_t conn_id,
                            ssapc_find_structure_result_t *structure_result,
                            errcode_t status)
{
    unused(conn_id);
    osal_printk("[ssap client] find structure cmp cbk client id:%d status:%d type:%d uuid len:%d \r\n", client_id,
                status, structure_result->type, structure_result->uuid.len);
    if (structure_result->uuid.len == UUID_16BIT_LEN) {
        osal_printk("[ssap client] find structure cmp cbk structure uuid:[0x%02x][0x%02x]\r\n",
                    structure_result->uuid.uuid[INDEX14], structure_result->uuid.uuid[INDEX15]); /* 14 15: uuid index */
    } else {
        for (uint8_t idx = 0; idx < UUID_128BIT_LEN; idx++) {
            osal_printk("[ssap client] find structure cmp cbk structure uuid[%d]:[0x%02x]\r\n", idx,
                        structure_result->uuid.uuid[idx]);
        }
    }
}
void sle_sample_write_cfm_cbk(uint8_t client_id, uint16_t conn_id, ssapc_write_result_t *write_result, errcode_t status)
{
    osal_printk("[ssap client] write cfm cbk, client id: %d status:%d.\n", client_id, status);
    ssapc_read_req(0, conn_id, write_result->handle, write_result->type);
}
void sle_sample_read_cfm_cbk(uint8_t client_id, uint16_t conn_id, ssapc_handle_value_t *read_data, errcode_t status)
{
    osal_printk("[ssap client] read cfm cbk client id: %d conn id: %d status: %d\n", client_id, conn_id, status);
    osal_printk("[ssap client] read cfm cbk handle: %d, type: %d , len: %d\n", read_data->handle, read_data->type,
                read_data->data_len);
    for (uint16_t idx = 0; idx < read_data->data_len; idx++) {
        osal_printk("[ssap client] read cfm cbk[%d] 0x%02x\r\n", idx, read_data->data[idx]);
    }
}
void ssap_cbk_config(void)
{
    ssapc_callbacks.exchange_info_cb = exchange_info_cbk;
    ssapc_callbacks.find_structure_cb = sle_sample_find_structure_cbk;
    ssapc_callbacks.ssapc_find_property_cbk = sle_sample_find_property_cbk;
    ssapc_callbacks.find_structure_cmp_cb = find_structure_cmp_cbk;
    ssapc_callbacks.notification_cb = sle_notification_cbk;
}
//-------------------------ssap----------------------------//
void *sle_init(void)
{
    sle_seek_cbk_config();
    sle_announce_seek_register_callbacks(&sle_announce_seek_callbacks);
    sle_connection_cbk_config();
    sle_connection_register_callbacks(&sle_connection_callbacks);
    ssap_cbk_config();
    ssapc_register_callbacks(&ssapc_callbacks);
    enable_sle();
    return NULL;
}

void *combinedtask(void)
{
    CombinedTask();
    return NULL;
}


#define SLE_UUID_CLIENT_TASK_PRIO 24
#define SLE_UUID_CLIENT_STACK_SIZE 0x2000
#define MSGQUEUE_TASK_PRIO 27
#define MSGQUEUE_TASK_STACK_SIZE 0x1000
#define MQTT_TASK_PRIO 26
#define MQTT_TASK_STACK_SIZE 0x2000
#define SNTP_TASK_PRIO 28
#define SNTP_TASK_STACK_SIZE 0x1000
#define COMB_TASK_PRIO 28


static void sle_uuid_client_entry(void)
{
    // 创建消息队列
    MsgQueue_ID = osMessageQueueNew(MSG_QUEUE_NUMBER, sizeof(notify_data_t),
                                    NULL); // 消息队列中的消息个数，消息队列中的消息大小，属性
    if (MsgQueue_ID != NULL) {
        osal_printk("ID = %d, Create MsgQueue_ID is OK!\n", MsgQueue_ID);
    }
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)sle_init, 0, "sle_gatt_client", SLE_UUID_CLIENT_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SLE_UUID_CLIENT_TASK_PRIO);
        osal_kfree(task_handle);
    }

    task_handle = osal_kthread_create((osal_kthread_handler)queue_notification_deal_task, 0, "queue_deal",
                                      MSGQUEUE_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, MSGQUEUE_TASK_PRIO);
        osal_kfree(task_handle);
    }

    task_handle = osal_kthread_create((osal_kthread_handler)mqtt_task, 0, "mqtt", MQTT_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, MQTT_TASK_PRIO);
        osal_kfree(task_handle);
    }

    task_handle = osal_kthread_create((osal_kthread_handler)sntp_task, 0, "sntp", SNTP_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, SNTP_TASK_PRIO);
        osal_kfree(task_handle);
    }

    task_handle = osal_kthread_create((osal_kthread_handler)combinedtask, 0, "combinedtask", SNTP_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, COMB_TASK_PRIO);
        osal_kfree(task_handle);
    }



    osal_kthread_unlock();
}
/* Run the app entry. */
app_run(sle_uuid_client_entry);
