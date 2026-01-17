/*
 * Copyright (c) 2023 Beijing HuaQing YuanJian Education Technology Co., Ltd
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef MQTT_RECV_TASK_H
#define MQTT_RECV_TASK_H

#include "cmsis_os2.h"

#define MQTT_RECV_TASK_DELAY_TIME (100 * 1000) // us
#define TASK_INIT_DELAY 1 // s

extern int led_mode;
extern int led_duty;

int8_t mqttClient_sub_callback(unsigned char *topic, unsigned char *payload);
int mqtt_init(void);
void ParsePayload(const char *payload, int *value, char *command_name, size_t cmd_len);

#endif
