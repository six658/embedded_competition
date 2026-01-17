#ifndef REDOOR_H
#define REDOOR_H

#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <math.h>
#include <ctype.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdint.h>
#include "../../mydevice/mydevice.h"
typedef struct {
    float prev_value;    // 上一次保留的值
    float max_slope;     // 最大允许斜率
    float min_slope;     // 最小允许斜率
    float deviation;     // 允许的偏差
    float delta_time;    // 假设的固定时间间隔（单位：秒）
} SwingingDoorState;
// 定义一个结构体来记录上一次传输的数据
typedef struct SensorStates {
    SwingingDoorState temp;  // 温度状态
    SwingingDoorState hum;   // 湿度状态
    SwingingDoorState lig;   // 光照状态
    SwingingDoorState soil;  // 土壤湿度状态
    SwingingDoorState rain;  // 雨水状态
    SwingingDoorState uv;  // 紫外线状态
} SensorStates;

void swinging_door_init(SwingingDoorState *state, float deviation, float delta_time);
bool swinging_door_process(SwingingDoorState *state, float new_value);
void init_sensor_states(SensorStates *states, float deviation, float delta_time);
bool should_send_data(SensorData *data, SensorStates *states);
void init_sensor_states(SensorStates *states, float deviation, float delta_time);
#endif 