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
#include "wifi_connect.h"
#include "watchdog.h"
#include "ssd1306.h"
#include "ssd1306_fonts.h"
#include "cjson_demo.h"
#include "aht20_test.h"
#include "aht20.h"
#include "pwm_demo.h"
#include "mqtt_demo.h"
#include "hal_gpio.h"
#include "gpio.h"

#include "pinctrl.h"
#include "uart.h"
#include "osal_debug.h"
#include "soc_osal.h"



#define ADDRESS "tcp://f8b3551cb2.st1.iotda-device.cn-north-4.myhuaweicloud.com"
#define CLIENTID "67f514ea5367f573f780e2b4_147852369_0_0_2025070204"
#define TOPIC "MQTT Examples"
#define PAYLOAD "Hello World!"
#define QOS 1

#define CONFIG_WIFI_SSID "987"       // 要连接的WiFi 热点账号
#define CONFIG_WIFI_PWD "zsy54321" // 要连接的WiFi 热点密码
#define MQTT_STA_TASK_PRIO 24
#define MQTT_STA_TASK_STACK_SIZE 0x1000
#define TIMEOUT 10000L
#define MSG_MAX_LEN 28
#define MSG_QUEUE_SIZE 32


#define UART_BAUDRATE 115200
#define UART_DATA_BITS 3
#define UART_STOP_BITS 1
#define UART_PARITY_BIT 0
#define UART_TRANSFER_SIZE 18
#define CONFIG_UART1_TXD_PIN 15
#define CONFIG_UART1_RXD_PIN 16
//#define CONFIG_SWIC_PIN 0

#define CONFIG_UART1_PIN_MODE 1
#define CONFIG_UART1_BUS_ID 1
#define CONFIG_UART_INT_WAIT_MS 5

#define UART_TASK_STACK_SIZE 0x1000
#define UART_TASK_DURATION_MS 1000
#define UART_TASK_PRIO 17

char data1[6][10] = {0};
int data_count = 0;
int first_count = 0;
int second_count = 0;
bool uart_finish_flag = false;

typedef struct {
    char first[128];
    char second[128];
} uart_msg;

uart_msg msg = {0};

