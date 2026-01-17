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
// #include <math.h>

#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
// #include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_wifi_api.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"
#include "hi_gpio.h"
#include "hi_io.h"
#include "uart_control.h"
#include "sta_mode.h"

#include "cJSON.h"
#include "lwip/sockets.h"

#define UART_BUFF_SIZE 1000
#define U_SLEEP_TIME 500000
#define RAdius 6371 // 地球平均半径（单位：千米）

float latitude = 0;
float longitude = 0; // 定义全局变量

float safelat = 0.0;
float safelon = 0.0;
volatile int flag = 0;
osMutexId_t mutex;

void Uart1GpioInit(void)
{
    hi_io_set_func(HI_IO_NAME_GPIO_1, HI_IO_FUNC_GPIO_1_UART1_RXD);
    hi_io_set_func(HI_IO_NAME_GPIO_0, HI_IO_FUNC_GPIO_0_UART1_TXD);
}

void Uart1Config(void)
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
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS)
    {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}
void InitMutex(void)
{
    // 创建并初始化互斥锁
    const osMutexAttr_t mutex_attr = {
        "Mutex",            // 互斥锁名称
        osMutexPrioInherit, // 互斥锁的优先级继承属性，使用默认值
        NULL                // 互斥锁的内存池指针，使用默认值
    };

    mutex = osMutexNew(&mutex_attr); // 创建互斥锁

    if (mutex == NULL)
    {
        // 互斥锁创建失败，处理错误情况
        printf("Error: Failed to create mutex.\n");
    }
}
void parseGPRMC(unsigned char *gprmc, uint32_t len)
{
    unsigned char lat[12] = "0";
    unsigned char lon[12] = "0";
    int j = 0;
    for (int i = 0; i < len; i++)
    {
        if (gprmc[i] == 'A')
        {
            i += 2;
            while (gprmc[i] != ',')
            {
                lat[j] = gprmc[i];
                j++;
                i++;
            }
            i += 3;
            j = 0;
            while (gprmc[i] != ',')
            {
                lon[j] = gprmc[i];
                j++;
                i++;
            }
            break;
        }

        if (gprmc[i] == 'V')
        {
            // printf("GPS positioning failure!\n");
            break;
        }
    }

    osStatus_t mutex_status;
    mutex_status = osMutexAcquire(mutex, osWaitForever);
    if (mutex_status == osOK)
    {
        // printf("获取到了互斥锁\n");
        latitude = atof(lat);
        longitude = atof(lon);

        // printf("Latitude:%f\n", latitude);
        // printf("Longitude:%f\n", longitude);

        if (flag == 1)
        {
            printf("安全位置已经更新\n");
            safelat = latitude;
            safelon = longitude;
            flag = 0;
        }
        osMutexRelease(mutex);
    }
    else
    {
        printf("无法获取互斥锁!\n");
    }
}

void moveDecimalPoint(float *number, int decimalPlaces) {
  char str[15];
  sprintf(str, "%f", *number); // 将浮点数转换为字符串

  int len = strlen(str);
  int decimalIndex = len - decimalPlaces; // 小数点的索引位置

  char temp[15];
  strncpy(temp, str, decimalIndex);         // 复制小数点之前的部分
  temp[decimalIndex] = '.';                  // 添加小数点
  strncpy(temp + decimalIndex + 1, str + decimalIndex, decimalPlaces); // 复制小数点之后的部分
  temp[decimalIndex + 1 + decimalPlaces] = '\0';   // 添加字符串结束符

  *number = atof(temp); // 将结果转换回浮点数
}

void GPSTask(void)
{

    uint32_t len = 0, gprmc_len = 0;
    // unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    // unsigned char gprmc[UART_BUFF_SIZE] = {0};
    unsigned char uartReadBuff1[UART_BUFF_SIZE] = "0";
    unsigned char gprmc[UART_BUFF_SIZE] = "0";

    Uart1GpioInit();

    Uart1Config();
    InitMutex();
    while (1)
    {   
        osDelay(1000);
        int rssi = hi_wifi_sta_get_ap_rssi();
        // printf("rssi:%d\n",rssi);
        Rssidistance = convertRSSIToDistance(rssi);
        // printf("RssiDistance:%.2f\n",Rssidistance);
        len = IoTUartRead(HI_UART_IDX_1, uartReadBuff1, UART_BUFF_SIZE);
        char *judge = strstr(uartReadBuff1, "$GPTXT");
        while (judge)
        {
            printf("ERROR:GPTXT\n");
            len = IoTUartRead(HI_UART_IDX_1, uartReadBuff1, UART_BUFF_SIZE);
            judge = strstr(uartReadBuff1, "$GPTXT");
            usleep(U_SLEEP_TIME * 2);
        }

        if (len > 0)
        {

            // 把接收到的数据打印出来 Print the received data
            if (uartReadBuff1[0] == '$')
            {
                for (int i = 0; i < len; i++)
                {
                    // printf("%c", uartReadBuff1[i]);
                    gprmc[i] = uartReadBuff1[i];
                    if (uartReadBuff1[i] == '*')
                    {
                        // printf("%c%c", uartReadBuff1[i + 1], uartReadBuff1[i + 2]);
                        gprmc[i + 1] = uartReadBuff1[i + 1];
                        gprmc[i + 2] = uartReadBuff1[i + 2];
                        gprmc_len = i + 2;
                        break;
                    }
                }
                // printf("\n");
                parseGPRMC(gprmc, gprmc_len);
                osDelay(100);
            }
        }
        // receiveudpData();
        usleep(U_SLEEP_TIME);
    }
}
