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
 
#include <hi_stdlib.h>
#include <hi_time.h>
#include <hisignalling_protocol.h>
#include <hi_uart.h>
#include <app_demo_uart.h>
#include <iot_uart.h>
#include <hi_gpio.h>
#include <hi_io.h>
#include "iot_gpio_ex.h"
#include "ohos_init.h"
#include "cmsis_os2.h"
#include "app_demo_iot.h"
#include <hi_task.h>
#include "iot_pwm.h"
#include "ssd1306_oled.h"
#include "app_demo_multi_sample.h"

#ifndef IOT_GPIO_VALUE0
#define IOT_GPIO_VALUE0 0
#endif
#ifndef IOT_GPIO_VALUE1
#define IOT_GPIO_VALUE1 1
#endif

UartDefConfig uartDefConfig = {0};
static unsigned char lastHelmetStatus = 0xFF; // 0xFF:未知, 0x01:戴, 0x02:未戴

static int isBuzzerBusy = 0;
static unsigned int buzzerStartTime = 0; // 蜂鸣器开始时间
static const unsigned int BUZZER_DURATION_MS = 6000; // 蜂鸣器持续时间6秒

// 性能监控变量
static unsigned int frameCount = 0;
static unsigned int lastFrameTime = 0;
static unsigned int totalBytesReceived = 0;

// 全局变量用于存储当前状态，供app_demo_iot.c使用
static unsigned char currentHelmetStatus = 0xFF;
static unsigned char currentReflectiveClothesStatus = 0xFF;

// 添加立即上传标志位
static int needImmediateHelmetUpload = 0;
static int needImmediateReflectiveClothesUpload = 0;
static unsigned char pendingHelmetStatus = 0xFF;
static unsigned char pendingReflectiveClothesStatus = 0xFF;

// 声明立即上传函数
extern void ImmediateReportHelmetStatus(unsigned char status);
extern void ImmediateReportReflectiveClothesStatus(unsigned char status);

// 获取当前头盔状态的函数
unsigned char GetCurrentHelmetStatus(void)
{
    return currentHelmetStatus;
}

// 获取当前反光衣状态的函数
unsigned char GetCurrentReflectiveClothesStatus(void)
{
    return currentReflectiveClothesStatus;
}

// 检查是否需要立即上传头盔状态
int CheckNeedImmediateHelmetUpload(unsigned char *status)
{
    if (needImmediateHelmetUpload) {
        *status = pendingHelmetStatus;
        needImmediateHelmetUpload = 0;
        return 1;
    }
    return 0;
}

// 检查是否需要立即上传反光衣状态
int CheckNeedImmediateReflectiveClothesUpload(unsigned char *status)
{
    if (needImmediateReflectiveClothesUpload) {
        *status = pendingReflectiveClothesStatus;
        needImmediateReflectiveClothesUpload = 0;
        return 1;
    }
    return 0;
}

static void Uart1GpioCOnfig(void)
{
#ifdef ROBOT_BOARD
    IoSetFunc(HI_IO_NAME_GPIO_5, IOT_IO_FUNC_GPIO_5_UART1_RXD);
    IoSetFunc(HI_IO_NAME_GPIO_6, IOT_IO_FUNC_GPIO_6_UART1_TXD);
    /* IOT_BOARD */
#elif defined (EXPANSION_BOARD)
    IoSetFunc(HI_IO_NAME_GPIO_0, IOT_IO_FUNC_GPIO_0_UART1_TXD);
    IoSetFunc(HI_IO_NAME_GPIO_1, IOT_IO_FUNC_GPIO_1_UART1_RXD);
#endif
}

int SetUartRecvFlag(UartRecvDef def)
{
    if (def == UART_RECV_TRUE) {
        uartDefConfig.g_uartReceiveFlag = HI_TRUE;
    } else {
        uartDefConfig.g_uartReceiveFlag = HI_FALSE;
    }
    
    return uartDefConfig.g_uartReceiveFlag;
}

