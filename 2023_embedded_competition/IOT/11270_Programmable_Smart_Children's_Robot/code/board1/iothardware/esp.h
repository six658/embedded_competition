/*
 * @Author: lpfwind 1402817215@qq.com
 * @Date: 2023-07-13 14:43:48
 * @LastEditors: lpfwind 1402817215@qq.com
 * @LastEditTime: 2023-07-18 14:35:19
 * @FilePath: /hoperun_hm_delay/applications/sample/wifi-iot/app/iothardware/esp.h
 * @Description: 这是默认设置,请设置`customMade`, 打开koroFileHeader查看配置 进行设置: https://github.com/OBKoro1/koro1FileHeader/wiki/%E9%85%8D%E7%BD%AE
 */
#ifndef __ESP_H__
#define __ESP_H__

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
#include "HCSR04.h"

#define U1_RX 1
#define U1_TX 0

#define ESP_TASK_STACK_SIZE 1024 * 10
#define TEMP_AT "AT+CWMODE=3\r\n"
#define AT1 "AT\r\n"
#define AT2 "AT+RST\r\n"
#define AT3 "AT+CWJAP="     \
            "\"nova 7 5G\"" \
            ","             \
            "\"123456789\"" \
            "\r\n"
#define AT4 "AT+CIPMUX=0\r\n"
#define AT5 "AT+CIPSTART="       \
            "\"TCP\""            \
            ","                  \
            "\"192.168.43.142\"" \
            ",8061\r\n"
#define AT6 "AT+CIPMODE=1\r\n"
#define AT7 "AT+CIPSEND\r\n"
#define AT8 "+++\r\n"

#define LED_GPIO 9

void LED_GpioInit();
void Esp8266_GpioInit();

#endif