static unsigned long g_msg_queue;
volatile MQTTClient_deliveryToken deliveredtoken;
char *g_username = "67f514ea5367f573f780e2b4_147852369"; // deviceId or nodeId
char *g_password = "b9f457f6bd7165d2642e5d8c2acc933888882996d4be963e0c09fcc9de34a771";
MQTTClient client;
extern int MQTTClient_init(void);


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
    if (ret != 0) {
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

//建立大项“book” 小项在cjson中
int mqtt_publish(const char *topic, MQTT_msg *report_msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int rc = 0;
    char *msg = make_json("book", report_msg->temp, report_msg->humi);//加长
    pubmsg.payload = msg;
    pubmsg.payloadlen = (int)strlen(msg);
    pubmsg.qos = QOS;
    pubmsg.retained = 0;
    rc = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (rc != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish failed\r\n");
    }
    printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", msg, topic);
    osal_kfree(msg);
    msg = NULL;
    return rc;
}

//登录（不动）
int mqtt_connect(void)
{
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    int rc;
    printf("start mqtt sync subscribe...\r\n");
    MQTTClient_init();
    MQTTClient_create(&client, ADDRESS, CLIENTID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    conn_opts.keepAliveInterval = 120; // 保持间隔为120秒，每120秒发送一次消息
    conn_opts.cleansession = 1;
    if (g_username != NULL) {
        conn_opts.username = g_username;
        conn_opts.password = g_password;
    }
    MQTTClient_setCallbacks(client, NULL, connlost, msgArrved, delivered);
    if ((rc = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
        printf("Failed to connect, return code %d\n", rc);
        return -1;
    }
    printf("connect success\r\n");
    return rc;
}


static uint8_t g_app_uart_tx_buff[UART_TRANSFER_SIZE] = "hello uart1";
static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = {0};

static uint8_t g_app_uart_int_rx_flag = 0;

static uart_buffer_config_t g_app_uart_buffer_config = {.rx_buffer = g_app_uart_rx_buff,
                                                        .rx_buffer_size = UART_TRANSFER_SIZE};

static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART1_TXD_PIN, CONFIG_UART1_PIN_MODE);
    uapi_pin_set_mode(CONFIG_UART1_RXD_PIN, CONFIG_UART1_PIN_MODE);
}

static void app_uart_init_config(void)
{
    uart_attr_t attr = {.baud_rate = UART_BAUDRATE,
                        .data_bits = UART_DATA_BITS,
                        .stop_bits = UART_STOP_BITS,
                        .parity = UART_PARITY_BIT};

    uart_pin_config_t pin_config = {.tx_pin = S_MGPIO0, .rx_pin = S_MGPIO1, .cts_pin = PIN_NONE, .rts_pin = PIN_NONE};
    uapi_uart_deinit(CONFIG_UART1_BUS_ID); // 重点，UART初始化之前需要去初始化，否则会报0x80001044
    int res = uapi_uart_init(CONFIG_UART1_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);
    if (res != 0) {
        printf("uart init failed res = %02x\r\n", res);
    }
}

static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);



    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART1_BUS_ID);
        return;
    }

    uint8_t *buff = (uint8_t *)buffer;
    if (memcpy_s(g_app_uart_rx_buff, length, buff, length) != EOK) {
        osal_printk("uart%d int mode data copy fail!\r\n", CONFIG_UART1_BUS_ID);
        return;
    }
    osal_printk("uart write data = %s\r\n", buff);

    char writtenbuff[1000];

    memcpy(writtenbuff, buff, length);

    writtenbuff[length] = '\0'; // 添加字符串结束
    /*
    osal_printk("uart !!!!!!! data = %s\r\n", writtenbuff);
    osal_printk("data_count : %d\n", data_count);
    osal_printk("data[%d] = %s\n", data_count - 1, data[data_count - 1]);
*/
    if (data_count != 6) {

        strncpy(data1[data_count], writtenbuff + 1, 2); // 从receive的第2个字符开始复制2个字符到data
        data1[data_count][2] = '\0';

        if (strcmp(data1[data_count], data1[data_count - 1]) != 0 && strcmp(data1[data_count], "ai") != 0 &&
            strcmp(data1[data_count], "ou") != 0 && strcmp(data1[data_count], "un") != 0 &&
            strcmp(data1[data_count], "nd") != 0 && strcmp(data1[data_count], "il") != 0 &&
            strcmp(data1[data_count], "fo") != 0 && strcmp(data1[data_count], "fa") != 0
            && strcmp(data1[data_count], "no") != 0) {
            if (first_count < 3) {
                strcat(msg.first, data1[data_count]);
                strcat(msg.first, "_");
                first_count++;
            } else if (second_count < 3) {
                strcat(msg.second, data1[data_count]);
                strcat(msg.second, "_");
                second_count++;
            }

            osal_printk("first = %s\n", msg.first);
            osal_printk("second = %s\n", msg.second);
            data_count = data_count + 1;
            osal_printk("data[%d] = %s\n", data_count - 1, data1[data_count - 1]);
        }
    } 
    
    

    g_app_uart_int_rx_flag = 1;
}

static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    uint8_t *buff = (void *)buffer;
    for (uint8_t i = 0; i < length; i++) {
        osal_printk("uart%d write data[%d] = %d\r\n", CONFIG_UART1_BUS_ID, i, buff[i]);
    }
}

