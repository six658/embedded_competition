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
#include "ssd1306.h"
#include "pca9555.h"
#include "motor_control.h"
#include "trace_module.h"

// 固定速度参数
#define FIXED_FORWARD_SPEED   15
#define FIXED_FORWARD_SPEED1  30
#define FIXED_TURN_SPEED      20

// 固定传感器阈值
#define LEFT_SENSOR_THRESHOLD  790
#define RIGHT_SENSOR_THRESHOLD 890

typedef struct {
    int left_value;
    int right_value;
} SensorData;

typedef struct {
    bool car_started;
} ControlData;

static ControlData g_control = {
    .car_started = false
};

osMutexId_t control_mutex;

void LeftLED(void) {
    PCA_WriteReg(PCA9555_REG_OUT1, LEFT_LED);
}

void RightLed(void) {
    PCA_WriteReg(PCA9555_REG_OUT1, RIGHT_LED);
}

void LedOff(void) {
    PCA_WriteReg(PCA9555_REG_OUT1, LED_OFF);
}

void trace_module_init(void) {
    IoSetFunc(IOT_IO_NAME_GPIO_7, IOT_IO_FUNC_GPIO_7_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_7, IOT_GPIO_DIR_IN);
    IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_GPIO);
    IoTGpioSetDir(IOT_IO_NAME_GPIO_12, IOT_GPIO_DIR_IN);
}

IotGpioValue get_do_value(IotAdcChannelIndex idx) {
    unsigned short data = 0;
    int ret = -1;

    for (int i = 0; i < ADC_TEST_LENGTH; i++) {
        ret = AdcRead(idx, &data, IOT_ADC_EQU_MODEL_4, IOT_ADC_CUR_BAIS_DEFAULT, 0xF0);
        if (ret != HI_ERR_SUCCESS) {
            printf("hi_adc_read failed\n");
        }
    }

    if (idx == IOT_ADC_CHANNEL_3) {
        printf("Right sensor value: %d\n", data);
        ret = (data < RIGHT_SENSOR_THRESHOLD) ? 0 : 2; // 0=白线, 2=黑线
    } else if (idx == IOT_ADC_CHANNEL_0) {  
        printf("Left sensor value: %d\n", data);
        ret = (data < LEFT_SENSOR_THRESHOLD) ? 1 : 3;   // 1=白线, 3=黑线
    }

    return ret;
}

void ControlTask(void *arg) {
    (void)arg;
    SensorData sensor_data;
    bool local_started;
    
    // 直角拐弯状态变量
    static bool in_right_angle_turn = false;
    static uint32_t turn_start_time = 0;
    const uint32_t turn_duration = 135; // 直角拐弯持续时间(ms)
    
    while (1) {
        // 获取传感器数据
        sensor_data.right_value = get_do_value(IOT_ADC_CHANNEL_3);
        sensor_data.left_value = get_do_value(IOT_ADC_CHANNEL_0);
        
        // 获取当前启动状态
        osMutexAcquire(control_mutex, osWaitForever);
        local_started = g_control.car_started;
        osMutexRelease(control_mutex);
        
        if (local_started) {
            // 直角拐弯检测
            if (!in_right_angle_turn) {
                // 检测到十字路口(两边都看到黑线)
                if (sensor_data.left_value == 1 && sensor_data.right_value == 2) {
                    in_right_angle_turn = true;
                    turn_start_time = osKernelGetTickCount();
                    car_right(FIXED_TURN_SPEED); // 执行右转
                    RightLed();
                }
                // 只有左边检测到黑线 - 右转修正
                else if (sensor_data.left_value == 3) {
                    car_left(FIXED_TURN_SPEED);
                    LeftLED();
                }
                // 只有右边检测到黑线 - 左转修正
                else if (sensor_data.right_value == 2) {
                    car_right(FIXED_TURN_SPEED);
                    RightLed();
                }
                // 两边都在白线上 - 直行
                else if (sensor_data.left_value == 1 && sensor_data.right_value == 0) {
                    car_forward(FIXED_FORWARD_SPEED1, FIXED_FORWARD_SPEED);
                    LedOff();
                }
                // 其他情况停止
                else {
                    car_stop();
                }
            } else {
                // 正在直角拐弯中
                if (osKernelGetTickCount() - turn_start_time >= turn_duration) {
                    in_right_angle_turn = false;
                }
                // 保持转向状态
            }
        } else {
            car_stop();
        }
        
        osDelay(5); // 10ms控制周期
    }
}

void TraceExampleEntry(void) {
    // 初始化互斥锁
    control_mutex = osMutexNew(NULL);
    if (control_mutex == NULL) {
        printf("Failed to create mutex\n");
        return;
    }
    
    // 初始化硬件
    GA12N20Init();
    trace_module_init();
    osDelay(100); // 等待100ms初始化完成
    
    // 默认启动小车
    osMutexAcquire(control_mutex, osWaitForever);
    g_control.car_started = true;
    osMutexRelease(control_mutex);
    
    // 创建控制线程
    osThreadAttr_t attr = {
        .name = "ControlTask",
        .stack_size = 2048,
        .priority = osPriorityAboveNormal,
    };
    
    if (osThreadNew(ControlTask, NULL, &attr) == NULL) {
        printf("Failed to create ControlTask!\n");
    }
}

APP_FEATURE_INIT(TraceExampleEntry);