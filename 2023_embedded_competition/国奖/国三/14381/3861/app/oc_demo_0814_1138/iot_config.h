/*
 * Copyright (c) 2020 Huawei Device Co., Ltd.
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

#ifndef IOT_CONFIG_H
#define IOT_CONFIG_H

// /<CONFIG THE LOG
/* if you need the iot log for the development , please enable it, else please comment it */
#define CONFIG_LINKLOG_ENABLE 1

// /<CONFIG THE WIFI
/* Please modify the ssid and pwd for the own */
// #define CONFIG_AP_SSID  "X10" // WIFI SSID
// #define CONFIG_AP_PWD "12345678" // WIFI PWD

#define CONFIG_AP_SSID  "fcc" // WIFI SSID
#define CONFIG_AP_PWD "12345678" // WIFI PWD

// /<Configure the iot platform
/* Please modify the device id and pwd for your own */
// 连接我自己的云
// #define CONFIG_DEVICE_ID  "64639e0331ac6e6e75dc054a_2330"
// // 设备ID名称，请参考华为物联网云文档获取该设备的ID。例如:60790e01ba4b2702c053ff03_helloMQTT
// #define CONFIG_DEVICE_PWD "f13d4c352b80bb9e494f333c7986981f"
// // 设备密码，请参考华为物联网云文档设置该设备密码。例如：hispark2021
// 连接我自己的云

// 连接立岳的云
#define CONFIG_DEVICE_ID  "648dae65e34f805700714e8f_1111"
#define CONFIG_DEVICE_PWD "12345678"
// 连接立岳的云

// /<if you use the tls mode and x509mode, please modify the DEVICE CA AND PRIVATE KEY IN iot_main.c
// #define CONFIG_MQTT_SSL /< which means use the tls
// #define CONFIG_MQTT_SSL_X509 which means use the x509 mode, and must enable the SSL;
// if both disabled, it means use the tcp mode
/* app_demo_iot entery function */
/* Tencent iot Cloud user ID , password */
#define CONFIG_USER_ID    "xxxxxxxxxxxxxx"
#define CONFIG_USER_PWD   "xxxxxxxxxxxxxx"

static void AppDemoIot(void);
#endif