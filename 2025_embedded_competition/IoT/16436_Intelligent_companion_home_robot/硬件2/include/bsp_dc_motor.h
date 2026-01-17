/**
 ****************************************************************************************************
 * @file        bsp_dc_motor.h
 * @author      普中科技
 * @version     V1.0
 * @date        2024-06-05
 * @brief       直流电机实验
 * @license     Copyright (c) 2024-2034, 深圳市普中科技有限公司
 ****************************************************************************************************
 * @attention
 *
 * 实验平台:普中-Hi3861
 * 在线视频:https://space.bilibili.com/2146492485
 * 公司网址:www.prechin.cn
 * 购买地址:
 *
 */

#ifndef BSP_DC_MOTOR_H
#define BSP_DC_MOTOR_H

#include "hi_gpio.h"
#include "hi_pwm.h"
#include "bsp_dc_motor.h"

// 初始化电机
void dc_motor_init(void);
// 小车前进
void car_forward(void);
// 小车左转
void car_turn_left(void);
// 小车右转
void car_turn_right(void);
// 后退
void car_backward(void);
// 停止
void car_stop(void);

#endif