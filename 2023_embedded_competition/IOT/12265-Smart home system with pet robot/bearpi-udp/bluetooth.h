/**
 * @file bluetooth.h
 * @author hellokun (www.hellokun.cn)
 * @brief 蓝牙模块驱动程序
 * @version 0.1
 * @date 2022-03-16
 *
 * @copyright Copyright (c) 2022
 *
 */

#ifndef __BLUETOOTH_H__
#define __BLUETOOTH_H__
#include "hi_types_base.h"
#define BLUE_RX_1 1
#define BLUE_TX_0 0      //uart gpio
#define UNION_CMD_LEN 2  //union devices command length

void Motor_Init(void);
void *MRobotTask(const char *arg);
void Turn_left(unsigned int circle_time);
void Turn_right(unsigned int circle_time);
void  Forward(unsigned int circle_time);
void Backward(unsigned int circle_time);
void mCircle(unsigned int circle_time);
void Stop_motor(void);
#endif