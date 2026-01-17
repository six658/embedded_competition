/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-13 14:43:48
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-15 22:38:59
 * @FilePath: /hoperun_hm_delay/applications/sample/wifi-iot/app/iothardware/motor.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#ifndef __MOTOR_H__
#define __MOTOR_H__

#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"

#define COUNT 2

#define MOTOR_TASK_STACK_SIZE 1024

#define BUFFER_SIZE 2U

#define M1_GPIO 4
#define M2_GPIO 5
#define M3_GPIO 7
#define M4_GPIO 6
#define MPWM_GPIO 10
#define CPWM_GPIO 8

void move_forward();
void move_back();
void move_angle(float angle);
void move_stop();
void set_speed(unsigned int speed);
void Motor_GpioInit();

#endif // !__MOTOR_H__
