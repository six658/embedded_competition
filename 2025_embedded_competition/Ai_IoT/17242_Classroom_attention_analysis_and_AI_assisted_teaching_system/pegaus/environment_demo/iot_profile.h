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

#ifndef IOT_PROFILE_H_
#define IOT_PROFILE_H_

#include <hi_types_base.h>

// 数据类型枚举
typedef enum {
    EN_IOT_DATATYPE_INT = 0,
    EN_IOT_DATATYPE_LONG,
    EN_IOT_DATATYPE_FLOAT,
    EN_IOT_DATATYPE_DOUBLE,
    EN_IOT_DATATYPE_STRING, // 必须以'\0'结尾
    EN_IOT_DATATYPE_LAST,
}IoTDataType;

// 键值对结构
typedef struct {
    void    *nxt;         // 指向下一个键值对
    const char   *key;    // 键名
    const char   *value;  // 字符串值
    int   iValue;         // 整数值
    hi_float  fValue;     // 浮点值
    IoTDataType  type;    // 数据类型
}IoTProfileKV;

// 服务结构
typedef struct {
    void *nxt;            // 指向下一个服务
    char *serviceID;      // 服务ID，不能为NULL
    char *eventTime;      // 事件时间，可以为NULL（使用平台时间）
    IoTProfileKV *serviceProperty; // 服务属性，不能为NULL
}IoTProfileService;

// 命令响应结构
typedef struct {
    int  retCode;         // 响应码，0表示成功，其他值表示失败
    const char   *respName;     // 响应名称
    const char   *requestID;    // 由消息命令指定的请求ID
    IoTProfileKV  *paras;       // 命令参数
}IoTCmdResp;

// 环境数据结构
typedef struct {
    float temperature;    // 温度
    float humidity;       // 湿度
    float combustibleGas; // 可燃气体浓度
    char  *timestamp;     // 时间戳
}EnvironmentData;

/**
 * @brief 创建键值对
 * @param key 键名
 * @param value 值（根据类型不同，传入相应的指针）
 * @param type 数据类型
 * @return 创建的键值对指针，失败返回NULL
 */
IoTProfileKV* IoTProfileKVCreate(const char *key, void *value, IoTDataType type);

/**
 * @brief 释放键值对链表
 * @param kv 键值对链表头指针
 */
void IoTProfileKVFree(IoTProfileKV *kv);

/**
 * @brief 创建服务
 * @param serviceID 服务ID
 * @param properties 属性键值对链表
 * @param eventTime 事件时间（可为NULL）
 * @return 创建的服务指针，失败返回NULL
 */
IoTProfileService* IoTProfileServiceCreate(const char *serviceID, IoTProfileKV *properties, const char *eventTime);

/**
 * @brief 释放服务
 * @param service 服务指针
 */
void IoTProfileServiceFree(IoTProfileService *service);

/**
 * @brief 上报环境数据到IoT平台
 * @param deviceID 设备ID
 * @param envData 环境数据
 * @return 0表示成功，其他值表示失败
 */
int IoTProfileEnvironmentReport(const char *deviceID, EnvironmentData *envData);

/**
 * @brief 上报设备属性到IoT平台
 * @param deviceID 设备ID
 * @param payload 属性数据
 * @return 0表示成功，其他值表示失败
 */
int IoTProfilePropertyReport(char *deviceID, IoTProfileService *payload);

/**
 * @brief 发送命令响应到IoT平台
 * @param deviceID 设备ID
 * @param payload 响应数据
 * @return 0表示成功，其他值表示失败
 */
int IoTProfileCmdResp(char *deviceID, IoTCmdResp *payload);

#endif /* IOT_PROFILE_H_ */ 