/*
 * Copyright (c) 2020 Nanjing Xiaoxiongpai Intelligent Technology Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *    http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include "ohos_init.h"
#include "cmsis_os2.h"
#include "wifiiot_errno.h"
#include "wifiiot_gpio.h"
#include "wifiiot_gpio_ex.h"
#include "wifiiot_adc.h"
#include "wifiiot_uart.h"
#include "hi_uart.h"



#define UART_TASK_STACK_SIZE 1024 * 8
#define UART_TASK_PRIO 25
#define UART_BUFF_SIZE 1000

//static const char *data = "Hello, BearPi!\r\n";
char datas[6];
//  uint8_t BUZZ_level=0;
 uint8_t uart_buff[UART_BUFF_SIZE] = {0};
 uint8_t *uart_buff_ptr = uart_buff;

void UART_Task(void)
{
   
    uint32_t ret;

    hi_uart_attribute uart_attr = {

        //baud_rate: 9600
        .baud_rate = 9600,

        //data_bits: 8bits
        .data_bits = 8,
        .stop_bits = 1,
        .parity = 0,
    };

    //Initialize uart driver
    ret = hi_uart_init(WIFI_IOT_UART_IDX_1, &uart_attr, NULL);
// hi_uart_init
    if (ret != WIFI_IOT_SUCCESS)
    {
        printf("Failed to init uart1! Err code = %d\n", ret);
        return;
    }
    printf("UART1 Test Start\n");
    usleep(10000);
}
