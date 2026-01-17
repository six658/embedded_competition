#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "MQTTClient.h"
#include "MQTTClientPersistence.h"
#include "osal_debug.h"
#include "MQTTClient.h"
#include "los_memory.h"
#include "los_task.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "cmsis_os2.h"
#include "wifi/wifi_connect.h"
#include "watchdog.h"
#include "environment/ssd1306.h"
#include "environment/ssd1306_fonts.h"
#include "cjson/cjson_demo.h"
#include "environment/aht20_test.h"
#include "mqtt_demo.h"
#include "uart.h"
#include "pinctrl.h"
#include "gpio.h"
#include "hal_gpio.h"
#define UART_BAUDRATE 9600
#define UART_DATA_BITS 3
#define UART_STOP_BITS 1
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 30
#define CONFIG_UART1_TXD_PIN 15
#define CONFIG_UART1_RXD_PIN 16
#define CONFIG_UART1_PIN_MODE 1
#define CONFIG_UART1_BUS_ID 1
#define CONFIG_UART_INT_WAIT_MS 5
#define UART_TASK_STACK_SIZE 0x1000
#define UART_TASK_DURATION_MS 1000
#define UART_TASK_PRIO 17
static uint8_t g_app_uart_tx_buff_1[UART_TRANSFER_SIZE] = {0xFD, 0x00, 0x1B, 0x01, 0x00, 0xB5, 0xB1, 0xC7, 0xB0, 0xD7, 0xB4, 0xCC, 0xAC, 0xCE, 0xAA, 0xBA, 0xEC, 0xB5, 0xC6, 0xA3, 0xAC, 0xC7, 0xEB, 0xCE, 0xF0, 0xD7, 0xDF, 0xB6, 0xAF, 0xDA};
static uint8_t g_app_uart_tx_buff_2[UART_TRANSFER_SIZE] = {0xFD, 0x00, 0x19, 0x01, 0x00, 0xB5, 0xB1, 0xC7, 0xB0, 0xD7, 0xB4, 0xCC, 0xAC, 0xCE, 0xAA, 0xBB, 0xC6, 0xB5, 0xC6, 0xA3, 0xAC, 0xC7, 0xEB, 0xB5, 0xC8, 0xB4, 0xFD, 0xE8};
static uint8_t g_app_uart_tx_buff_3[UART_TRANSFER_SIZE] = {0xFD, 0x00, 0x1B, 0x01, 0x00, 0xB5, 0xB1, 0xC7, 0xB0, 0xD7, 0xB4, 0xCC, 0xAC, 0xCE, 0xAA, 0xC2, 0xCC, 0xB5, 0xC6, 0xA3, 0xAC, 0xBF, 0xC9, 0xD2, 0xD4, 0xCD, 0xA8, 0xD0, 0xD0, 0x94};
static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = {0};
#define CONFIG_UART_INT_TRANSFER_MODE 1
static uint8_t g_app_uart_int_rx_flag = 1;
#define BUTTON_GPIO 6
#define BUTTON_TASK_STACK_SIZE 0x1000
#define BUTTON_TASK_PRIO 17
#define ZHEN_GPIO 7
#define ADDRESS ""
#define CLIENTID ""
#define TOPIC ""
#define PAYLOAD ""
#define QOS 1
#define CONFIG_WIFI_SSID ""
#define CONFIG_WIFI_PWD ""
#define MQTT_STA_TASK_PRIO 24
#define MQTT_STA_TASK_STACK_SIZE 0x1000
#define TIMEOUT 10000L
#define MSG_MAX_LEN 28
#define MSG_QUEUE_SIZE 32
static unsigned long g_msg_queue;
volatile MQTTClient_deliveryToken deliveredtoken;
char *g_username = "";
char *g_password = "";
MQTTClient client;
extern int MQTTClient_init(void;
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};
static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART1_TXD_PIN, CONFIG_UART1_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART1_RXD_PIN, CONFIG_UART1_PIN_MODE);
}
static void app_uart_init_config(void)
{
    uart_attr_t attr = {
        .baud_rate = UART_BAUDRATE,
        .data_bits = UART_DATA_BITS,
        .stop_bits = UART_STOP_BITS,
        .parity = UART_PARITY_BIT
    };
    uart_pin_config_t pin_config = {
        .tx_pin = CONFIG_UART1_TXD_PIN,
        .rx_pin = CONFIG_UART1_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE};
    uapi_uart_deinit(CONFIG_UART1_BUS_ID);
    int res = uapi_uart_init(CONFIG_UART1_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
    if (res != 0)
    {
        printf("uart init failed res = %02x\r\n", res);
    }
}
static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0)
    {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART1_BUS_ID);
        return;
    }
    uint8_t *buff = (uint8_t *)buffer;
    if (memcpy_s(g_app_uart_rx_buff, length, buff, length) != EOK)
    {
        osal_printk("uart%d int mode data copy fail!\r\n", CONFIG_UART1_BUS_ID);
        return;
    }
    osal_printk("uart write data = %s\r\n", buff);
    g_app_uart_int_rx_flag = 1;
}
static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    uint8_t *buff = (void *)buffer;
    for (uint8_t i = 0; i < length; i++)
    {
        osal_printk("uart%d write data[%d] = %d\r\n", CONFIG_UART1_BUS_ID, i, buff[i]);
    }
}
static void uart_task(int message)
{
    app_uart_init_pin();
    app_uart_init_config();
    osal_printk("uart%d int mode register receive callback start!\r\n", CONFIG_UART1_BUS_ID);
    if (uapi_uart_register_rx_callback(CONFIG_UART1_BUS_ID, UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE, 1,
                                       app_uart_read_int_handler) == ERRCODE_SUCC)
    {
        osal_printk("uart%d int mode register receive callback succ!\r\n", CONFIG_UART1_BUS_ID);
    }
    osal_printk("uart%d int mode send back!\r\n", CONFIG_UART1_BUS_ID);
    int message_1 = 3;
    message_1 = message;
    printf("message_1的值is%d", message_1);
    switch (message_1)
    {
    case 0:
        if (uapi_uart_write_int(CONFIG_UART1_BUS_ID, g_app_uart_tx_buff_1, UART_TRANSFER_SIZE, 0,
                                app_uart_write_int_handler) == ERRCODE_SUCC)
        {
            osal_printk("uart%d int mode send back succ!\r\n", CONFIG_UART1_BUS_ID);
        }
        break;
    case 1:
        if (uapi_uart_write_int(CONFIG_UART1_BUS_ID, g_app_uart_tx_buff_2, UART_TRANSFER_SIZE, 0,
                                app_uart_write_int_handler) == ERRCODE_SUCC)
        {
            osal_printk("uart%d int mode send back succ!\r\n", CONFIG_UART1_BUS_ID);
        }
        break;
    case 2:
        if (uapi_uart_write_int(CONFIG_UART1_BUS_ID, g_app_uart_tx_buff_3, UART_TRANSFER_SIZE, 0,
                                app_uart_write_int_handler) == ERRCODE_SUCC)
        {
            osal_printk("uart%d int mode send back succ!\r\n", CONFIG_UART1_BUS_ID);
        }
        break;
    default:
        break;
    }
}
void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\r\n", dt);
    deliveredtoken = dt;
}
int msgArrved(void *context, char *topic_name, int topic_len, MQTTClient_message *message)
{
    unused(context);
    unused(topic_len);
    MQTT_msg *receive_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    printf("mqtt_message_arrive() success, the topic is %s, the payload is %s \n", topic_name, message->payload);
    receive_msg->msg_type = EN_MSG_PARS;
    receive_msg->receive_payload = message->payload;
    uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, receive_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
    if (ret != 0)
    {
        printf("ret = %#x\r\n", ret);
        osal_kfree(receive_msg);
        return -1;
    }
    return 1;
}
void connlost(void *context, char *cause)
{
    unused(context);
    printf("mqtt_connection_lost() error, cause: %s\n", cause);
}
int mqtt_subscribe(const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, QOS);
    return 0;
}
int mqtt_publish(const char *topic, MQTT_msg *report_msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;
    char *msg = make_json("environment", report_msg->temp, report_msg->humi);
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;
    rc = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS)
    {
        printf("mqtt_publish failed\r\n");
    }
    printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);
    osal_kfree(msg);
    msg = NULL;
    return rc;
}
int mqtt_connect(void)
{
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    int rc;
    printf("start mqtt sync subscribe...\r\n");
    MQTTClient_init();
    MQTTClient_create(&client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    conn_opts.keepAliveInterval = 120;
    conn_opts.cleansession = 1;
    if (g_username != NULL)
    {
        conn_opts.username = g_username;
        conn_opts.password = g_password;
    }
    MQTTClient_setCallbacks(client, NULL, connlost, msgArrved, delivered);
    if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS)
    {
        printf("Failed to connect, return code %d\n", rc);
        return -1;
    }
    printf("connect success\r\n");
    return rc;
}
static int g_ledState = 11;
static void gpio_callback_func(pin_t pin, uintptr_t param)
{
    UNUSED(pin);
    UNUSED(param);
    MQTT_msg *mqtt_msg;
    mqtt_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    if (mqtt_msg == NULL)
    {
        printf("Memory allocation failed\r\n");
    }
    g_ledState = g_ledState + 1;
    printf("按钮 按下");
    printf("g_ledState=%d", g_ledState);
    mqtt_msg->msg_type = EN_MSG_REPORT;
    if (mqtt_msg != NULL)
    {
        strncpy(mqtt_msg->temp, "1.00", sizeof(mqtt_msg->temp));
        strncpy(mqtt_msg->humi, "5.00", sizeof(mqtt_msg->humi));
        printf("get_sign = %s, get_coin= %s\r\n", mqtt_msg->temp, mqtt_msg->humi);
        uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, mqtt_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
        char *report_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/properties/report");
        mqtt_publish(report_topic, mqtt_msg);
        if (ret != 0)
        {
            printf("ret = %#x\r\n", ret);
            osal_kfree(mqtt_msg);
        }
    }
    osal_msleep(1000);
    osal_kfree(mqtt_msg);
}
int mqtt_task(void)
{
    uapi_pin_set_mode(BUTTON_GPIO, HAL_PIO_FUNC_GPIO);
    uapi_pin_set_pull(BUTTON_GPIO, PIN_PULL_TYPE_UP);
    uapi_gpio_set_dir(BUTTON_GPIO, GPIO_DIRECTION_INPUT);
    errcode_t butten_ret = uapi_gpio_register_isr_func(
        BUTTON_GPIO,
        GPIO_INTERRUPT_FALLING_EDGE,
        gpio_callback_func
    );
    if (butten_ret != 0)
    {
        uapi_gpio_unregister_isr_func(BUTTON_GPIO);
    }
    MQTT_msg *report_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    int ret = 0;
    uint32_t resize = 32;
    char *beep_status = NULL;
    int beep_value = 0;
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    ret = mqtt_connect();
    if (ret != 0)
    {
        printf("connect failed, result %d\n", ret);
    }
    osal_msleep(1000);
    char *cmd_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/commands/#");
    ret = mqtt_subscribe(cmd_topic);
    if (ret < 0)
    {
        printf("subscribe topic error, result %d\n", ret);
    }
    char *report_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/properties/report");
    while (1)
    {
        ret = osal_msg_queue_read_copy(g_msg_queue, report_msg, &resize, OSAL_WAIT_FOREVER);
        if (ret != 0)
        {
            printf("queue_read ret = %#x\r\n", ret);
            osal_kfree(report_msg);
            break;
        }
        if (report_msg != NULL)
        {
            printf("report_msg 值 is %s", report_msg);
            printf("report_msg->msg_type = %d, report_msg->temp = %s\r\n", report_msg->msg_type, report_msg->temp);
            switch (report_msg->msg_type)
            {
            case EN_MSG_PARS:
                beep_status = parse_json(report_msg->receive_payload);
                break;
            case EN_MSG_REPORT:
                break;
        }
        osal_msleep(1000);
    }
    return ret;
}
void environment_task_entry(void)
{
}
static void mqtt_sample_entry(void)
{
    uint32_t ret;
    uapi_watchdog_disable();
    ret = osal_msg_queue_create("name", MSG_QUEUE_SIZE, &g_msg_queue, 0, MSG_MAX_LEN);
    if (ret != OSAL_SUCCESS)
    {
        printf("create queue failure!,error:%x\n", ret);
    }
    printf("create the queue success! queue_id = %d\n", g_msg_queue);
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)mqtt_task, 0, "MqttDemoTask", MQTT_STA_TASK_STACK_SIZE);
    if (task_handle != NULL)
    {
        osal_kthread_set_priority(task_handle, MQTT_STA_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}
app_run(mqtt_sample_entry);