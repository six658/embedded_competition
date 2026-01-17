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
#define CONFIG_AP_SSID  "hi" // WIFI SSID
#define CONFIG_AP_PWD "12345678" // WIFI PWD

// /<Configure the iot platform
/* Please modify the device id and pwd for your own */
// 设备ID名称，请参考华为物联网云文档获取该设备的ID。例如:60790e01ba4b2702c053ff03_helloMQTT
#define CONFIG_DEVICE_ID  "684a39fd32771f177b413c3e_20224001"
// 设备密码，请参考华为物联网云文档设置该设备密码。
#define CONFIG_DEVICE_PWD "c354158c6dacffb25a7eb826515dd826842dc75dd070b878812a7647db79a2f2"
#define CONFIG_CLIENTID "684a39fd32771f177b413c3e_20224001_0_0_2025070112"

// /<Configure score thresholds for classroom assistant
#define SCORE_EXCELLENT_THRESHOLD   85    // 优秀阈值：绿灯
#define SCORE_GOOD_THRESHOLD        70    // 良好阈值：黄灯
#define SCORE_POOR_THRESHOLD        60    // 及格阈值：红灯
#define SCORE_BEEP_THRESHOLD        50    // 蜂鸣器阈值：低于此值开启蜂鸣器

static void AppDemoIot(void);
#endif 