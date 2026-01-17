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

#ifndef WIFI_CONNECTER_H
#define WIFI_CONNECTER_H

#include "wifi_device.h"

/**
 * @brief 连接到WiFi热点
 * @param apConfig WiFi配置信息
 * @return 连接成功返回网络ID，失败返回-1
 */
int ConnectToHotspot(const WifiDeviceConfig* apConfig);

/**
 * @brief 断开WiFi连接
 * @param netId 网络ID
 */
void DisconnectWithHotspot(int netId);

/**
 * @brief 等待WiFi连接就绪
 */
void WifiStaReadyWait(void);

#endif /* WIFI_CONNECTER_H */ 