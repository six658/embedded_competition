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

#ifndef IOT_CONFIG_H
#define IOT_CONFIG_H

// <CONFIG THE LOG
/* if you need the iot log for the development , please enable it, else please comment it */
#define CONFIG_LINKLOG_ENABLE   1

// < CONFIG THE WIFI
/* Please modify the ssid and pwd for the own */
#define CONFIG_AP_SSID  "H" // WIFI SSID
#define CONFIG_AP_PWD   "12345678" // WIFI PWD
#define CONFIG_USER_ID    "TKAD2WCU3CHi3861_MQTT;12010126;c7f8c;1758729600"
#define CONFIG_USER_PWD   "0a47a64da58dde86b4d02873fc7594e4dbbed7c3453d12cc20eeb59fe7ae70a2;hmacsha256"
#define CN_CLIENTID     "TKAD2WCU3CHi3861_MQTT" // Tencent cloud ClientID format: Product ID + device name
#endif