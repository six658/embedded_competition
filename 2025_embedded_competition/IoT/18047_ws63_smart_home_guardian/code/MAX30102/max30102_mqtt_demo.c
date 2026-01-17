#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cmsis_os2.h"
#include "osal_debug.h"
#include "los_memory.h"
#include "los_task.h"
#include "soc_osal.h"
#include "app_init.h"
#include "common_def.h"
#include "../../../../vendor/HiHope_NearLink_DK_WS63E_V03/demo/mqtt/wifi/wifi_connect.h"
#include "watchdog.h"
#include "sensor/max30102.h"
#include "cloud/max30102_cloud.h"
#include "cloud/max30102_cloud_config.h"
#include "driver/i2c.h"
#include "driver/watchdog.h"
#include "errcode.h"

// I2C配置常量
#define I2C_MASTER_ADDR 0x0
#define I2C_SET_BANDRATE 400000

#define MAX30102_MQTT_TASK_PRIO 24
#define MAX30102_MQTT_TASK_STACK_SIZE 0x2000
#define MSG_QUEUE_SIZE 32
#define MSG_MAX_LEN 128

static unsigned long g_msg_queue;
static bool cloud_initialized = false;

// 消息结构体
typedef struct {
    int msg_type;
    max30102_data_t sensor_data;
    char *receive_payload;
} max30102_mqtt_msg_t;

// MAX30102数据采集任务
void max30102_sensor_task_entry(void)
{
    uint32_t retval = 0;
    uint8_t heart_rate = 0;
    uint8_t spo2 = 0;
    float temperature = 0.0f;
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;
    max30102_data_t sensor_data;
    max30102_mqtt_msg_t *mqtt_msg;
    
    printf("[MAX30102] 传感器数据采集任务启动\r\n");
    
    // 初始化I2C
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);
    if (ret != 0) {
        printf("[MAX30102] I2C初始化失败，错误码: %0x\r\n", ret);
        return;
    }
    printf("[MAX30102] I2C初始化成功\r\n");
    
    // 初始化MAX30102传感器
    while (MAX30102_Init() != 0) {
        printf("[MAX30102] MAX30102传感器初始化失败!\r\n");
        osDelay(100);
    }
    printf("[MAX30102] MAX30102传感器初始化成功\r\n");
    
    // 开始测量
    MAX30102_StartMeasurement();
    printf("[MAX30102] 开始测量，请将手指放在传感器上...\r\n");
    
    uint32_t sample_count = 0;
    
    while (1) {
        // 读取FIFO数据并添加到缓冲区
        max30102_data_t fifo_data[4]; // 读取4个样本
        retval = MAX30102_ReadFIFO(fifo_data, 4);
        if (retval == 0) {
            int i;
            for (i = 0; i < 4; i++) {
                MAX30102_AddData(fifo_data[i].red_led, fifo_data[i].ir_led);
                // 打印原始数据用于调试
                printf("[MAX30102] Sample %d: Red=%lu, IR=%lu\r\n", i, fifo_data[i].red_led, fifo_data[i].ir_led);
            }
            sample_count += 4;
        } else {
            printf("[MAX30102] 读取FIFO失败: %d\r\n", retval);
        }
        
        // 获取心率和血氧饱和度（每10个样本计算一次）
        if (sample_count >= 10) {
            retval = MAX30102_GetHeartRateAndSpO2(&heart_rate, &spo2);
            if (retval != 0) {
                printf("[MAX30102] 获取心率和血氧饱和度失败!\r\n");
            }
            sample_count = 0; // 重置计数器
        }
        
        // 获取温度
        retval = MAX30102_GetTemperature(&temperature);
        if (retval != 0) {
            printf("[MAX30102] 获取温度失败!\r\n");
        }
        
        // 准备传感器数据
        sensor_data.red_led = fifo_data[0].red_led;
        sensor_data.ir_led = fifo_data[0].ir_led;
        sensor_data.heart_rate = heart_rate;
        sensor_data.spo2 = spo2;
        sensor_data.temperature = temperature;
        
        // 打印测量结果
        printf("[MAX30102] === 测量结果 ===\r\n");
        printf("[MAX30102] 心率: %d BPM\r\n", heart_rate);
        printf("[MAX30102] 血氧: %d%%\r\n", spo2);
        printf("[MAX30102] 温度: %d.%02d C\r\n", (int)temperature, (int)(temperature * 100) % 100);
        printf("[MAX30102] 红光值: %lu\r\n", sensor_data.red_led);
        printf("[MAX30102] 红外光值: %lu\r\n", sensor_data.ir_led);
        printf("[MAX30102] 云端状态: %s\r\n", cloud_initialized ? "已连接" : "未连接");
        printf("[MAX30102] =================\r\n");
        
        // 创建MQTT消息并发送到队列
        mqtt_msg = osal_kmalloc(sizeof(max30102_mqtt_msg_t), 0);
        if (mqtt_msg != NULL) {
            mqtt_msg->msg_type = MAX30102_MSG_REPORT;
            mqtt_msg->sensor_data = sensor_data;
            mqtt_msg->receive_payload = NULL;
            
            uint32_t ret = osal_msg_queue_write_copy(g_msg_queue, mqtt_msg, sizeof(max30102_mqtt_msg_t), OSAL_WAIT_FOREVER);
            if (ret != 0) {
                printf("[MAX30102] 发送消息到队列失败，错误码: %x\r\n", ret);
                osal_kfree(mqtt_msg);
            }
        }
        
        // 延时1秒
        osDelay(1000);
    }
}

