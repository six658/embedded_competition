# 基于Hi3861的智能仓储系统

## 项目简介

本项目的智能仓储检测系统旨在搭建一套能够实时监测粮库环境参数、智能调控仓储设备并传输数据至云平台的装置。为了保障长期稳定运行，配备低功耗芯片与节能电路设计，降低整体能耗。系统能够实时监测粮库内温度、湿度、二氧化碳浓度、氧气浓度、可燃气体浓度等参数，支持多类型传感器数据采集、存储与实时追踪。同时，系统可对粮库内的系统设备进行远程开关控制与参数调节，根据环境监测数据自动联动设备运行。采用Wi-Fi通信技术，实现粮库环境数据的高速远程传输，与华为云平台的稳定对接。

## 核心代码说明
### 1. **系统和硬件相关头文件**:

   * `#include "stdio.h"`: 用于标准输入输出功能。
   * `#include "string.h"`: 提供字符串处理功能。
   * `#include "soc_osal.h"`: 可能是系统级的操作系统抽象层。
   * `#include "securec.h"`: 提供安全的字符串操作函数。
   * `#include "osal_debug.h"`: 用于调试输出。
   * `#include "cmsis_os2.h"`: CMSIS RTOS 2.0（用于RTOS的操作系统接口）。
   * `#include "bsp/io_mode_init.h"`: 初始化输入输出模式的函数。
   * `#include "bsp/hal_bsp_sgp30.h"`: 可能是SGP30传感器相关的硬件抽象层接口。

### 2. **传感器与通信协议相关**:

   * `#include "bsp/hal_bsp_sht20.h"`: 可能是SHT20传感器（温湿度）的硬件接口。
   * `#include "bsp/hal_bsp_nfc.h"`: 可能是近场通信（NFC）硬件接口。
   * `#include "bsp/wifi_connect.h"`: WiFi连接相关功能。

### 3. **应用程序初始化和任务管理**:

   * `#include "app_init.h"`: 应用程序初始化函数。
   * `#include "osal_task.h"`: 操作系统任务管理。

### 4. **其他功能**:

   * `#include "watchdog.h"`: 看门狗定时器相关功能。
   * `#include "bsp/oled_show_log.h"`: OLED显示日志功能。
   * `#include "bsp/hal_bsp_pcf8574.h"`: 可能是与PCF8574 I/O扩展器的硬件接口。

