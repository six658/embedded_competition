/*
 * Copyright (c) 2024 HiSilicon Technologies CO., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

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
#include "sensor/max30102.h"
#include "driver/i2c.h"
#include "driver/watchdog.h"
#include "errcode.h"
#include "pinctrl.h"
#include "cloud/max30102_cloud.h"
#include "cloud/max30102_cloud_config.h"
#include <unistd.h>
#include "middleware/services/wifi/wifi_device.h"
#include "middleware/services/wifi/wifi_device_config.h"
#include "middleware/services/wifi/wifi_linked_info.h"

#define CONFIG_I2C_SCL_MASTER_PIN 15
#define CONFIG_I2C_SDA_MASTER_PIN 16
#define CONFIG_I2C_MASTER_PIN_MODE 2
#define I2C_MASTER_ADDR 0x0
#define I2C_SLAVE1_ADDR 0x57
#define I2C_SET_BANDRATE 400000
#define I2C_TASK_STACK_SIZE 0x1000
#define I2C_TASK_PRIO 17
#define CLOUD_TASK_STACK_SIZE 0x2000
#define CLOUD_TASK_PRIO 24

void app_i2c_init_pin(void)
{
    uapi_pin_set_mode(CONFIG_I2C_SCL_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
    uapi_pin_set_mode(CONFIG_I2C_SDA_MASTER_PIN, CONFIG_I2C_MASTER_PIN_MODE);
}

// WiFi连接函数
int connect_wifi(const char* ssid, const char* password) {
    // 初始化WiFi
    errcode_t ret = wifi_init();
    if (ret != ERRCODE_SUCC) {
        printf("WiFi初始化失败，错误码: %d\n", ret);
        return -1;
    }
    
    // 启用STA模式
    ret = wifi_sta_enable();
    if (ret != ERRCODE_SUCC) {
        printf("WiFi STA启用失败，错误码: %d\n", ret);
        return -1;
    }
    
    // 配置WiFi连接参数
    wifi_sta_config_stru config;
    memset(&config, 0, sizeof(config));
    strncpy((char*)config.ssid, ssid, WIFI_MAX_SSID_LEN - 1);
    strncpy((char*)config.pre_shared_key, password, WIFI_MAX_KEY_LEN - 1);
    config.security_type = WIFI_SEC_TYPE_WPA2PSK;
    config.ip_type = DHCP;
    
    // 连接WiFi
    ret = wifi_sta_connect(&config);
    if (ret != ERRCODE_SUCC) {
        printf("WiFi连接失败，错误码: %d\n", ret);
        return -1;
    }
    
    printf("WiFi连接请求已发送，SSID: %s\n", ssid);
    
    // 等待连接完成
    int timeout = 10;
    while (timeout > 0) {
        wifi_linked_info_stru wifi_info;
        ret = wifi_sta_get_ap_info(&wifi_info);
        
        if (ret == ERRCODE_SUCC && wifi_info.conn_state == WIFI_CONNECTED) {
            printf("WiFi连接成功，SSID: %s\n", wifi_info.ssid);
            return 0;
        }
        
        sleep(1);
        timeout--;
    }
    
    printf("WiFi连接超时\n");
    return -1;
}

void Max30102SimpleTestTask(void)
{
    uint32_t retval = 0;
    uint8_t heart_rate = 0;
    uint8_t spo2 = 0;
    float temperature = 0.0f;
    uint32_t baudrate = I2C_SET_BANDRATE;
    uint32_t hscode = I2C_MASTER_ADDR;
    max30102_data_t sensor_data;
    uint32_t upload_counter = 0;
    bool cloud_initialized = false;
    
    printf("MAX30102 Simple Test with Cloud Upload Starting...\r\n");
    
    // 连接WiFi
    retval = connect_wifi(CONFIG_WIFI_SSID, CONFIG_WIFI_PWD);
    if (retval != 0) {
        printf("WiFi连接失败，将只进行本地测试\r\n");
    } else {
        printf("WiFi连接成功，将启用云端上传功能\r\n");
    }
    
    // 初始化I2C引脚
    app_i2c_init_pin();
    
    // 初始化I2C
    errcode_t ret = uapi_i2c_master_init(1, baudrate, hscode);
    if (ret != 0) {
        printf("I2C init failed, ret = %0x\r\n", ret);
        return;
    }
    
    printf("I2C initialized successfully\r\n");
    
    // 初始化MAX30102
    while (MAX30102_Init() != 0) {
        printf("MAX30102 sensor init failed!\r\n");
        osDelay(100);
    }
    
    printf("MAX30102 initialized successfully\r\n");
    
    // 如果WiFi连接成功，初始化云端上传功能
    if (retval == 0) {
    retval = max30102_cloud_init();
        if (retval == 0) {
    printf("Cloud upload initialized successfully\r\n");
    
    // 连接云端
    retval = max30102_cloud_connect();
            if (retval == 0) {
                printf("Cloud connected successfully\r\n");
                cloud_initialized = true;
            } else {
                printf("Cloud connection failed, will retry later\r\n");
            }
        } else {
            printf("Cloud upload init failed!\r\n");
        }
    }
    
    // 开始测量
    MAX30102_StartMeasurement();
    
    printf("MAX30102 measurement started!\r\n");
    printf("Place your finger on the sensor...\r\n");
    
    uint32_t sample_count = 0;
    uint32_t cloud_retry_counter = 0;
    
    while (1) {
        // 读取FIFO数据并添加到缓冲区
        max30102_data_t fifo_data[4]; // 读取4个样本
        retval = MAX30102_ReadFIFO(fifo_data, 4);
        if (retval == 0) {
            int i;
            for (i = 0; i < 4; i++) {
                MAX30102_AddData(fifo_data[i].red_led, fifo_data[i].ir_led);
                // 打印原始数据用于调试
                printf("Sample %d: Red=%lu, IR=%lu\r\n", i, fifo_data[i].red_led, fifo_data[i].ir_led);
            }
            sample_count += 4;
        } else {
            printf("Read FIFO failed: %d\r\n", retval);
        }
        
        // 获取心率和血氧饱和度（每10个样本计算一次）
        if (sample_count >= 10) {
            retval = MAX30102_GetHeartRateAndSpO2(&heart_rate, &spo2);
            if (retval != 0) {
                printf("Get heart rate and spo2 failed!\r\n");
            }
            sample_count = 0; // 重置计数器
        }
        
        // 获取温度
        retval = MAX30102_GetTemperature(&temperature);
        if (retval != 0) {
            printf("Get temperature failed!\r\n");
        }
        
        // 准备传感器数据
        sensor_data.red_led = fifo_data[0].red_led;
        sensor_data.ir_led = fifo_data[0].ir_led;
        sensor_data.heart_rate = heart_rate;
        sensor_data.spo2 = spo2;
        sensor_data.temperature = temperature;
        
        // 打印测量结果
        printf("=== MAX30102 Measurement Results ===\r\n");
        printf("Heart Rate: %d BPM\r\n", heart_rate);
        printf("SpO2: %d%%\r\n", spo2);
        printf("Temperature: %d.%02d C\r\n", (int)temperature, (int)(temperature * 100) % 100);
        printf("Red LED: %lu\r\n", sensor_data.red_led);
        printf("IR LED: %lu\r\n", sensor_data.ir_led);
        printf("Cloud Status: %s\r\n", cloud_initialized ? "Connected" : "Disconnected");
        printf("=====================================\r\n");
        
        // 每5秒上传一次数据到云端
        upload_counter++;
        if (upload_counter >= 5) {
            if (cloud_initialized) {
            printf("Uploading data to cloud...\r\n");
                retval = max30102_cloud_upload_data(&sensor_data);
            if (retval == 0) {
                printf("Data uploaded to cloud successfully!\r\n");
                } else {
                    printf("Cloud upload failed! Error: %d\r\n", retval);
                    cloud_initialized = false;
                }
            } else {
                // 尝试重新连接云端
                cloud_retry_counter++;
                if (cloud_retry_counter >= 6) { // 每30秒尝试一次
                    printf("Attempting to reconnect to cloud...\r\n");
                    retval = max30102_cloud_connect();
                    if (retval == 0) {
                        printf("Cloud reconnected successfully!\r\n");
                        cloud_initialized = true;
                        cloud_retry_counter = 0;
                    } else {
                        printf("Cloud reconnection failed\r\n");
                    }
                }
            }
            upload_counter = 0;
        }
        
        // 延时1秒
        osDelay(1000);
    }
}

void Max30102SimpleTest(void)
{
    osal_task *task_handle = NULL;
    osal_kthread_lock();
    task_handle = osal_kthread_create((osal_kthread_handler)Max30102SimpleTestTask, 0, "Max30102SimpleTask", I2C_TASK_STACK_SIZE);
    if (task_handle != NULL) {
        osal_kthread_set_priority(task_handle, I2C_TASK_PRIO);
        osal_kfree(task_handle);
    }
    osal_kthread_unlock();
}

app_run(Max30102SimpleTest); 