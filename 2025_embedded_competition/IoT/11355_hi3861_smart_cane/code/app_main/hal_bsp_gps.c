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
#include "hal_bsp_gps.h"


void Gps_Uart_Init(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_11);
    // 设置GPIO5的管脚复用关系为UART1_RXD Set the pin reuse relationship of GPIO5 to UART1_ RXD
    IoSetFunc(IOT_IO_NAME_GPIO_11, 2);
    IoTGpioInit(IOT_IO_NAME_GPIO_12);
    // 设置GPIO6的管脚复用关系为UART1_TXD Set the pin reuse relationship of GPIO5 to UART1_ TXD
    IoSetFunc(IOT_IO_NAME_GPIO_12, 2);
}

void Gps_Uart_Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 9600,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_2, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}

//将GPS $GNGGA ddmm.mmmm（度分）转换成常用坐标dd.ddddd （WGS-84国际标准下）
double dm_to_dd(double dm) {
    // 获取度部分
    double degree = (int)(dm / 100);
    // 获取分部分
    double minute = dm - degree * 100;
    // 将度分转换为小数形式
    double decimal = degree + minute / 60;
    
    return decimal;
}


