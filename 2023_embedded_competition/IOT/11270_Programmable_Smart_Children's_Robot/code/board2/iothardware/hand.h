/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-13 20:14:28
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-14 09:57:59
 * @FilePath: /hoperun_hm_delay_2/applications/sample/wifi-iot/app/iothardware/hand.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#ifndef __HAND_H__
#define __HAND_H__

#include <stdio.h>
#include <unistd.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"

#define P1_GPIO 2
#define P2_GPIO 6
#define P3_GPIO 7
#define P4_GPIO 8
#define P5_GPIO 4
#define P6_GPIO 5

#define HAND_TASK_STACK_SIZE 1024*2

#define COUNT 1

#define PI 3.14159

void Hand_GpioInit();
void P1_set_angle(float angle);
void P2_set_angle(float angle);
void P3_set_angle(float angle);
void P4_set_angle(float angle);
void P5_set_angle(float angle);
void P6_set_angle(float angle);

#endif