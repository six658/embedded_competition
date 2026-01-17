/*
 * Copyright (c) 2024 HiSilicon Technologies CO., Ltd.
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

#ifndef GPS_DEMO_H
#define GPS_DEMO_H

// GPS数据结构
typedef struct {
    float latitude;      // 纬度
    float longitude;     // 经度
    float altitude;      // 海拔
    float speed;         // 速度
    int satellites;      // 卫星数量
    char timestamp[16];  // 时间戳
    bool valid;          // 数据是否有效
} gps_data_t;

void *gps_task(const char *arg);

#endif // GPS_DEMO_H 