void *uart_task(const char *arg)
{
    unused(arg);
    /* UART pinmux. */
    app_uart_init_pin();
    /* UART init config. */
    app_uart_init_config();


    osal_printk("uart%d int mode register receive callback start!\r\n", CONFIG_UART1_BUS_ID);
    if (uapi_uart_register_rx_callback(CONFIG_UART1_BUS_ID, UART_RX_CONDITION_FULL_OR_SUFFICIENT_DATA_OR_IDLE, 1,
                                       app_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", CONFIG_UART1_BUS_ID);
    }

    while (1) {
        osal_mdelay(UART_TASK_DURATION_MS);


        while (g_app_uart_int_rx_flag != 1) {
            osal_mdelay(CONFIG_UART_INT_WAIT_MS);
        }
        g_app_uart_int_rx_flag = 0;
        osal_printk("uart%d int mode send back!\r\n", CONFIG_UART1_BUS_ID);
        if (uapi_uart_write_int(CONFIG_UART1_BUS_ID, g_app_uart_tx_buff, UART_TRANSFER_SIZE, 0,
                                app_uart_write_int_handler) == ERRCODE_SUCC) {
            osal_printk("uart%d int mode send back succ!\r\n", CONFIG_UART1_BUS_ID);
        }

        if (data_count >= 6) {

        uapi_uart_deinit(CONFIG_UART1_BUS_ID);

        uapi_pin_deinit();
        uapi_pin_init();
uapi_pin_set_mode(CONFIG_UART1_TXD_PIN, 2); // 或者 0
uapi_pin_set_mode(CONFIG_UART1_RXD_PIN, 2);

uapi_pin_set_mode(7, 0);
uapi_gpio_set_dir(7, GPIO_DIRECTION_OUTPUT);
uapi_gpio_set_val(7, GPIO_LEVEL_HIGH);

uart_finish_flag = true;
        osal_mdelay(1000);
        break;

    }

    }
    return NULL;
}


//connect -> subscribe -> 有收发 beep 无 publish 上传
int mqtt_task(void)
{
    
    while(1)
    {
        if (uart_finish_flag == true)
        break;
    }
    
    osal_printk("mqtt start !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\r\n");
    MQTT_msg *report_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    int ret = 0;
    uint32_t resize = 32;
    char *beep_status = NULL;
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    ret = mqtt_connect();
    if (ret != 0) {
        printf("connect failed, result %d\n", ret);
    }
    osal_msleep(1000); // 1000等待连接成功
    char *cmd_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/commands/#");
    ret = mqtt_subscribe(cmd_topic);
    if (ret < 0) {
        printf("subscribe topic error, result %d\n", ret);
    }
    char *report_topic = combine_strings(3, "$oc/devices/", g_username, "/sys/properties/report");
    while (1) {
        ret = osal_msg_queue_read_copy(g_msg_queue, report_msg, &resize, OSAL_WAIT_FOREVER);
        if (ret != 0) {
            printf("queue_read ret = %#x\r\n", ret);
            osal_kfree(report_msg);
            break;
        }
        if (report_msg != NULL) {
            printf("report_msg->msg_type = %d, report_msg->temp = %s\r\n", report_msg->msg_type, report_msg->temp);
            switch (report_msg->msg_type) {
                case EN_MSG_PARS:
                    beep_status = parse_json(report_msg->receive_payload);
                    pwm_task(beep_status);

if(strcmp(beep_status, data1[0]) == 0)
                    {
                      
                       switch (data1[0][0])
                       {
                       case 'W':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Working: 1,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                        case 'D':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Doing: 1,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'L':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Living: 1,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'A':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Android: 1,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'C':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("C#: 1,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       default:
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Just Pub: 1,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       }
                    }
                    else if(strcmp(beep_status,data1[1]) == 0)
                    {
                        switch (data1[1][0])
                       {
                       case 'W':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Working: 1,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                        case 'D':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Doing: 1,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'L':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Living: 1,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'A':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Android: 1,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'C':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("C#: 1,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       default:
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Just Pub: 1,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       }
                    }
                     else if(strcmp(beep_status,data1[2]) == 0)
                    {
                       
                        switch (data1[2][0])
                       {
                       case 'W':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Working: 1,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                        case 'D':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Doing: 1,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'L':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Living: 1,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'A':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Android: 1,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'C':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("C#: 1,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       default:
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Just Pub: 1,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       }
                    }
                    else if(strcmp(beep_status,data1[3]) == 0)
                    {
                       
                        switch (data1[3][0])
                       {
                       case 'W':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Working: 2,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                        case 'D':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Doing: 2,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'L':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Living: 2,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'A':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Android: 2,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'C':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("C#: 2,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       default:
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Just Pub: 2,1", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       }
                    }
                    else if(strcmp(beep_status,data1[4]) == 0)
                    {
                       
                        switch (data1[4][0])
                       {
                       case 'W':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Working: 2,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                        case 'D':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Doing: 2,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'L':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Living: 2,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'A':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Android: 2,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'C':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("C#: 2,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       default:
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Just Pub: 2,2", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       }
                    }
                    else if(strcmp(beep_status,data1[5]) == 0)
                    {
                       
                        switch (data1[5][0])
                       {
                       case 'W':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Working: 2,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                        case 'D':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Doing: 2,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'L':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Living: 2,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'A':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Android: 2,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                         case 'C':
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("C#: 2,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       default:
                        ssd1306_init();
                        ssd1306_set_cursor(32, 32);
                        ssd1306_draw_string("Just Pub: 2,3", g_font_6x8, WHITE);
                        ssd1306_update_screen();
                        break;
                       }
                    }
                    break;
                    
                case EN_MSG_REPORT:
                    mqtt_publish(report_topic, report_msg);
                    break;
                default:
                    break;
            }
            osal_kfree(report_msg);
        }
        osal_msleep(1000); // 1000等待连接成功
    }
    return ret;
}


void environment_task_entry(void)
{
        while(1)
    {
        if (uart_finish_flag == true)
        break;
    }
    osal_printk("mqtt start !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!\r\n");
    MQTT_msg *mqtt_msg;
    environment_msg aht_msg;
    mqtt_msg = osal_kmalloc(sizeof(MQTT_msg), 0);
    // 检查内存分配
    if (mqtt_msg == NULL) {
        printf("Memory allocation failed\r\n");
    }
    aht20_init();
    pwm_init();
    while (1) {
        aht20_test_task(&aht_msg);
        mqtt_msg->msg_type = EN_MSG_REPORT;

        if ((mqtt_msg != NULL) && (aht_msg.temperature != 0) && (aht_msg.humidity != 0)) {
            sprintf(mqtt_msg->temp, "%s", msg.first);
            sprintf(mqtt_msg->humi, "%s", msg.second);
            printf("first = %s, second= %s\r\n", mqtt_msg->temp, mqtt_msg->humi);
            uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, mqtt_msg, sizeof(MQTT_msg), OSAL_WAIT_FOREVER);
            if (ret != 0) {
                printf("ret = %#x\r\n", ret);
                osal_kfree(mqtt_msg);
                break;
            }
        }
        osal_msleep(1000); // 1000ms读取数据
    }
    osal_kfree(mqtt_msg);
}


static void mqtt_sample_entry(void)
{
    
    uint32_t ret;
    uapi_watchdog_disable();
    ret = osal_msg_queue_create("name", MSG_QUEUE_SIZE, &g_msg_queue, 0, MSG_MAX_LEN);
    if (ret != OSAL_SUCCESS) {
        printf("create queue failure!,error:%x\n", ret);
    }
    printf("create the queue success! queue_id = %d\n", g_msg_queue);

    osal_task *task_handle = NULL;
    osal_task *env_task_handle = NULL;
    osal_task *uart_task_handle = NULL;

    osal_kthread_lock();
    
    task_handle = osal_kthread_create((osal_kthread_handler)mqtt_task, 0, "MqttDemoTask", MQTT_STA_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, MQTT_STA_TASK_PRIO);
        osal_kfree(task_handle);
    }
    
    env_task_handle =
        osal_kthread_create((osal_kthread_handler)environment_task_entry, 0, "EnvDemoTask", MQTT_STA_TASK_STACK_SIZE);
    if (env_task_handle != NULL) {
        osal_kthread_set_priority(env_task_handle, MQTT_STA_TASK_PRIO);
        osal_kfree(env_task_handle);
    }

    uart_task_handle = osal_kthread_create((osal_kthread_handler)uart_task, 0, "UartTask", UART_TASK_STACK_SIZE);
    if (uart_task_handle != NULL) {
        osal_kthread_set_priority(uart_task_handle, UART_TASK_PRIO);
        osal_kfree(uart_task_handle);
    }

    osal_kthread_unlock();
    
}

/* Run the udp_client_sample_task. */
app_run(mqtt_sample_entry);