/*
# Copyright (C) 2024 HiHope Open Source Organization .
# Licensed under the Apache License, Version 2.0 (the "License");
# you may not use this file except in compliance with the License.
# You may obtain a copy of the License at
#
#     http://www.apache.org/licenses/LICENSE-2.0
#
# Unless required by applicable law or agreed to in writing, software
# distributed under the License is distributed on an "AS IS" BASIS,
# WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
# See the License for the specific language governing permissions and
# limitations under the License.
 */

/**
 * @defgroup
 * @ingroup
 * @{
 */
#ifndef SLE_LED_SERVER_H
#define SLE_LED_SERVER_H

#include "sle_ssap_server.h"

#define SLE_UUID_SERVER_SERVICE 0xABCD    // 服务UUID
#define SLE_UUID_SERVER_NTF_REPORT 0x1122 // 通知报告UUID
#define SLE_UUID_SERVER_PROPERTY 0x3344   // 属性UUID

extern uint16_t SLE_MQ2, SLE_SoilHumidity, SLE_Flame, SLE_Photosensitive;
extern float SLE_Humidity, SLE_Temperature, SLE_HX711;

errcode_t example_sle_conn_register_cbks(void);
errcode_t example_sle_ssaps_register_cbks(void);
errcode_t example_sle_server_property_add(void);
errcode_t example_sle_server_add(void);
errcode_t example_sle_server_send_string(const char *str);
errcode_t example_sle_server_send_notify_by_handle(const uint8_t *data, uint8_t len);

#endif
