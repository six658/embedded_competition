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

#ifndef IOT_MAIN_H
#define IOT_MAIN_H

#include <hi_types_base.h>

/**
 * @brief 消息回调函数类型定义
 * @param qos 消息质量等级
 * @param topic 主题
 * @param payload 消息内容
 */
typedef hi_void (*FnMsgCallBack)(int qos, const char *topic, const char *payload);

/**
 * @brief 初始化IoT主程序
 * @return 0表示成功，其他值表示失败
 */
int IoTMain(void);

/**
 * @brief 设置消息回调函数
 * @param msgCallback 回调函数指针
 * @return 0表示成功，其他值表示失败
 */
int IoTSetMsgCallback(FnMsgCallBack msgCallback);

/**
 * @brief 发送IoT消息
 * @param qos 消息质量等级
 * @param topic 发送主题
 * @param payload 消息内容
 * @return 0表示成功，其他值表示失败
 */
int IotSendMsg(int qos, const char *topic, const char *payload);

/**
 * @brief 停止IoT服务
 */
void IoTStop(void);

#endif /* IOT_MAIN_H */ 