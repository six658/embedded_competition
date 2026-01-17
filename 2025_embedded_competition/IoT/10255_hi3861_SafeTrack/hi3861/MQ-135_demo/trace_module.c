/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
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
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio_ex.h"
#include "iot_gpio.h"  
#include "iot_adc.h"
#include "hi_adc.h"
#include "iot_errno.h"
#include "trace_module.h"
#include "pca9555.h"

/* LED颜色定义 */
#define LED_OFF     0x00    // 关闭所有灯


/* 时间控制定义 */ 
#define DELAY_MS1   1000  // 短延时1秒
#define DELAY_MS2    2000  // 长延时2秒


// MQ-2传感器配置
#define SMOKE_DIGITAL_PIN     IOT_IO_NAME_GPIO_2  // 数字输出引脚
#define SMOKE_ANALOG_CHANNEL  IOT_ADC_CHANNEL_5   // 模拟输入通道

// 烟雾阈值
#define SMOKE_DIGITAL_THRESHOLD   0      // 数字输出低电平表示检测到烟雾
#define SMOKE_ANALOG_THRESHOLD    250   // 需要根据实际测试调整

// 报警LED配置
#define ALARM_LED_PIN         PCA9555_PART1_OUTPUT

typedef struct {
    bool smoke_detected;
    uint16_t analog_value;
} SmokeData;

static SmokeData g_smoke_data = {
    .smoke_detected = false,
    .analog_value = 0
};

osMutexId_t smoke_mutex;


// 初始化烟雾传感器
void smoke_sensor_init(void) {
    // 初始化数字输入引脚
    IoSetFunc(SMOKE_DIGITAL_PIN, IOT_IO_FUNC_GPIO_2_GPIO);
    IoTGpioSetDir(SMOKE_DIGITAL_PIN, IOT_GPIO_DIR_IN);
    
    // 初始化ADC通道 (模拟输入)
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_11, IOT_GPIO_DIR_IN);
    //初始化车灯
    PCA9555Init();
    SetPCA9555GpioValue(PCA9555_PART1_IODIR, PCA9555_OUTPUT);
    SetPCA9555GpioValue(PCA9555_PART1_OUTPUT, LED_OFF);

}

// 读取烟雾传感器数据
void read_smoke_sensor(void) {
    unsigned short analog_data = 0;
    IotGpioValue digital_value;
    
    // 读取数字值
    IoTGpioGetInputVal(SMOKE_DIGITAL_PIN, &digital_value);
    
    // 读取模拟值
    int ret = AdcRead(SMOKE_ANALOG_CHANNEL, &analog_data, IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, 0xF0);
    if (ret != HI_ERR_SUCCESS) {
        printf("ADC read failed\n");
    }
    
    // 更新全局数据
    osMutexAcquire(smoke_mutex, osWaitForever);
    g_smoke_data.smoke_detected = (digital_value == SMOKE_DIGITAL_THRESHOLD) || (analog_data > SMOKE_ANALOG_THRESHOLD);
    g_smoke_data.analog_value = analog_data;
    osMutexRelease(smoke_mutex);
    
    // 控制报警LED
    if (g_smoke_data.smoke_detected) {
        SetPCA9555GpioValue(ALARM_LED_PIN, 0x09);//红灯
    } else {
        SetPCA9555GpioValue(ALARM_LED_PIN, 0x12);//绿灯
    }
    
    printf("Smoke Sensor - Digital: %d, Analog: %d\n", digital_value, analog_data);
}

// 烟雾检测任务
void SmokeDetectionTask(void *arg) {
    (void)arg;
    
    while (1) {
        read_smoke_sensor();
        
        // 如果检测到烟雾，执行报警操作
        osMutexAcquire(smoke_mutex, osWaitForever);
        if (g_smoke_data.smoke_detected) {
            printf("Danger! Smoke detected! Analog value: %d\n", g_smoke_data.analog_value);
            // 这里可以添加其他报警逻辑，如蜂鸣器、网络报警等
        }
        osMutexRelease(smoke_mutex);
        
        osDelay(1000); // 1秒检测一次
    }
}

// 主入口函数
void SmokeExampleEntry(void) {
    // 初始化互斥锁
    smoke_mutex = osMutexNew(NULL);
    if (smoke_mutex == NULL) {
        printf("Failed to create smoke mutex\n");
        return;
    }
    
    // 初始化硬件
    smoke_sensor_init();
    osDelay(100); // 等待100ms初始化完成
    
    // 创建烟雾检测线程
    osThreadAttr_t attr = {
        .name = "SmokeDetectionTask",
        .stack_size = 2048,
        .priority = osPriorityNormal,
    };
    
    if (osThreadNew(SmokeDetectionTask, NULL, &attr) == NULL) {
        printf("Failed to create SmokeDetectionTask!\n");
    }
}

APP_FEATURE_INIT(SmokeExampleEntry);