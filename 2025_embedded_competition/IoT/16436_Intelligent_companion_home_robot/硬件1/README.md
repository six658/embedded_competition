# 普中-Hi3861开发板项目

## 项目简介

这是一个基于华为Hi3861芯片的物联网开发板项目，由深圳市普中科技有限公司开发。项目提供了丰富的硬件驱动和示例代码，涵盖了从基础GPIO操作到复杂网络通信的完整功能。

## 硬件平台

- **开发板**: 普中-Hi3861开发板
- **主控芯片**: 华为Hi3861
- **开发环境**: OpenHarmony LiteOS

## 项目结构

```
pz_hi3861/
├── common/                 # 通用硬件驱动库
│   └── bsp/
│       ├── include/        # 头文件目录
│       ├── src/           # 源文件目录
│       └── nfc/           # NFC相关代码
└── demo/                  # 示例代码目录
    ├── 00_template/       # 工程模板
    ├── 01_os_task/        # 操作系统任务示例
    ├── 02_os_queue/       # 队列示例
    ├── 03_os_binary_semaphore/  # 二值信号量
    ├── 04_os_count_semaphore/   # 计数信号量
    ├── 05_os_mutex/       # 互斥锁
    ├── 06_os_event/       # 事件
    ├── 07_os_timer/       # 定时器
    ├── 08_led/            # LED控制
    ├── 09_beep/           # 蜂鸣器
    ├── 10_relay/          # 继电器
    ├── 11_key/            # 按键
    ├── 12_dc_motor/       # 直流电机
    ├── 13_step_motor/     # 步进电机
    ├── 14_exti/           # 外部中断
    ├── 15_time/           # 时间相关
    ├── 16_pwm/            # PWM控制
    ├── 17_uart/           # 串口通信
    ├── 18_adc/            # ADC模数转换
    ├── 19_ds18b20/        # 温度传感器
    ├── 20_oled/           # OLED显示屏
    ├── 21_nfc/            # NFC功能
    ├── 22_wifi_ap/        # WiFi热点模式
    ├── 23_wifi_sta/       # WiFi站点模式
    ├── 24_wifi_udp/       # WiFi UDP通信
    ├── 25_wifi_tcp/       # WiFi TCP通信
    ├── 26_wifi_mqtt/      # MQTT协议
    ├── 27_wifi_huawei_iotda/  # 华为IoT平台
    ├── 28_dht11/          # DHT11温湿度传感器
    ├── 29_hc-sr04/        # 超声波测距
    ├── 30_sg90/           # SG90舵机
    ├── 31_touch_key/      # 触摸按键
    ├── 32_ir_xj/          # 红外接收
    ├── 33_ir_bz/          # 红外发射
    ├── 34_sound/          # 声音传感器
    ├── 35_tilt/           # 倾斜传感器
    ├── 36_vibrate/        # 振动传感器
    ├── 37_fire/           # 火焰传感器
    ├── 38_raindrop/       # 雨滴传感器
    ├── 39_smoke/          # 烟雾传感器
    ├── 40_temp_sense/     # 温度传感器
    ├── 41_light_sense/    # 光敏传感器
    └── 42_ps2/            # PS2接口
```

## 硬件驱动库 (common/bsp/)

### 基础外设驱动
- **LED控制** (`bsp_led.h/c`) - LED指示灯控制
- **按键** (`bsp_key.h/c`) - 按键输入检测
- **蜂鸣器** (`bsp_beep.h/c`) - 蜂鸣器控制
- **继电器** (`bsp_relay.h/c`) - 继电器开关控制

### 电机控制
- **直流电机** (`bsp_dc_motor.h/c`) - 直流电机控制
- **步进电机** (`bsp_step_motor.h/c`) - 步进电机控制
- **舵机** (`bsp_sg90.h/c`) - SG90舵机控制

### 传感器驱动
- **DHT11** (`bsp_dht11.h/c`) - 温湿度传感器
- **DS18B20** (`bsp_ds18b20.h/c`) - 数字温度传感器
- **超声波** (`bsp_sr04.h/c`) - HC-SR04超声波测距
- **ADC** (`bsp_adc.h/c`) - 模拟量采集

### 显示和通信
- **OLED** (`bsp_oled.h/c`) - OLED显示屏驱动
- **UART** (`bsp_uart.h/c`) - 串口通信
- **NFC** (`bsp_nfc.h/c`) - NFC功能模块

### 网络通信
- **WiFi** (`bsp_wifi.h/c`) - WiFi连接管理
- **MQTT** (`bsp_mqtt.h/c`) - MQTT协议通信

### 其他功能
- **PWM** (`bsp_pwm.h/c`) - PWM信号输出
- **外部中断** (`bsp_exti.h/c`) - 外部中断处理
- **时间** (`bsp_time.h/c`) - 时间相关功能

## 示例代码 (demo/)

项目提供了42个详细的示例代码，涵盖：

### 操作系统基础 (01-07)
- 任务创建和管理
- 队列通信
- 信号量和互斥锁
- 事件和定时器

### 基础硬件控制 (08-17)
- LED、蜂鸣器、继电器控制
- 按键输入检测
- 电机控制
- 外部中断
- PWM输出
- 串口通信
- ADC采集

### 传感器应用 (18-21)
- 温度传感器
- OLED显示
- NFC功能

### 网络通信 (22-27)
- WiFi热点和站点模式
- UDP/TCP通信
- MQTT协议
- 华为IoT平台接入

### 综合传感器应用 (28-42)
- 各种环境传感器
- 红外通信
- 声音、振动检测
- 安全传感器（火焰、烟雾等）

## 编译和运行

### 环境要求
- OpenHarmony开发环境
- Hi3861 SDK
- 编译工具链

### 编译步骤
1. 进入项目根目录
2. 修改 `demo/BUILD.gn` 文件，取消注释要编译的示例
3. 执行编译命令

### 示例编译
```bash
# 编译LED示例
# 在demo/BUILD.gn中取消注释: "08_led:template"

# 编译WiFi示例
# 在demo/BUILD.gn中取消注释: "22_wifi_ap:template"
```

## 使用说明

1. **选择示例**: 在 `demo/BUILD.gn` 中取消注释对应的示例
2. **硬件连接**: 参考各示例目录中的接线图
3. **编译下载**: 编译代码并下载到开发板
4. **观察现象**: 查看串口输出的调试信息

## 技术支持

- **公司网址**: [www.prechin.cn](http://www.prechin.cn)
- **在线视频**: [B站视频教程](https://space.bilibili.com/2146492485)
- **购买地址**: 请联系普中科技

## 许可证

Copyright (c) 2024-2034, 深圳市普中科技有限公司

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

   http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

## 更新日志

- **V1.0** (2024-06-05): 初始版本发布
  - 包含42个示例代码
  - 完整的硬件驱动库
  - 支持多种传感器和外设 