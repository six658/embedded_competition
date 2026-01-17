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

#ifndef SLE_REMOTE_CLIENT_H
#define SLE_REMOTE_CLIENT_H
#include "osal_debug.h"
#include "osal_task.h"
#include "osal_addr.h"
#include "osal_wait.h"
#include "securec.h"
#include "gpio.h"
#include "pinctrl.h"
// 小车的当前状态值
typedef enum {
    CAR_MOVEMENT_MASK  = 0x0F,
    CAR_SPEED_MASK     = 0x70,
    
    // 基础运动状态
    CAR_STOP           = 0x00,
    CAR_FORWARD        = 0x01,
    CAR_BACKWARD       = 0x02,
    CAR_LEFT_TURN      = 0x04,
    CAR_RIGHT_TURN     = 0x08,
    
    // 速度等级（可与运动状态组合）
    CAR_SPEED_LOW      = 0x10,
    CAR_SPEED_MEDIUM   = 0x20,
    CAR_SPEED_HIGH     = 0x40,
    
    // 系统状态
    CAR_FAULT          = 0x80
} car_state_t;

// 状态校验函数
static inline bool is_valid_state(uint8_t state) {
    // 禁止同时前进和后退
    if ((state & CAR_FORWARD) && (state & CAR_BACKWARD)) 
        return false;
    // 其他校验规则...
    return true;
}

typedef struct _system_value {
    te_car_status_t car_status; // 小车的状态
    uint16_t L_enc;             // 左电机的编码器值
    uint16_t R_enc;             // 右电机的编码器值
    uint16_t battery_voltage;   // 电池当前电压值
    uint16_t distance;          // 距离传感器
    uint8_t auto_abstacle_flag; // 是否开启避障功能
    uint8_t car_speed;          // 小车档位
} system_value_t;
/* 任务相关 */
#define SLE_CLIENT_TASK_PRIO 24
#define SLE_CLIENT_STACK_SIZE 0x1000
/* 串口接收数据结构体 */
typedef struct {
    uint8_t *value;
    uint16_t value_len;
} msg_data_t;

#endif