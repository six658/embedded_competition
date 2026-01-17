# Hi3861 IoT 开发板项目

## 项目简介

这是一个基于华为 Hi3861 芯片的物联网开发板项目，集成了多种传感器和执行器模块，适用于物联网应用开发和学习。

## 硬件平台

- **开发板**: 普中-Hi3861
- **主控芯片**: 华为 Hi3861
- **操作系统**: OpenHarmony LiteOS-M
- **开发环境**: OpenHarmony DevEco Studio

## 项目结构

```
├── include/                 # 头文件目录
│   ├── bsp_adc.h           # ADC驱动
│   ├── bsp_beep.h          # 蜂鸣器驱动
│   ├── bsp_dc_motor.h      # 直流电机驱动
│   ├── bsp_dht11.h         # DHT11温湿度传感器驱动
│   ├── bsp_ds18b20.h       # DS18B20温度传感器驱动
│   ├── bsp_exti.h          # 外部中断驱动
│   ├── bsp_gpio.h          # GPIO驱动
│   ├── bsp_key.h           # 按键驱动
│   ├── bsp_led.h           # LED驱动
│   ├── bsp_mqtt.h          # MQTT通信驱动
│   ├── bsp_nfc.h           # NFC模块驱动
│   ├── bsp_oled.h          # OLED显示屏驱动
│   ├── bsp_pwm.h           # PWM驱动
│   ├── bsp_relay.h         # 继电器驱动
│   ├── bsp_sg90.h          # SG90舵机驱动
│   ├── bsp_sr04.h          # SR04超声波传感器驱动
│   ├── bsp_step_motor.h    # 步进电机驱动
│   ├── bsp_time.h          # 时间相关驱动
│   ├── bsp_uart.h          # 串口驱动
│   ├── bsp_wifi.h          # WiFi驱动
│   └── oledfont.h          # OLED字体文件
├── src/                    # 源文件目录
│   ├── bsp_adc.c           # ADC驱动实现
│   ├── bsp_beep.c          # 蜂鸣器驱动实现
│   ├── bsp_dc_motor.c      # 直流电机驱动实现
│   ├── bsp_dht11.c         # DHT11温湿度传感器驱动实现
│   ├── bsp_ds18b20.c       # DS18B20温度传感器驱动实现
│   ├── bsp_exti.c          # 外部中断驱动实现
│   ├── bsp_gpio.c          # GPIO驱动实现
│   ├── bsp_key.c           # 按键驱动实现
│   ├── bsp_led.c           # LED驱动实现
│   ├── bsp_mqtt.c          # MQTT通信驱动实现
│   ├── bsp_nfc.c           # NFC模块驱动实现
│   ├── bsp_oled.c          # OLED显示屏驱动实现
│   ├── bsp_pwm.c           # PWM驱动实现
│   ├── bsp_relay.c         # 继电器驱动实现
│   ├── bsp_sg90.c          # SG90舵机驱动实现
│   ├── bsp_sr04.c          # SR04超声波传感器驱动实现
│   ├── bsp_step_motor.c    # 步进电机驱动实现
│   ├── bsp_time.c          # 时间相关驱动实现
│   ├── bsp_uart.c          # 串口驱动实现
│   └── bsp_wifi.c          # WiFi驱动实现
├── 12_dc_motor/            # 直流电机实验
│   ├── BUILD.gn            # 构建配置
│   └── template.c          # 实验代码
├── 20_oled/                # OLED显示实验
│   ├── BUILD.gn            # 构建配置
│   └── template.c          # 实验代码
└── 39_smoke/               # 烟雾传感器实验
    ├── BUILD.gn            # 构建配置
    ├── template.c          # 实验代码
    └── 接线图.png          # 接线图
```

## 实验模块

### 1. 直流电机实验 (12_dc_motor)
- **功能**: 控制直流电机的前进、后退、左转、右转和停止
- **主要特性**:
  - 支持PWM调速控制
  - 多方向运动控制
  - 实时任务调度
- **应用场景**: 小车控制、机器人运动控制

### 2. OLED显示实验 (20_oled)
- **功能**: OLED液晶显示屏显示温湿度信息
- **主要特性**:
  - 支持中文字符显示
  - 实时温湿度监测
  - 图形绘制功能
- **应用场景**: 环境监测显示、信息展示

### 3. 烟雾传感器实验 (39_smoke)
- **功能**: 烟雾浓度检测和报警
- **主要特性**:
  - ADC模拟量采集
  - 阈值报警功能
  - 蜂鸣器报警提示
- **应用场景**: 火灾报警、空气质量监测

## 支持的传感器和执行器

### 传感器模块
- **DHT11**: 温湿度传感器
- **DS18B20**: 数字温度传感器
- **SR04**: 超声波距离传感器
- **烟雾传感器**: 气体浓度检测
- **ADC模块**: 模拟量采集

### 执行器模块
- **直流电机**: 运动控制
- **步进电机**: 精确位置控制
- **SG90舵机**: 角度控制
- **继电器**: 开关控制
- **LED**: 状态指示
- **蜂鸣器**: 声音提示

### 通信模块
- **WiFi**: 无线网络连接
- **UART**: 串口通信
- **MQTT**: 物联网通信协议
- **NFC**: 近场通信

## 开发环境搭建

### 系统要求
- Windows 10/11 或 Linux
- OpenHarmony DevEco Studio
- Hi3861 SDK

### 安装步骤
1. 下载并安装 OpenHarmony DevEco Studio
2. 配置 Hi3861 开发环境
3. 导入项目到 DevEco Studio
4. 配置编译环境

### 编译和烧录
```bash
# 编译项目
hpm install
hpm build

# 烧录到开发板
hpm flash
```

## 使用说明

### 运行实验
1. 选择要运行的实验模块
2. 按照接线图连接硬件
3. 编译并烧录程序
4. 观察实验现象

### 代码结构
每个实验模块包含：
- `template.c`: 主程序文件
- `BUILD.gn`: 构建配置文件
- 相关文档和接线图

## 技术特性

- **实时操作系统**: 基于 LiteOS-M 的实时任务调度
- **多任务并发**: 支持多个任务同时运行
- **硬件抽象层**: 统一的 BSP 驱动接口
- **模块化设计**: 易于扩展和维护

## 许可证

本项目基于 Apache License 2.0 开源协议。

## 技术支持

- **官方网站**: [www.prechin.cn](http://www.prechin.cn)
- **在线视频**: [Bilibili 频道](https://space.bilibili.com/2146492485)
- **技术支持**: 深圳市普中科技有限公司

## 更新日志

### V1.0 (2024-06-05)
- 初始版本发布
- 支持直流电机、OLED显示、烟雾传感器等基础实验
- 完整的 BSP 驱动库
- 多任务实时操作系统支持

## 贡献指南

欢迎提交 Issue 和 Pull Request 来改进项目。

---

**注意**: 使用前请仔细阅读相关文档，确保硬件连接正确，避免损坏设备。 