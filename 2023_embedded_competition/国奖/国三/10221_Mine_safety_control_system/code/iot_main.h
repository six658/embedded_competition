#ifndef IOT_MAIN
#define IOT_MAIN

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <hi_task.h>
#include <string.h>
#include <hi_wifi_api.h>
#include <hi_mux.h>
#include <hi_io.h>
#include <hi_gpio.h>
#include "iot_config.h"
#include "iot_log.h"
#include "iot_main.h"
#include "iot_profile.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "oled_fonts.h"
#include "oled_ssd1306.h"
#include <cJSON.h>
#include "iot_i2c.h"
#include "aht20.h"
#include "wifi_connect.h"
#include "my_uart.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include "hi_adc.h"
#include "oled_fonts.h"

#include "hi_i2c.h"
#include "hi_errno.h"
#include "ads1115.h"

#include "traffic.h"
#include "max30102.h"

#include "ds3231.h"

#include <netdb.h>
#include <time.h>
#include <fcntl.h>  // 用于 fcntl() 函数
#include <unistd.h> // 用于 close() 函数
#include <errno.h>  // 用于 errno 宏

#include <hi_types_base.h>
#include <hi_early_debug.h>

#include "hi_wifi_api.h"
//#include "wifi_sta.h"
#include "lwip/ip_addr.h"
#include "lwip/netifapi.h"

#include "lwip/sockets.h"

#include <sys/socket.h>
#include <arpa/inet.h>

#include <netdb.h>
#include <sys/types.h>

#include "ap_mode.h"
#include "udp_send_msg.h"

#define CONFIG_WIFI_SSID "HONOR" 

#define CONFIG_WIFI_PWD "1234567890" 


/* attribute initiative to report */
#define TAKE_THE_INITIATIVE_TO_REPORT
#define ONE_SECOND                          (1000)
/* oc request id */
#define CN_COMMADN_INDEX                    "commands/request_id="
#define WECHAT_SUBSCRIBE_LIGHT              "sos"
#define WECHAT_SUBSCRIBE_LIGHT_ON_STATE     "1"
#define WECHAT_SUBSCRIBE_LIGHT_OFF_STATE    "0"

#define THREAD_STACK_SIZE (1024 * 4)
#define THREAD_PRIO 24

#define THREAD_DELAY_1S 100
#define THREAD_DELAY_10MS 1

#define SEM_MAX_COUNT 4

#define CONFIG_APP_SERVERIP "121.36.42.100"

#define CONFIG_APP_SERVERPORT "1883"

#define CONFIG_APP_DEVICEID "631e8ce0cc49346c819add7b_demo" // 替换为注册设备后生成的deviceid

#define CONFIG_APP_DEVICEPWD "123456789" // 替换为注册设备后生成的密钥

#define CONFIG_APP_LIFETIME 60 //  seconds

#define CONFIG_QUEUE_TIMEOUT (5 * 1000)

#define PPG_DATA_THRESHOLD 100000 
#define MSGQUEUE_COUNT 16
#define MSGQUEUE_SIZE 10
#define CLOUD_TASK_STACK_SIZE (1024 * 10)
#define CLOUD_TASK_PRIO 24
#define SENSOR_TASK_STACK_SIZE (1024 * 4)
#define SENSOR_TASK_PRIO 25
#define TASK_DELAY 3
#define I2C_DATA_RATE  (400 * 1000)

typedef enum {
    en_msg_cmd = 0,
    en_msg_report,
} en_msg_type_t;

typedef struct {
    char *request_id;
    char *payload;
} cmd_t;

typedef struct {
    char Longitude[10];
    char Latitude[9];
    float hum;
    float tmp;
    float mq2;
    float mq4;
    float mq7;
    float hu_tmp;
    int sos;
    int dishat;
    int X;
    int Y;
    int AnchorA;
    int AnchorB;
    int AnchorC;
    int AnchorD;
} report_t;

typedef struct {
    en_msg_type_t msg_type;
    union {
        cmd_t cmd;
        report_t report;
    } msg;
} app_msg_t;

typedef struct {
    osMessageQueueId_t app_msg;
    int connected;
    int beep;
} app_cb_t;
static app_cb_t g_app_cb;


/* 从ntp服务器上获取时间 */
typedef signed char esp_char;
typedef unsigned long long esp_tstamp;
typedef unsigned int esp_tdist;

typedef struct _ESP_NPTINFO  /* NTP报文格式 */
{
    char         version;   		/* 版本号 */
    char         leap;       		/* 闰秒标识器 */
    char         mode;       		/* 模式 */
    char         stratum;    		/* 层 */
    char         poll;        		/* 连续信息之间的最大间隔 */
    esp_char   precision; 		/* 本地时钟精度 */
    esp_tdist  rootdelay; 		/* 主参考源之间往返的总共时延 */
    esp_tdist  rootdisp;  		/* 主参考源有关的名义错误 */
    char         refid;       		/* 标识符 */
    esp_tstamp reftime;   		/* 参考时间戳 */
    esp_tstamp org;       		/* 原始时间戳 */
    esp_tstamp rec;        		/* 接受时间戳 */
    esp_tstamp xmt;        		/* 传送时间戳 */
} ESP_NPTINFO;
#endif  // IOT_MAIN