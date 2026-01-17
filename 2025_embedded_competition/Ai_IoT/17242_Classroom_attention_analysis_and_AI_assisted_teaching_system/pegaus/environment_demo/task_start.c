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
#include "iot_watchdog.h"
#include "app_demo_environment.h"

// cJSON初始化函数声明（在IoT初始化时处理）
// extern void CJsonInit(void);

#define ENVIRONMENT_TASK_STACK  (1024*4)

/* 简化的环境监测启动函数 */
void EnvironmentDemo(const char *arg)
{
    (void)arg;
    printf("Starting Environment Monitoring Demo with IoT...\r\n");
    printf("System will display Temperature, Humidity and Combustible Gas\r\n");
    printf("And upload data to Huawei IoT Platform via MQTT\r\n");
    
    /* 直接启动环境监测功能，现在包含IoT上报功能 */
    /* cJSON初始化将在IoT连接初始化时处理 */
    EnvironmentFunc();
}

/* 系统启动任务 */
static void StartTask(void)
{
    osThreadAttr_t attr = {0};
    
    /* 禁用看门狗 */
    IoTWatchDogDisable();
    
    /* 配置任务属性 */
    attr.name = "EnvironmentDemo";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = ENVIRONMENT_TASK_STACK;
    attr.priority = osPriorityNormal;

    /* 创建环境监测任务 */
    if (osThreadNew((osThreadFunc_t)EnvironmentDemo, NULL, &attr) == NULL) {
        printf("[EnvironmentDemo] Failed to create EnvironmentDemo task!\n");
    } else {
        printf("[EnvironmentDemo] Environment monitoring task created successfully!\n");
    }
}

/* 系统启动入口 */
SYS_RUN(StartTask);
