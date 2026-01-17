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

// /<CONFIG THE LOG
/* if you need the iot log for the development , please enable it, else please comment it */
#define CONFIG_LINKLOG_ENABLE 1

// /<CONFIG THE WIFI
/* Please modify the ssid and pwd for the own */
#define CONFIG_AP_SSID  "hi" // 请修改为您的WIFI SSID
#define CONFIG_AP_PWD "12345678" // 请修改为您的WIFI密码

// /<Configure the iot platform
/* Please modify the device id and pwd for your own */
// 设备ID名称，请参考华为物联网云文档获取该设备的ID
// 格式示例: 60790e01ba4b2702c053ff03_environmentMQTT
#define CONFIG_DEVICE_ID  "6863ec64d582f200183702db_em_monitor"

// 设备密码，请参考华为物联网云文档设置该设备密码
// 格式示例: hispark2021
#define CONFIG_DEVICE_PWD "8cb2e07ccd33a8ba663f1853b6729f4253b7982189ea222fb0888f27ffc22913"

// 客户端ID，请根据您的设备ID和时间戳生成
// 格式: {deviceId}_0_0_{timestamp}
#define CONFIG_CLIENTID "6863ec64d582f200183702db_em_monitor_0_0_2025070209"

// 华为IoT平台服务器地址(注意：这个宏在代码中不使用，实际使用CN_IOT_SERVER)
#define CONFIG_IOT_SERVER "tcp://0b658613b4.st1.iotda-device.cn-north-4.myhuaweicloud.com:1883"

// 环境监测服务ID定义
#define CONFIG_SERVICE_ID_ENVIRONMENT "Environment"

static void EnvironmentIotDemo(void);
#endif 