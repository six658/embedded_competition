#include "pinctrl.h"
#include "common_def.h"
#include "soc_osal.h"
#include "app_init.h"
#include "gpio.h"
#include "motor.h"
#include "tb.h"
#include "ds18b20.h"
#include "ph.h"
#include "uart.h"
#include "watchdog.h"
#include "mqtt_demo.h"
#include "wifi_connect.h"
#include "cjson_demo.h"
#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "myuart.h"
#include "string.h"

#define ADDRESS "tcp://5844bea542.st1.iotda-device.cn-north-4.myhuaweicloud.com:1883"
#define CLIENTID "68025d379314d11851135d88_dev1_0_0_2025041905"
#define TOPIC "MQTT Examples"
#define PAYLOAD "Hello World!"
#define QOS 1

#define CONFIG_WIFI_SSID "Tanyuantao" // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD "272761qa"    // 要连接的WiFi 热点密码
#define TIMEOUT 10000L
#define MSG_MAX_LEN 28
#define MSG_QUEUE_SIZE 32

#define DEMO_TASK_PRIO 24
#define DEMO_TASK_STACK_SIZE 0x4000 // 增大栈空间
#define MAX_READ_RETRIES 3

// static unsigned long g_msg_queue = 0;
extern volatile MQTTClient_deliveryToken deliveredtoken;
extern char *g_username; // deviceId or nodeId
extern char *g_password;
extern MQTTClient client;
extern int MQTTClient_init(void);

extern uint8_t g_app_uart_rx_buff;

extern _SaveData Save_Data;
static int demo_task(const char *arg)
{
    unused(arg);
    uapi_gpio_init();
    uart_init();
    osal_printk("TS task started\r\n");

    int ret1, ret2;
    float tb;
    float ph;
    MQTT_msg *report_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    ret1 = mqtt_connect();
    if (ret1 != 0) {
        printf("connect failed, result %d\n", ret1);
    }
    osal_msleep(1000); // 1000等待连接成功
    char *cmd_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/commands/#");
    ret2 = mqtt_subscribe(cmd_topic);
    if (ret2 < 0) {
        printf("subscribe topic error, result %d\n", ret2);
    }
    // 订阅主题的命令
    char *report_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/properties/report");

    while (1) {
        uart_proc();
        ph = ph_get();
        tb = ts_get_tb();
        report_msg->msg_type = EN_MSG_REPORT;
        if ((report_msg != NULL) && (ph != 0) && (tb != 0)) {
            sprintf(report_msg->ph, "%.2f", ph);
            sprintf(report_msg->turbidity, "%.2f", tb);
            strcpy(report_msg->gpsdata,Save_Data.GPS_Buffer);
            printf("ph = %s, turbidity= %s\r\n", report_msg->ph, report_msg->turbidity);
            mqtt_publish(report_topic, report_msg);
        }
        osal_msleep(1000); // 1000等待连接成功
    }
    osal_kfree(report_msg);
    return 0;
}

static void demo_entry(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)demo_task, 0, "DemoTask", DEMO_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, DEMO_TASK_PRIO);
    }
    osal_kthread_unlock();
}

app_run(demo_entry);
