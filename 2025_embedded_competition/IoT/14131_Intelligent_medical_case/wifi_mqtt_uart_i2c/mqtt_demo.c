/*
 * Copyright (c) 2024 Beijing HuaQingYuanJian Education Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
//mqtt
#include <stdlib.h>
#include "soc_osal.h"
#include "app_init.h"
#include "cmsis_os2.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common_def.h"
#include "MQTTClientPersistence.h"
#include "MQTTClient.h"
#include "errcode.h"
#include "wifi/wifi_connect.h"
//i2c
#include "pinctrl.h"
#include "i2c.h"
#include "osal_debug.h"
#include "mconfig.h"
#include "pinctrl_porting.h"

#define I2C_MASTER_BUS_ID                 1
#define CONFIG_I2C_MASTER_BUS_ID2         2
#define CONFIG_I2C_MASTER_BUS_ID3         3
#define I2C_MASTER_ADDR                   0x0
#define I2C_SET_BAUDRATE                  100000
#define I2C_MASTER_PIN_MODE               2
#define tmp_reg_addr                      0x48//define TMP102's register address
#define tmp_confi_reg                     0x01//define  TMP102's configuration register 
#define temperature_reg                   0x00//define TMP102's temperature register 
#define tmpsensitivty                     0.0625//a constant to change raw data into degree celsius

#define I2C_TASK_STACK_SIZE               0x1000
#define I2C_TASK_DURATION_MS              1000
#define I2C_TASK_PRIO                     (osPriority_t)(17)

//i2c

//uart
#include "uart.h"
#include "watchdog.h"
#include "hal_gpio.h"
#include "gpio.h"


#define UART_BAUDRATE                      9600
#define UART_DATA_BITS                     3
#define UART_STOP_BITS                     1
#define UART_PARITY_BIT                    0
#define UART_TRANSFER_SIZE                 22
#define UART_send_size                     22
#define CONFIG_UART_INT_WAIT_MS            5
#define CONFIG_UART_TXD_PIN                8
#define CONFIG_UART_RXD_PIN                7
#define CONFIG_UART_BUS_ID                 2
#define CONFIG_UART_POLL_TRANSFER_MODE     1
#define UART_RX_CAR_SIZE                   5

#define UART_TASK_STACK_SIZE               0x1000
#define UART_TASK_DURATION_MS              1000
#define UART_TASK_PRIO                     (osPriority_t)(17)
#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
static uint8_t g_app_uart_tx_buff[UART_send_size];
char update_tx_buf [22];
#endif
static uint8_t g_app_uart_rx_buff[UART_TRANSFER_SIZE] = { 0 };
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
static uint8_t g_app_uart_int_rx_flag = 0;
#endif
static uart_buffer_config_t g_app_uart_buffer_config = {
    .rx_buffer = g_app_uart_rx_buff,
    .rx_buffer_size = UART_TRANSFER_SIZE
};

//全局变量
float real_tmp = 0.0; 
float Hum =0.0; 
int light =0;
char g_msg[128];      



//uart
static void app_uart_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_UART_TXD_PIN, PIN_MODE_2);
    uapi_pin_set_mode(CONFIG_UART_RXD_PIN, PIN_MODE_2);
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
        .tx_pin = CONFIG_UART_TXD_PIN,
        .rx_pin = CONFIG_UART_RXD_PIN,
        .cts_pin = PIN_NONE,
        .rts_pin = PIN_NONE
    };
    uapi_uart_deinit(CONFIG_UART_BUS_ID); 
    uapi_uart_init(CONFIG_UART_BUS_ID, &pin_config, &attr, NULL, &g_app_uart_buffer_config);

}

#if defined(CONFIG_UART_INT_TRANSFER_MODE)
static void app_uart_read_int_handler(const void *buffer, uint16_t length, bool error)
{
    unused(error);
    if (buffer == NULL || length == 0) {
        osal_printk("uart%d int mode transfer illegal data!\r\n", CONFIG_UART_BUS_ID);
        return;
    }

    uint8_t *buff = (uint8_t *)buffer;
    if (memcpy_s(g_app_uart_rx_buff, length, buff, length) != EOK) {
        osal_printk("uart%d int mode data copy fail!\r\n", CONFIG_UART_BUS_ID);
        return;
    }
    g_app_uart_int_rx_flag = 1;
}

static void app_uart_write_int_handler(const void *buffer, uint32_t length, const void *params)
{
    unused(params);
    uint8_t *buff = (void *)buffer;
    for (uint32_t i = 0; i < length; i++) {
        osal_printk("uart%d write data[%d] = %d\r\n", CONFIG_UART_BUS_ID, i, buff[i]);
    }
    
}
#endif

static void *uart_task(const char *arg)
{
    unused(arg);
    /* UART pinmux. */
    app_uart_init_pin();

    /* UART init config. */
    app_uart_init_config();

