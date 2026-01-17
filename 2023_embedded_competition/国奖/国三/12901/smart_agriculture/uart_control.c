/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <unistd.h>
#include <string.h>

#include "iot_gpio_ex.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"

#define U_SLEEP_TIME   100000

void Uart2GpioInit(void)
{
  //  IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO3的管脚复用关系为UART0_TX Set the pin reuse relationship of GPIO3 to UART0_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_11, IOT_IO_FUNC_GPIO_11_UART2_TXD);
  //  IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO4的管脚复用关系为UART0_RX Set the pin reuse relationship of GPIO4 to UART0_ RX
  //  IoSetFunc(IOT_IO_NAME_GPIO_12, IOT_IO_FUNC_GPIO_12_UART2_RXD);
}

void Uart2Config(void)
{
    hi_u32 ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uart_attr);
    printf("Init Uart2");
    if (ret != IOT_SUCCESS) {
        printf("Init Uart2 Falied Error No : %d\n", ret);
        return;
    }
}

void Uart2Task(void)
{
    const char *data = "Hello OpenHarmony !!!\n";
    unsigned char uartReadBuff[8] = {36, 24, 66, 78, 43, 23, 156, 35};
    // 通过UART0 发送数据 Send data through UART0
    printf("111\r\n");
    IoTUartWrite(HI_UART_IDX_2, uartReadBuff, 8);

    usleep(U_SLEEP_TIME);
}

