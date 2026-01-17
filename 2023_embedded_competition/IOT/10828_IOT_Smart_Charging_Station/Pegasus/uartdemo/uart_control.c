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
#include <stdint.h>
#include <stdbool.h>
#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "iot_gpio.h"
#include "iot_uart.h"
#include "hi_uart.h"
#include "iot_watchdog.h"
#include "iot_errno.h"

#define UART_BUFF_SIZE 65
#define U_SLEEP_TIME   1000000
#define CRC16_POLYNOMIAL 0xA001
int button;
uint16_t OE_Set_voltage = 1100,OE_Set_current = 100;
void Uart1GpioInit(void)
{
    IoTGpioInit(IOT_IO_NAME_GPIO_0);
    // 设置GPIO0的管脚复用关系为UART1_TX Set the pin reuse relationship of GPIO0 to UART1_ TX
    IoSetFunc(IOT_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoTGpioInit(IOT_IO_NAME_GPIO_1);
    // 设置GPIO1的管脚复用关系为UART1_RX Set the pin reuse relationship of GPIO1 to UART1_ RX
    IoSetFunc(IOT_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
}

void Uart1Config(void)
{
    uint32_t ret;
    /* 初始化UART配置，波特率 9600，数据bit为8,停止位1，奇偶校验为NONE */
    /* Initialize UART configuration, baud rate is 9600, data bit is 8, stop bit is 1, parity is NONE */
    IotUartAttribute uart_attr = {
        .baudRate = 115200,
        .dataBits = 8,
        .stopBits = 1,
        .parity = 0,
    };
    ret = IoTUartInit(HI_UART_IDX_1, &uart_attr);
    if (ret != IOT_SUCCESS) {
        printf("Init Uart1 Falied Error No : %d\n", ret);
        return;
    }
}
uint16_t swap_bytes(uint16_t value) {
    return (value >> 8) | (value << 8);
}
uint16_t crc16(uint8_t* data, size_t length) {
    uint16_t crc = 0xFFFF;
    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 0x0001) {
                crc = (crc >> 1) ^ CRC16_POLYNOMIAL;
            }
            else {
                crc >>= 1;
            }
        }
    }
    return swap_bytes(crc);
}
void generateHexStr(uint16_t voltage, uint16_t current, char* hexstr) {
    uint8_t data[11];
    // Slave Address
    data[0] = 0x01;
    // Function Code
    data[1] = 0x10;
    // Register Starting Address
    data[2] = 0x00;
    data[3] = 0x00;
    // Register Address Quantity
    data[4] = 0x00;
    data[5] = 0x02;
    // Write Byte Count
    data[6] = 0x04;
    // Register 0x0000 Content (Voltage)
    data[7] = (voltage >> 8) & 0xFF;
    data[8] = voltage & 0xFF;
    // Register 0x0001 Content (Current)
    data[9] = (current >> 8) & 0xFF;
    data[10] = current & 0xFF;
    // Calculate CRC
    uint16_t crc = crc16(data, 11);
    // Generate hex string
    sprintf(hexstr, "01 10 00 00 00 02 04 %02X %02X %02X  %02X %02X %02X",
        (voltage >> 8) & 0xFF, voltage & 0xFF, (current >> 8) & 0xFF, current & 0xFF,(crc >> 8) & 0xFF, crc & 0xFF);
}
void HexStr(uint16_t OE_Set_voltage,uint16_t OE_Set_current,char* HexStr){
    sprintf(HexStr,"01 10 00 00 00 02 04 %02X %02X ",OE_Set_voltage,OE_Set_current);
}
// 去除字符串中的空格
void removeSpaces(char* str) {
    int count = 0;
    for (int i = 0; str[i]; i++) {
        if (str[i] != ' ')
            str[count++] = str[i];
    }
    str[count] = '\0';
}
// 将十六进制字符串转换为字节数组
void hexStringToByteArray(const char* hexString, unsigned char* byteArray) {
    size_t length = strlen(hexString);
    for (size_t i = 0, j = 0; j < length; i++, j += 2) {
        char hex[3] = { hexString[j], hexString[j + 1], '\0' };
        byteArray[i] = strtol(hex, NULL, 16);
    }
}
static void UartTask(void)
{
    uint16_t voltage = 1200; // Set_Voltage: 12.00V
    uint16_t current = 120; //  Set_Current: 1.20A
    char hexstr[256];

    generateHexStr(voltage, current, hexstr);

    printf("Generated hexstr: %s\n", hexstr);

    size_t hexLength = strlen(hexstr);
    size_t dataLen = hexLength / 3; // 每两个字符表示一个字节

    // 静态分配数据缓冲区
    uint8_t data[128];

    // 将每个两位16进制HEX转换为256进制HEX值
    int dataIndex = 0;
    for (int i = 0; i < hexLength; i += 3) {
        sscanf(&hexstr[i], "%2hhx", &data[dataIndex]);
        dataIndex++;
    }

    // 计算CRC校验和
    uint16_t crc = crc16(data, dataLen);

    // 将CRC16值补充在原有hexstr后面，形成带CRC的hex字符串
    char hexstring[512];

    strncpy(hexstring, hexstr, hexLength);

    sprintf(hexstring + hexLength , "%02X %02X", (crc >> 8) & 0xFF, crc & 0xFF);

    printf("hexstring: %s\n", hexstring);
    unsigned char uartData[UART_BUFF_SIZE] = {0};

    unsigned char hexValue = 0;

    int dataIndex1 = 0;

    // 对UART1的一些初始化 Some initialization of UART1
    Uart1GpioInit();
    // 对UART1参数的一些配置 Some configurations of UART1 parameters
    Uart1Config();

    // 将每个两位16进制HEX转换为256进制HEX值
    int hexLen = strlen(hexstring);
    for (int i = 0; i < hexLen; i += 3) {
        // 读取两位16进制HEX字符并转换为对应的256进制HEX值
        sscanf(&hexstring[i], "%2hhx", &hexValue);
        uartData[dataIndex1++] = hexValue;
    }

    uint32_t count = 0;
    uint32_t uartLen = 0;
    unsigned char uartReadBuff[UART_BUFF_SIZE] = {0};
    const char* read_hexString1;

    unsigned char read_uartData1[UART_BUFF_SIZE] = {0};
    int read_dataIndex2 = 0;
    bool device_on_Status =(button ? true :false) ;//通过小程序中的开启按键来判断充电桩是否处于开启状态
            if (device_on_Status){
                 read_hexString1 = "01 06 00 12 00 00 29 CF ";//控制充电桩的关闭
                 printf("switch_on:%d\n",device_on_Status);
                }
            else{
                 read_hexString1 = "01 06 00 12 00 01 E8 0F ";//控制充电桩的开启
                 printf("switch_off:%d\n",device_on_Status);
                }
    unsigned char read_hexValue1 = 0;
    // 将每个两位16进制HEX转换为256进制HEX值
    int read_hexLen1 = strlen(read_hexString1);
    for (int j= 0;j < read_hexLen1; j += 3) {
        // 读取两位16进制HEX字符并转换为对应的256进制HEX值
        sscanf(&read_hexString1[j], "%2hhx", &read_hexValue1 );
        read_uartData1[read_dataIndex2++] = read_hexValue1;
        IoTUartWrite(HI_UART_IDX_1, read_uartData1, read_dataIndex2);
        usleep(U_SLEEP_TIME);
    }
    while (1) {
        // 通过UART1 发送数据 Send data through UART1
        IoTUartWrite(HI_UART_IDX_1, uartData, dataIndex);
        usleep(U_SLEEP_TIME);
        // 通过UART1 接收数据 Receive data through UART1
        uartLen = IoTUartRead(HI_UART_IDX_1, uartReadBuff, UART_BUFF_SIZE);
        usleep(U_SLEEP_TIME);
        count++;
    }
}

void UartExampleEntry(void)
{
    osThreadAttr_t attr;
    IoTWatchDogDisable();

    attr.name = "UartTask";
    attr.attr_bits = 0U;
    attr.cb_mem = NULL;
    attr.cb_size = 0U;
    attr.stack_mem = NULL;
    attr.stack_size = 15 * 1024; // 任务栈大小*1024 stack size 5*1024
    attr.priority = osPriorityNormal;

    if (osThreadNew((osThreadFunc_t)UartTask, NULL, &attr) == NULL) {
        printf("[UartTask] Failed to create UartTask!\n");
    }
}

APP_FEATURE_INIT(UartExampleEntry);