#if defined(CONFIG_UART_INT_TRANSFER_MODE)
    osal_printk("uart%d int mode register receive callback start!\r\n", CONFIG_UART_BUS_ID);
    if (uapi_uart_register_rx_callback(CONFIG_UART_BUS_ID, UART_RX_CONDITION_FULL_OR_IDLE,
                                       1, app_uart_read_int_handler) == ERRCODE_SUCC) {
        osal_printk("uart%d int mode register receive callback succ!\r\n", CONFIG_UART_BUS_ID);
    }
#endif

    while (1) {
        osal_msleep(UART_TASK_DURATION_MS);
#if defined(CONFIG_UART_POLL_TRANSFER_MODE)
        osal_printk("uart%d poll mode send start!, len = %d\r\n", CONFIG_UART_BUS_ID, sizeof(g_app_uart_rx_buff));
        (void)uapi_watchdog_kick();
        snprintf(update_tx_buf, sizeof(update_tx_buf), "page1.t5.txt=\"%.01f\"", real_tmp);
        int send_len = snprintf(update_tx_buf, sizeof(update_tx_buf), "page1.t5.txt=\"%.01f\"", real_tmp);
// 检查是否溢出
        update_tx_buf[send_len++] = (char)0xFF;
        update_tx_buf[send_len++] = (char)0xFF;
        update_tx_buf[send_len++] = (char)0xFF;
        memcpy(g_app_uart_tx_buff, update_tx_buf, send_len);
            //uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_buff, send_len, 0);
        
       // memcpy(g_app_uart_tx_buff, update_tx_buf, len+1 ); // +1 拷贝结尾的 '\0'，如果需要
        printf("%s\n",g_app_uart_tx_buff);
        if (uapi_uart_write(CONFIG_UART_BUS_ID, g_app_uart_tx_buff, UART_send_size, 0) == UART_TRANSFER_SIZE) {
            osal_printk("uart%d poll mode send back succ!\r\n", CONFIG_UART_BUS_ID);
        }
        if (uapi_uart_read(CONFIG_UART_BUS_ID, g_app_uart_rx_buff, UART_TRANSFER_SIZE, 0) > 0) {
            osal_printk("uart%d poll mode receive succ!, g_app_uart_rx_buff = %s\r\n", CONFIG_UART_BUS_ID,
                        g_app_uart_rx_buff);
        }
    #endif
#if defined(CONFIG_UART_INT_TRANSFER_MODE)
        while (g_app_uart_int_rx_flag != 1) {
            osal_msleep(CONFIG_UART_INT_WAIT_MS);
        }
        g_app_uart_int_rx_flag = 0;
        osal_printk("uart%d int mode send back!\r\n", CONFIG_UART_BUS_ID);
        if (uapi_uart_write_int(CONFIG_UART_BUS_ID, g_app_uart_rx_buff, UART_TRANSFER_SIZE, 0,
                                app_uart_write_int_handler) == ERRCODE_SUCC) {
            osal_printk("uart%d int mode send back succ!\r\n", CONFIG_UART_BUS_ID);
        }
#endif
    }

    return NULL;
}

static void uart_entry(void)
{
    uapi_pin_set_mode(2, PIN_MODE_0);
    uapi_gpio_set_dir(2, GPIO_DIRECTION_OUTPUT);
    uapi_gpio_set_val(2, GPIO_LEVEL_LOW);
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)uart_task, 0, "UartTask", UART_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, UART_TASK_PRIO);
        osal_kfree(task_handle);
    }
    /*char stringcmp[2];
    stringcmp[0]=g_app_uart_rx_buff;
    stringcmp[1]="F";*/
    if (strcmp((const char *)g_app_uart_rx_buff, "F")==1)
    {
        uapi_gpio_set_val(2, GPIO_LEVEL_HIGH);
        osal_msleep(1000);
        uapi_gpio_set_val(2, GPIO_LEVEL_LOW);
    }
    
    osal_kthread_unlock();
}
//uart