// MQTT云端任务
void max30102_mqtt_task_entry(void)
{
    max30102_mqtt_msg_t *report_msg = NULL;
    int ret = 0;
    uint32_t resize = sizeof(max30102_mqtt_msg_t);
    
    printf("[MQTT] MQTT云端任务启动\r\n");
    
    // 连接WiFi
    wifi_connect(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    
    // 初始化云端功能
    ret = max30102_cloud_init();
    if (ret != 0) {
        printf("[MQTT] 云端初始化失败，错误码: %d\r\n", ret);
        return;
    }
    
    // 连接云端
    ret = max30102_cloud_connect();
    if (ret != 0) {
        printf("[MQTT] 云端连接失败，错误码: %d\r\n", ret);
        return;
    }
    
    cloud_initialized = true;
    printf("[MQTT] 云端连接成功\r\n");
    
    // 处理消息队列
    while (1) {
        ret = osal_msg_queue_read_copy(g_msg_queue, &report_msg, &resize, OSAL_WAIT_FOREVER);
        if (ret != 0) {
            printf("[MQTT] 读取消息队列失败，错误码: %x\r\n", ret);
            break;
        }
        
        if (report_msg != NULL) {
            switch (report_msg->msg_type) {
                case MAX30102_MSG_REPORT:
                    if (cloud_initialized) {
                        printf("[MQTT] 上传数据到云端...\r\n");
                        ret = max30102_cloud_upload_data(&report_msg->sensor_data);
                        if (ret == 0) {
                            printf("[MQTT] 数据上传成功!\r\n");
                        } else {
                            printf("[MQTT] 数据上传失败，错误码: %d\r\n", ret);
                            cloud_initialized = false;
                        }
                    }
                    break;
                    
                default:
                    break;
            }
            osal_kfree(report_msg);
        }
        
        osDelay(100);
    }
}

// 主入口函数
static void max30102_mqtt_sample_entry(void)
{
    uint32_t ret;
    
    printf("[MAIN] MAX30102 MQTT云端接入示例启动\r\n");
    
    // 禁用看门狗
    uapi_watchdog_disable();
    
    // 创建消息队列
    ret = osal_msg_queue_create("max30102_mqtt", MSG_QUEUE_SIZE, &g_msg_queue, 0, MSG_MAX_LEN);
    if (ret != OSAL_SUCCESS) {
        printf("[MAIN] 创建消息队列失败，错误码: %x\r\n", ret);
        return;
    }
    printf("[MAIN] 消息队列创建成功，队列ID: %d\r\n", g_msg_queue);
    
    // 创建传感器数据采集任务
    osal_task *sensor_task_handle = NULL;
    osal_kthread_lock();
    sensor_task_handle = osal_kthread_create((osal_kthread_handler)max30102_sensor_task_entry, 0, 
                                           "Max30102SensorTask", MAX30102_MQTT_TASK_STACK_SIZE);
    if (sensor_task_handle != NULL) {
        osal_kthread_set_priority(sensor_task_handle, MAX30102_MQTT_TASK_PRIO);
        osal_kfree(sensor_task_handle);
    }
    
    // 创建MQTT云端任务
    osal_task *mqtt_task_handle = NULL;
    mqtt_task_handle = osal_kthread_create((osal_kthread_handler)max30102_mqtt_task_entry, 0, 
                                         "Max30102MqttTask", MAX30102_MQTT_TASK_STACK_SIZE);
    if (mqtt_task_handle != NULL) {
        osal_kthread_set_priority(mqtt_task_handle, MAX30102_MQTT_TASK_PRIO);
        osal_kfree(mqtt_task_handle);
    }
    osal_kthread_unlock();
    
    printf("[MAIN] MAX30102 MQTT云端接入示例启动完成\r\n");
}

/* 运行MAX30102 MQTT云端接入示例 */
app_run(max30102_mqtt_sample_entry); 