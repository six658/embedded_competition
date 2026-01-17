// control_state.h
#ifndef JSON_H
#define JSON_H

#include "../my_device/my_device.h"
/*
 * @brief 解析JSON字符串到控制状态结构体
 * @param json_str 输入JSON字符串
 * @param state 输出结构体指针
 * @return 成功解析的字段数量（0-8）
 */
// int parse_control_json(const char* json_str, ControlState* state);
void parse_control_state(const char* json, ControlState* state);
#endif // CONTROL_STATE_H