//i2c
static void app_i2c_init_pin(void)
{
    /* I2C pinmux. */
    uapi_pin_set_mode(15, I2C_MASTER_PIN_MODE); 
    uapi_pin_set_mode(16, I2C_MASTER_PIN_MODE);      
    uapi_pin_set_pull(15, PIN_PULL_TYPE_UP);
    uapi_pin_set_pull(16, PIN_PULL_TYPE_UP);
}

uint16_t TMP_HUM_LIGHT_RecvData(void)
{
    uint8_t data [1]= {temperature_reg};
    i2c_data_t i2cData = {0};
    i2cData.send_buf = data;
    i2cData.send_len = 1;
    uint32_t retval = uapi_i2c_master_write(I2C_MASTER_BUS_ID, (uint16_t)tmp_reg_addr, &i2cData);
    //printf("retval is %ld\n", retval);
    if (retval != 0) {
        printf("读取前的I2cWrite(%02X) failed, %0X!\n", i2cData.send_buf[1], retval);
        return retval;
    }
    uint8_t tmpdata [4]={0};
    i2c_data_t Reci_tmpdata = {0};
    Reci_tmpdata.receive_buf = tmpdata;
    Reci_tmpdata.receive_len = sizeof(tmpdata);
    uapi_i2c_master_read(I2C_MASTER_BUS_ID, (uint16_t)tmp_reg_addr, &Reci_tmpdata);

    real_tmp = ((int)tmpdata[0] << 4 | (int)tmpdata[1] >> 4)*tmpsensitivty;
    printf("Temperature is %d.%04d\r\n",(int)real_tmp, (int)((real_tmp - (int)real_tmp)*10000));
    return 0;
}

static uint32_t tmp_init(void)// define a function to initialize TMP102
{
    uint16_t dev_addr = tmp_reg_addr;
    uint8_t buffer[3] = {(uint8_t)tmp_confi_reg, (uint8_t)0x60, (uint8_t)0xA0};
    i2c_data_t data ={0};
    data.send_buf = buffer;
    data.send_len = sizeof(buffer);
    uint32_t retval = uapi_i2c_master_write(CONFIG_I2C_MASTER_BUS_ID, dev_addr, &data);
    printf("retval is %ld\n", retval);
    if (retval != 0) {
        printf("I2cWrite(%02X) failed, %0X!\n", data.send_buf[1], retval);
        return retval;
    }
    return 0;

}


static void *i2c_master_task(const char *arg)
{
    unused(arg);

    uint32_t baudrate = I2C_SET_BAUDRATE;
    uint8_t hscode = I2C_MASTER_ADDR;

    /* I2C master init config. */
    uapi_i2c_master_init(CONFIG_I2C_MASTER_BUS_ID, baudrate, hscode);
    app_i2c_init_pin();
    tmp_init();

    while (1) {
        osal_msleep(I2C_TASK_DURATION_MS);
        TMP_HUM_LIGHT_RecvData();
    }
    return NULL;
}

static void i2c_master_entry(void)
{
    osThreadAttr_t attr;

    attr.name = "I2cMasterTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = I2C_TASK_STACK_SIZE;
    attr.priority = I2C_TASK_PRIO;

    if (osThreadNew((osThreadFunc_t)i2c_master_task, NULL, &attr) == NULL) {
        /* Create task fail. */
    }
}

//i2c

//mqtt

osThreadId_t mqtt_init_task_id; // mqtt订阅数据任务

#define SERVER_IP_ADDR "broker.emqx.io"
#define SERVER_IP_PORT 8084
#define CLIENT_ID "ADMIN"

#define MQTT_TOPIC_SUB "/ylxc"
#define MQTT_TOPIC_PUB "/ylxc"

//char *g_msg = "{\"Temp\":real_tmp,\"Hum\":49,\"Light\":330,\"Led\":0,\"Beep\":1}";
MQTTClient client;
volatile MQTTClient_deliveryToken deliveredToken;
extern int MQTTClient_init(void);
/* 回调函数，处理消息到达 */
void delivered(void *context, MQTTClient_deliveryToken dt)
{
    unused(context);
    printf("Message with token value %d delivery confirmed\n", dt);
    deliveredToken = dt;
}

