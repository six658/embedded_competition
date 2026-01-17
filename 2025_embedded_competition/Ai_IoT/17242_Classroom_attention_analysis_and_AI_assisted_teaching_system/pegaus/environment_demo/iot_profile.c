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
#include <stdlib.h>
#include <string.h>
#include <securec.h>
#include <hi_task.h>
#include "cJSON.h"
#include "iot_profile.h"
#include "iot_main.h"
#include "iot_config.h"

#define CN_PROFILE_KEY_SERVICES           "services"
#define CN_PROFILE_SERVICE_KEY_SERVICEID  "service_id"
#define CN_PROFILE_SERVICE_KEY_PROPERTIIES "properties"
#define CN_PROFILE_SERVICE_KEY_EVENTTIME  "event_time"

// 创建键值对
IoTProfileKV* IoTProfileKVCreate(const char *key, void *value, IoTDataType type)
{
    IoTProfileKV *kv = NULL;
    
    if (key == NULL || value == NULL) {
        return NULL;
    }
    
    kv = hi_malloc(0, sizeof(IoTProfileKV));
    if (kv == NULL) {
        return NULL;
    }
    
    (void)memset_s(kv, sizeof(IoTProfileKV), 0, sizeof(IoTProfileKV));
    
    // 复制键名
    size_t keyLen = strlen(key) + 1;
    kv->key = hi_malloc(0, keyLen);
    if (kv->key == NULL) {
        hi_free(0, kv);
        return NULL;
    }
    (void)strcpy_s((char*)kv->key, keyLen, key);
    
    // 根据类型设置值
    kv->type = type;
    switch (type) {
        case EN_IOT_DATATYPE_INT:
            kv->iValue = *(int*)value;
            break;
        case EN_IOT_DATATYPE_FLOAT:
            kv->fValue = *(float*)value;
            break;
        case EN_IOT_DATATYPE_STRING:
            {
                size_t valueLen = strlen((char*)value) + 1;
                kv->value = hi_malloc(0, valueLen);
                if (kv->value == NULL) {
                    hi_free(0, (void*)kv->key);
                    hi_free(0, kv);
                    return NULL;
                }
                (void)strcpy_s((char*)kv->value, valueLen, (char*)value);
            }
            break;
        default:
            hi_free(0, (void*)kv->key);
            hi_free(0, kv);
            return NULL;
    }
    
    return kv;
}

// 释放键值对链表
void IoTProfileKVFree(IoTProfileKV *kv)
{
    IoTProfileKV *kvTmp;
    
    while (kv != NULL) {
        kvTmp = kv;
        kv = kv->nxt;
        
        if (kvTmp->key) {
            hi_free(0, (void*)kvTmp->key);
        }
        if (kvTmp->value) {
            hi_free(0, (void*)kvTmp->value);
        }
        hi_free(0, kvTmp);
    }
}

// 创建服务
IoTProfileService* IoTProfileServiceCreate(const char *serviceID, IoTProfileKV *properties, const char *eventTime)
{
    IoTProfileService *service = NULL;
    
    if (serviceID == NULL || properties == NULL) {
        return NULL;
    }
    
    service = hi_malloc(0, sizeof(IoTProfileService));
    if (service == NULL) {
        return NULL;
    }
    
    (void)memset_s(service, sizeof(IoTProfileService), 0, sizeof(IoTProfileService));
    
    // 复制服务ID
    size_t serviceIDLen = strlen(serviceID) + 1;
    service->serviceID = hi_malloc(0, serviceIDLen);
    if (service->serviceID == NULL) {
        hi_free(0, service);
        return NULL;
    }
    (void)strcpy_s(service->serviceID, serviceIDLen, serviceID);
    
    // 复制事件时间（如果提供）
    if (eventTime != NULL) {
        size_t eventTimeLen = strlen(eventTime) + 1;
        service->eventTime = hi_malloc(0, eventTimeLen);
        if (service->eventTime == NULL) {
            hi_free(0, service->serviceID);
            hi_free(0, service);
            return NULL;
        }
        (void)strcpy_s(service->eventTime, eventTimeLen, eventTime);
    }
    
    service->serviceProperty = properties;
    
    return service;
}