int GetUartConfig(UartDefType type)
{
    int receive = 0;

    switch (type) {
        case UART_RECEIVE_FLAG:
            receive = uartDefConfig.g_uartReceiveFlag;
            break;
        case UART_RECVIVE_LEN:
            receive = uartDefConfig.g_uartLen;
            break;
        default:
            break;
    }
    return receive;
}

void ResetUartReceiveMsg(void)
{
    (void)memset_s(uartDefConfig.g_receiveUartBuff, sizeof(uartDefConfig.g_receiveUartBuff),
        0x0, sizeof(uartDefConfig.g_receiveUartBuff));
    uartDefConfig.g_uartLen = 0;
}

unsigned char *GetUartReceiveMsg(void)
{
    return uartDefConfig.g_receiveUartBuff;
}

static hi_void *UartDemoTask(char *param)
{
    hi_u8 uartBuff[UART_BUFF_SIZE] = {0};
    hi_unref_param(param);
    printf("Initialize uart demo successfully, waiting for data from hand_classify...\n");
    printf("Expected protocol: AA 55 [status] FF\n");
    printf("Status values: 0x01=Helmet, 0x02=Person, 0x03=Reflective, 0x04=Other\n");
    Uart1GpioCOnfig();
    for (;;) {
        uartDefConfig.g_uartLen = IoTUartRead(DEMO_UART_NUM, uartBuff, UART_BUFF_SIZE);
        if (uartDefConfig.g_uartLen > 0) {
            totalBytesReceived += uartDefConfig.g_uartLen;
            
            // 简化原始数据显示，只在调试时显示
            // printf("UART raw data (%d bytes): ", uartDefConfig.g_uartLen);
            // for (int i = 0; i < uartDefConfig.g_uartLen; i++) {
            //     printf("%02X ", uartBuff[i]);
            // }
            // printf("\r\n");

            // 循环查找完整的4字节帧 AA 55 data FF
            for (int i = 0; i < uartDefConfig.g_uartLen - 3; i++) {
                // 检查帧头 AA 55 和帧尾 FF
                if (uartBuff[i] == 0xAA && uartBuff[i+1] == 0x55 && uartBuff[i+3] == 0xFF) {
                    unsigned char status = uartBuff[i+2];
                    frameCount++;
                    unsigned int currentTime = hi_get_milli_seconds();
                    
                    printf("Frame #%u: AA 55 %02X FF -> ", frameCount, status);
                    
                    // 处理不同状态
                    switch (status) {
                        case 0x01: // 头盔
                            printf("Helmet detected\r\n");
                            if (lastHelmetStatus != 0x01) {
                                // 检测到戴头盔，立即停止蜂鸣器
                                if (isBuzzerBusy) {
                                    IoTPwmStop(0);
                                    isBuzzerBusy = 0;
                                    printf("Buzzer stopped\r\n");
                                }
                                // 状态发生变化，立即设置标志位
                                needImmediateHelmetUpload = 1;
                                pendingHelmetStatus = 0x01;
                            }
                            // 设置头盔状态：0x01表示佩戴头盔
                            currentHelmetStatus = 0x01;
                            break;
                            
                        case 0x02: // 人
                            printf("Person detected\r\n");
                            if (lastHelmetStatus != 0x02 && !isBuzzerBusy) {
                                // 检测到人，启动蜂鸣器
                                isBuzzerBusy = 1;
                                buzzerStartTime = hi_get_milli_seconds();
                                IoSetFunc(HI_GPIO_IDX_9, HI_PWM_OUT);
                                IoTGpioSetDir(HI_GPIO_IDX_9, HI_GPIO_DIR_OUT);
                                IoTPwmStart(0, PWM_DUTY, PWM_SMALL_DUTY);
                                printf("Buzzer started\r\n");
                            }
                            if (lastHelmetStatus != 0x02) {
                                // 状态发生变化，立即设置标志位
                                needImmediateHelmetUpload = 1;
                                pendingHelmetStatus = 0x02;
                            }
                            // 设置头盔状态：0x02表示未佩戴头盔
                            currentHelmetStatus = 0x02;
                            break;
                            
                        case 0x03: // 反光衣
                            printf("Reflective clothes detected\r\n");
                            if (currentReflectiveClothesStatus != 0x03) {
                                // 状态发生变化，立即设置标志位
                                needImmediateReflectiveClothesUpload = 1;
                                pendingReflectiveClothesStatus = 0x03;
                            }
                            // 设置反光衣状态：0x03表示佩戴反光衣
                            currentReflectiveClothesStatus = 0x03;
                            break;
                            
                        case 0x04: // 其他衣服
                            printf("Other clothes detected\r\n");
                            if (currentReflectiveClothesStatus != 0x04) {
                                // 状态发生变化，立即设置标志位
                                needImmediateReflectiveClothesUpload = 1;
                                pendingReflectiveClothesStatus = 0x04;
                            }
                            // 设置反光衣状态：0x04表示未佩戴反光衣
                            currentReflectiveClothesStatus = 0x04;
                            break;
                            
                        default:
                            printf("Unknown status 0x%02X\r\n", status);
                            break;
                    }
                    
                    // 性能监控：每10帧显示一次统计信息
                    if (frameCount % 10 == 0) {
                        printf("Stats: %u frames, %u bytes, avg %.1f ms/frame\r\n", 
                               frameCount, totalBytesReceived, 
                               lastFrameTime > 0 ? (float)(currentTime - lastFrameTime) / 10.0f : 0.0f);
                    }
                    lastFrameTime = currentTime;
                    
                    // 检查蜂鸣器是否需要停止（已经响了6秒）
                    if (isBuzzerBusy) {
                        if (currentTime - buzzerStartTime >= BUZZER_DURATION_MS) {
                            IoTPwmStop(0);
                            isBuzzerBusy = 0;
                            printf("Buzzer auto-stopped\r\n");
                        }
                    }
                    lastHelmetStatus = status;
                    
                    // 跳过这个完整的帧，继续查找下一个帧
                    i += 3; // 跳过当前帧的剩余字节
                }
            }
        }
        TaskMsleep(2); /* 进一步减少到2ms，最大化响应速度 */
    }
    return HI_NULL;
}