/* 回调函数，处理接收到的消息 */
int messageArrived(void *context, char *topicname, int topiclen, MQTTClient_message *message)
{
    unused(context);
    unused(topiclen);
    printf("Message arrived on topic: %s\n", topicname);
    printf("Message: %.*s\n", message->payloadlen, (char *)message->payload);
    return 1; // 表示消息已被处理
}

/* 回调函数，处理连接丢失 */
void connlost(void *context, char *cause)
{
    unused(context);
    printf("Connection lost: %s\n", cause);
}
/* 消息订阅 */
int mqtt_subscribe(const char *topic)
{
    printf("subscribe start\r\n");
    MQTTClient_subscribe(client, topic, 1);
    return 0;
}

int mqtt_publish(const char *topic, char *g_msg)
{
    MQTTClient_message pubmsg = MQTTClient_message_initializer;
    MQTTClient_deliveryToken token;
    int ret = 0;
    pubmsg.payload = g_msg;
    pubmsg.payloadlen = (int)strlen(g_msg);
    pubmsg.qos = 1;
    pubmsg.retained = 0;
    ret = MQTTClient_publishMessage(client, topic, &pubmsg, &token);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("mqtt_publish failed\r\n");
    }
    printf("mqtt_publish(), the payload is %s, the topic is %s\r\n", g_msg, topic);
    return ret;
}
static errcode_t mqtt_connect(void)
{
    int ret;
    MQTTClient_connectOptions conn_opts = MQTTClient_connectOptions_initializer;
    /* 初始化MQTT客户端 */
    MQTTClient_init();
    /* 创建 MQTT 客户端 */
    ret = MQTTClient_create(&client, SERVER_IP_ADDR, CLIENT_ID, MQTTCLIENT_PERSISTENCE_NONE, NULL);
    if (ret != MQTTCLIENT_SUCCESS) {
        printf("Failed to create MQTT client, return code %d\n", ret);
        return ERRCODE_FAIL;
    }
    conn_opts.keepAliveInterval = 60; /* 60: 保活时间  */
    conn_opts.cleansession = 1;
    // 绑定回调函数
    MQTTClient_setCallbacks(client, NULL, connlost, messageArrived, delivered);

    // 尝试连接
    if ((ret = MQTTClient_connect(client, &conn_opts)) != MQTTCLIENT_SUCCESS) {
        printf("Failed to connect, return code %d\n", ret);
        MQTTClient_destroy(&client); // 连接失败时销毁客户端
        return ERRCODE_FAIL;
    }
    printf("Connected to MQTT broker!\n");
    osDelay(200); /* 200: 延时2s  */
    // 订阅MQTT主题
    mqtt_subscribe(MQTT_TOPIC_SUB);
    while (1) {
        osDelay(100); /* 100: 延时1s  */
        snprintf(g_msg, sizeof(g_msg), "{\"Temp\":%.01f,\"Hum\":%.01f,\"Light\":%d,\"Car\":0}", real_tmp, Hum, light);
        mqtt_publish(MQTT_TOPIC_PUB, g_msg);
    }

    return ERRCODE_SUCC;
}
void mqtt_init_task(const char *argument)
{
    unused(argument);
    wifi_connect();
    osDelay(200); /* 200: 延时2s  */
    mqtt_connect();
}

static void network_wifi_mqtt_example(void)
{
    printf("Enter network_wifi_mqtt_example()!");

    osThreadAttr_t options;
    options.name = "mqtt_init_task";
    options.attr_bits = 0;
    options.cb_mem = NULL;
    options.cb_size = 0;
    options.stack_mem = NULL;
    options.stack_size = 0x3000;
    options.priority = osPriorityNormal;

    mqtt_init_task_id = osThreadNew((osThreadFunc_t)mqtt_init_task, NULL, &options);
    if (mqtt_init_task_id != NULL) {
        printf("ID = %d, Create mqtt_init_task_id is OK!", mqtt_init_task_id);
    }
}

/* Run the i2c_master_entry. */
app_run(i2c_master_entry);
/* Run the wifi. */
app_run(network_wifi_mqtt_example);
/* Run the uart_entry. */
app_run(uart_entry);