// 释放服务
void IoTProfileServiceFree(IoTProfileService *service)
{
    if (service == NULL) {
        return;
    }
    
    if (service->serviceID) {
        hi_free(0, service->serviceID);
    }
    if (service->eventTime) {
        hi_free(0, service->eventTime);
    }
    if (service->serviceProperty) {
        IoTProfileKVFree(service->serviceProperty);
    }
    
    hi_free(0, service);
}

// 将键值对转换为JSON对象
static cJSON *MakeKvs(IoTProfileKV *kv)
{
    cJSON *root = NULL;
    cJSON *item = NULL;
    IoTProfileKV *kvTmp;

    root = cJSON_CreateObject();
    if (root == NULL) {
        return root;
    }

    kvTmp = kv;
    while (kvTmp != NULL) {
        switch (kvTmp->type) {
            case EN_IOT_DATATYPE_INT:
                item = cJSON_CreateNumber((double)(kvTmp->iValue));
                break;
            case EN_IOT_DATATYPE_FLOAT:
                item = cJSON_CreateNumber((double)(kvTmp->fValue));
                break;
            case EN_IOT_DATATYPE_STRING:
                item = cJSON_CreateString(kvTmp->value);
                break;
            default:
                item = cJSON_CreateString("Unknown type");
                break;
        }
        if (item == NULL) {
            goto EXIT_MEM;
        }
        cJSON_AddItemToObjectCS(root, kvTmp->key, item);
        kvTmp = kvTmp->nxt;
    }

    return root;

EXIT_MEM:
    if (root != NULL) {
        cJSON_Delete(root);
        root = NULL;
    }
    return root;
}

// 创建单个服务的JSON对象
static cJSON *MakeService(IoTProfileService *serviceInfo)
{
    cJSON *root = NULL;
    cJSON *serviceID = NULL;
    cJSON *properties = NULL;
    cJSON *eventTime = NULL;

    root = cJSON_CreateObject();
    if (root == NULL) {
        return root;
    }

    serviceID = cJSON_CreateString(serviceInfo->serviceID);
    if (serviceID == NULL) {
        goto EXIT_MEM;
    }
    cJSON_AddItemToObjectCS(root, CN_PROFILE_SERVICE_KEY_SERVICEID, serviceID);

    properties = MakeKvs(serviceInfo->serviceProperty);
    if (properties == NULL) {
        goto EXIT_MEM;
    }
    cJSON_AddItemToObjectCS(root, CN_PROFILE_SERVICE_KEY_PROPERTIIES, properties);

    if (serviceInfo->eventTime != NULL) {
        eventTime = cJSON_CreateString(serviceInfo->eventTime);
        if (eventTime == NULL) {
            goto EXIT_MEM;
        }
        cJSON_AddItemToObjectCS(root, CN_PROFILE_SERVICE_KEY_EVENTTIME, eventTime);
    }

    return root;

EXIT_MEM:
    if (root != NULL) {
        cJSON_Delete(root);
        root = NULL;
    }
    return root;
}

// 创建服务数组的JSON对象
static cJSON *MakeServices(IoTProfileService *serviceInfo)
{
    cJSON *services = NULL;
    cJSON *service;
    IoTProfileService  *serviceTmp;

    services = cJSON_CreateArray();
    if (services == NULL) {
        return services;
    }

    serviceTmp = serviceInfo;
    while (serviceTmp != NULL) {
        service = MakeService(serviceTmp);
        if (service == NULL) {
            return services;
        }
        cJSON_AddItemToArray(services, service);
        serviceTmp = serviceTmp->nxt;
    }

    return services;
}

