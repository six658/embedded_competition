/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-13 21:26:39
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-17 15:44:40
 * @FilePath: /hoperun_hm_delay_2/applications/sample/wifi-iot/app/iothardware/connect.h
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
#include <math.h>
#include "oled_ssd1306.h"
#include "dht11.h"

#define U2_RX 12
#define U2_TX 11

#define U1_RX 1
#define U1_TX 0

#define AHT20_BAUDRATE (400 * 1000)
#define AHT20_I2C_IDX 0

#define CON_TASK_STACK_SIZE 1024*10
#define BUFFER_SIZE 2U

#define LED_GPIO 9

void Connect_GpioInit();
void LED_GpioInit();

#endif