/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-13 14:43:48
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-13 19:21:15
 * @FilePath: /hoperun_hm_delay/applications/sample/wifi-iot/app/iothardware/control.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#ifndef __CONTROL_H__
#define __CONTROL_H__

#include <string.h>
#include <unistd.h>
#include <math.h>
#include "motor.h"
#include <stdio.h>

#include <hi_stdlib.h>
#include <hi_uart.h>
#include <iot_uart.h>
#include <hi_gpio.h>
#include <hi_io.h>
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "hi_io.h"
#include "hi_time.h"
#include "control.h"

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;

#define PROGRAM_MODE 0 // 编程模式
#define MONITOR_MODE 1 // 监控模式

bool Conditional_judgment(unsigned char *str, unsigned short *shunxu, unsigned short *flag);
bool strnum_anlyse(unsigned char *str, unsigned short *shunxu, unsigned short *tar);
bool str_analyse(unsigned char *str);
void *ConTask(void *parame);

#endif