/*
 * This demo simply shows how to read datas from UART2 port and then echo back.
 */
hi_void UartTransmit(hi_void)
{
    hi_u32 ret = 0;

    IotUartAttribute uartAttr = {
        .baudRate = 115200, /* baudRate: 115200 */
        .dataBits = 8, /* dataBits: 8bits */
        .stopBits = 1, /* stop bit */
        .parity = 0,
    };
    /* Initialize uart driver */
    ret = IoTUartInit(DEMO_UART_NUM, &uartAttr);
    if (ret != HI_ERR_SUCCESS) {
        printf("Failed to init uart! Err code = %d\n", ret);
        return;
    }
    printf("UART1 initialized successfully (115200, 8N1)\n");
    
    /* 初始化蜂鸣器PWM，只需一次 */
    IoTPwmInit(0);
    printf("PWM buzzer initialized\n");
    
    /* Create a task to handle uart communication */
    osThreadAttr_t attr = {0};
    attr.stack_size = UART_DEMO_TASK_STAK_SIZE;
    attr.priority = UART_DEMO_TASK_PRIORITY;
    attr.name = (hi_char*)"uart demo";
    if (osThreadNew((osThreadFunc_t)UartDemoTask, NULL, &attr) == NULL) {
        printf("Failed to create uart demo task!\n");
    } else {
        printf("UART demo task created successfully\n");
    }
}
SYS_RUN(UartTransmit);