/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-14 09:49:15
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-14 14:30:06
 * @FilePath: /hoperun_hm_delay/applications/sample/wifi-iot/app/iothardware/connect.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#ifndef __CONNECT_H__
#define __CONNECT_H__

#include <stdio.h>
#include <unistd.h>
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

#define U2_RX 12
#define U2_TX 11

#define CON_TASK_STACK_SIZE 1024*5
#define BUFFER_SIZE 2U

void Connect_GpioInit();
void str_handle(unsigned char *str, uint16_t num);

#endif
