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
#define CONFIG_AP_SSID  "H" // WIFI SSID
#define CONFIG_AP_PWD  "12345678" // WIFI PWD

// /<Configure the iot platform
/* Please modify the device id and pwd for your own */
// 设备ID名称，请参考华为物联网云文档获取该设备的ID。例如:60790e01ba4b2702c053ff03_helloMQTT
#define CONFIG_DEVICE_ID  "6862033b32771f177b4744c1_servo"
// 设备密码，请参考华为物联网云文档设置该设备密码。例如：hispark2021
#define CONFIG_DEVICE_PWD "0fdc03eb6583aa8a0211dd62a2537c89dee972cd2dcec2e784007d4ca58a4bf0"
#define CONFIG_CLIENTID "6862033b32771f177b4744c1_servo_0_0_2025070709"

// 舵机控制命令
#define SERVO_CONTROL_SERVICE   "ServoControl"
#define FEED_STATUS_KEY         "FeedStatus"
#define START_FEED_COMMAND      "StartFeed"
#define SET_ANGLE_COMMAND       "SetAngle"

// 环境监测服务
#define ENVIRONMENT_SERVICE     "Environment"
#define TEMPERATURE_KEY         "Temperature"
#define HUMIDITY_KEY            "Humidity"

// 蓝牙加速度服务
#define ACCELERATION_SERVICE     "Acceleration"
#define ACCEL_X_KEY              "AccelerationX"
#define ACCEL_Y_KEY              "AccelerationY"
#define ACCEL_Z_KEY              "AccelerationZ"
#define GYRO_X_KEY               "gyro_x"
#define GYRO_Y_KEY               "gyro_y"
#define GYRO_Z_KEY               "gyro_z"


// 蓝牙指令
#define GET_COLLAR_DATA_CMD      "GetCollarData"

#define READ_WEIGHT_CMD          "Read"

#endif