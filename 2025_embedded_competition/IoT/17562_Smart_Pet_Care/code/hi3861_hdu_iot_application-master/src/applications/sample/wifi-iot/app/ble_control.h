#ifndef BLE_CONTROL_H
#define BLE_CONTROL_H

#include <stdint.h>
#include "iot_uart.h"
#include "iot_gpio.h"
#include "iot_gpio_ex.h"

// 蓝牙配置
#define BLE_UART_ID      2   // UART2
#define BLE_BAUDRATE     115200
#define BLE_RX_BUF_SIZE  128

// 事件定义
#define BLE_DATA_RECEIVED_EVENT  (1 << 0)
#define BLE_TIMEOUT_EVENT        (1 << 1)

// GPIO配置
#define BLE_TX_GPIO      IOT_IO_NAME_GPIO_11  // UART2 TXD
#define BLE_RX_GPIO      IOT_IO_NAME_GPIO_12  // UART2 RXD
#define BLE_TX_FUNC      IOT_IO_FUNC_GPIO_11_UART2_TXD
#define BLE_RX_FUNC      IOT_IO_FUNC_GPIO_12_UART2_RXD

// 初始化蓝牙
void BleUartInit(void);

// 启动蓝牙通信
void StartBleCommunication(void);

// 处理UART数据（在主循环中调用）
void BleProcessUartData(void);

// 发送蓝牙数据
void BleSendData(const char *data);

// 上报加速度数据
void ReportAccelAndGyroData(const char *modeRaw, const char *score, const char *petTemp);




#endif