// 创建属性上报的JSON字符串
static char *MakeProfilePropertyReport(IoTProfileService *payload)
{
    char *ret = NULL;
    cJSON *root;
    cJSON *services;

    root = cJSON_CreateObject();
    if (root == NULL) {
        return ret;
    }

    services = MakeServices(payload);
    if (services == NULL) {
        if (root != NULL) {
            cJSON_Delete(root);
        }
        return ret;
    }
    cJSON_AddItemToObjectCS(root, CN_PROFILE_KEY_SERVICES, services);

    ret = cJSON_PrintUnformatted(root);
    cJSON_Delete(root);
    return ret;
}

// 创建发布主题
static char *MakeTopic(const char *fmt, const char *deviceId, const char *requestID)
{
    int len;
    char *ret = NULL;

    len = strlen(fmt) + strlen(deviceId);
    if (requestID != NULL) {
        len += strlen(requestID);
    }

    ret = hi_malloc(0, len);
    if (ret != NULL) {
        if (requestID != NULL) {
            if (snprintf_s(ret, len + 1, len, fmt, deviceId, requestID) < 0) {
                printf("string format failed\r\n");
            }
        } else {
            if (snprintf_s(ret, len + 1, len, fmt, deviceId) < 0) {
                printf("string format failed\r\n");
            }
        }
    }
    return ret;
}

#define CN_PROFILE_TOPICFMT_PROPERTYREPORT    "$oc/devices/%s/sys/properties/report"

// 上报设备属性
int IoTProfilePropertyReport(char *deviceID, IoTProfileService *payload)
{
    int ret = -1;
    char *topic;
    char *msg;

    if ((deviceID == NULL) || (payload == NULL) || 
        (payload->serviceID == NULL) || (payload->serviceProperty == NULL)) {
        return ret;
    }
    
    topic = MakeTopic(CN_PROFILE_TOPICFMT_PROPERTYREPORT, deviceID, NULL);
    if (topic == NULL) {
        return ret;
    }
    
    msg = MakeProfilePropertyReport(payload);
    if ((topic != NULL) && (msg != NULL)) {
        ret = IotSendMsg(0, topic, msg);
        printf("Sending environment data: %s\r\n", msg);
    }

    hi_free(0, topic);
    cJSON_free(msg);
    return ret;
}

// 上报环境数据
int IoTProfileEnvironmentReport(const char *deviceID, EnvironmentData *envData)
{
    IoTProfileKV *temperature = NULL;
    IoTProfileKV *humidity = NULL;
    IoTProfileKV *combustibleGas = NULL;
    IoTProfileService *service = NULL;
    int ret = -1;

    if (deviceID == NULL || envData == NULL) {
        return ret;
    }

    // 创建温度属性
    temperature = IoTProfileKVCreate("temperature", &(envData->temperature), EN_IOT_DATATYPE_FLOAT);
    if (temperature == NULL) {
        goto CLEANUP;
    }

    // 创建湿度属性
    humidity = IoTProfileKVCreate("humidity", &(envData->humidity), EN_IOT_DATATYPE_FLOAT);
    if (humidity == NULL) {
        goto CLEANUP;
    }

    // 创建可燃气体属性
    combustibleGas = IoTProfileKVCreate("combustibleGas", &(envData->combustibleGas), EN_IOT_DATATYPE_FLOAT);
    if (combustibleGas == NULL) {
        goto CLEANUP;
    }

    // 链接属性
    temperature->nxt = humidity;
    humidity->nxt = combustibleGas;
    combustibleGas->nxt = NULL;

    // 创建服务
    service = IoTProfileServiceCreate(CONFIG_SERVICE_ID_ENVIRONMENT, temperature, envData->timestamp);
    if (service == NULL) {
        goto CLEANUP;
    }

    // 上报数据
    ret = IoTProfilePropertyReport((char*)deviceID, service);

CLEANUP:
    if (service != NULL) {
        IoTProfileServiceFree(service);
    } else {
        // 如果service创建失败，需要手动清理KV链表
        if (temperature != NULL) {
            IoTProfileKVFree(temperature);
        }
    }

    return ret;
} 