# “智家护”——基于WS63的OpenHarmony智能健康管家APP

OpenHarmony WS63 外设演示项目

## 项目简介

“智家护”——基于WS63的OpenHarmony智能健康管家APP，针对老年人及慢病患者健康监护难、突发风险响应慢的痛点，本产品以WS63开发板为硬件核心，深度融合OpenHarmony分布式软总线技术，集成医疗级心率血压监测模块、高精度GPS定位及双向语音交互系统，实现生理数据实时采集→云端AI分析→异常秒级预警的全流程闭环管理。通过配套移动应用，家属可远程查看定位轨迹、接收血压超标等紧急告警，并语音远程指挥设备播报提醒；系统同步生成动态健康图谱与用药指导报告，大幅降低家庭看护成本，为独居老人及慢性病患者构建“监测-预警-干预”的主动式健康守护生态。

本项目基于OpenHarmony系统，提供了两个完整的外设演示项目：

1. **GPS定位演示** - 基于WHEELTEC_G60 GPS模块的定位功能演示
2. **MAX30102血氧检测** - 基于MAX30102传感器的血氧饱和度和心率监测演示

这两个项目展示了如何在OpenHarmony系统上集成和开发各种外设功能，包括传感器驱动、数据解析、云端上传等完整功能。

## 项目特性

### 🌍 GPS定位演示项目
- **实时GPS数据解析**: 支持NMEA协议数据解析
- **自动波特率检测**: 支持9600, 115200, 38400, 57600, 4800多种波特率
- **格式化数据输出**: 清晰显示经纬度、海拔、速度等信息
- **多运行模式**: 支持正常模式、硬件诊断模式、简化测试模式
- **串口通信**: 基于UART接口的稳定通信

### ❤️ MAX30102血氧检测项目
- **血氧饱和度测量**: 实时测量血氧饱和度(70%-100%)
- **心率监测**: 实时监测心率(BPM)
- **温度测量**: 内置温度传感器测量环境温度
- **OLED显示**: 通过SSD1306 OLED显示屏实时显示测量结果
- **云端上传**: 通过MQTT TLS安全上传数据到华为云IoT平台
- **WiFi连接**: 支持WiFi网络连接和状态监控

## 硬件要求

### 开发板
- **HiHope NearLink DK WS63E V03** 

### GPS项目硬件
- **WHEELTEC_G60 GPS模块**
- 连接线
- GPS天线（可选，用于增强信号）

### MAX30102项目硬件
- **MAX30102血氧传感器模块**
- **SSD1306 OLED显示屏** (128x64)
- 连接线

## 硬件连接

### GPS模块连接
```
WS63开发板          GPS模块
PIN2 (UART_RXD) ──── TX
PIN3 (UART_TXD) ──── RX
3.3V ─────────────── VCC
GND ──────────────── GND
```

### MAX30102传感器连接
```
WS63开发板          MAX30102模块
PIN15 (SCL) ──────── SCL
PIN16 (SDA) ──────── SDA
3.3V ─────────────── VCC
GND ──────────────── GND
```

### OLED显示屏连接
```
WS63开发板          OLED显示屏
PIN15 (SCL) ──────── SCL (与MAX30102共用)
PIN16 (SDA) ──────── SDA (与MAX30102共用)
3.3V ─────────────── VCC
GND ──────────────── GND
```

## 快速开始

### 1. 环境准备

确保您的开发环境已正确配置：
- OpenHarmony开发环境
- Python 3.x
- 相关编译工具链

### 2. 编译项目

#### GPS项目编译
```bash
cd src
python build.py ws63-liteos-app
```

#### MAX30102项目编译
```bash
cd src
python build.py ws63-liteos-app
```

### 3. 烧录程序

将编译生成的固件烧录到开发板。

### 4. 运行测试

#### GPS项目运行
1. 按照硬件连接图连接GPS模块
2. 上电运行，程序会自动：
   - 初始化UART接口
   - 检测GPS模块波特率
   - 开始接收和解析GPS数据
   - 显示格式化定位信息

#### MAX30102项目运行
1. 按照硬件连接图连接传感器和显示屏
2. 上电运行，程序会自动：
   - 初始化I2C接口
   - 初始化MAX30102传感器
   - 初始化OLED显示屏
   - 连接WiFi网络
   - 连接华为云IoT平台
   - 开始连续测量并显示结果
   - 上传数据到云端

## 项目结构

```
src/application/samples/peripheral/
├── gpsdemo/                    # GPS定位演示项目
│   ├── gps_demo.c             # 主程序文件
│   ├── gps_demo.h             # 头文件
│   ├── uart_simple_test.c     # 串口测试程序
│   ├── README.md              # 项目说明
│   ├── 使用说明.md            # 详细使用说明
│   ├── 串口乱码解决方案.md    # 问题解决方案
│   ├── build_gps_test.bat     # Windows编译脚本
│   ├── build_gps_test.sh      # Linux编译脚本
│   └── WHEELTEC_G60模块用户手册20240826.pdf
│
└── MAX30102/                   # MAX30102血氧检测项目
    ├── max30102_simple_test.c  # 简单测试程序
    ├── max30102_mqtt_demo.c    # MQTT演示程序
    ├── sensor/                 # 传感器驱动
    │   ├── max30102.c         # 传感器驱动实现
    │   ├── max30102.h         # 传感器驱动头文件
    │   └── 使用说明.md        # 传感器使用说明
    ├── cloud/                  # 云端集成
    │   ├── max30102_cloud.c   # 云端连接实现
    │   ├── max30102_cloud.h   # 云端功能头文件
    │   └── 云端上传使用指南.md # 云端配置说明
    ├── wifi/                   # WiFi连接相关
    ├── utils/                  # 工具脚本
    ├── docs/                   # 开发文档
    ├── deployment/             # 部署相关
    ├── CMakeLists.txt         # 构建配置
    ├── build_config.json      # 构建配置JSON
    └── README.md              # 项目说明
```

## 功能演示

### GPS数据输出示例

程序会以以下格式显示GPS数据：

```
=== GPS定位数据 ===
时间: 08:38:49 - 08:39:24 (实时更新)
纬度: 3116.35745N - 3116.35895N
经度: 12139.35928E - 12139.35785E
定位质量: 1 (有效定位)
卫星数: 17-18颗
海拔: 19.6-20.7米
速度: 0.0 km/h
==================
```

### MAX30102显示界面

OLED显示屏会显示以下信息：
- **血氧饱和度 (SpO2)**: 实时血氧百分比
- **心率 (BPM)**: 实时心率数值
- **温度 (℃)**: 环境温度
- **网络状态**: WiFi连接状态
- **云端状态**: 华为云IoT连接状态

## 技术参数

### GPS模块参数
- **支持波特率**: 9600, 115200, 38400, 57600, 4800
- **数据位**: 8位
- **停止位**: 1位
- **校验位**: 无
- **流控**: 软件流控
- **协议**: NMEA 0183

### MAX30102传感器参数
- **工作电压**: 1.8V/3.3V
- **I2C地址**: 0x57
- **采样率**: 100Hz
- **LED电流**: 可配置 (0-50mA)
- **温度精度**: ±1℃
- **血氧精度**: ±2%

### 云端参数
- **协议**: MQTT over TLS
- **服务器**: 华为云IoT平台
- **数据格式**: JSON
- **上传频率**: 可配置

## 常见问题解决

### GPS项目常见问题

#### 1. 串口乱码
**现象**: 串口输出显示乱码，如：`gㄔRR1%`
**解决方案**:
- 交换TX/RX连接
- 检查波特率设置
- 确认硬件连接正确

#### 2. GPS定位无效
**解决方案**:
- 移至室外开阔地带测试
- 等待GPS模块完成首次定位
- 检查GPS天线连接

### MAX30102项目常见问题

#### 1. I2C通信失败
**解决方案**:
- 检查硬件连接
- 确认I2C地址正确
- 检查电源电压

#### 2. 测量数据异常
**解决方案**:
- 检查传感器放置是否正确
- 确认环境光条件
- 检查LED电流配置

#### 3. 网络连接失败
**解决方案**:
- 检查WiFi配置
- 确认网络密码正确
- 检查信号强度

## 开发指南

### 添加新的传感器

1. **创建传感器驱动文件**
   - 实现初始化函数
   - 实现数据读取函数
   - 实现数据处理算法

2. **集成到主程序**
   - 添加硬件初始化
   - 添加数据读取任务
   - 添加数据处理逻辑

3. **添加云端上传**
   - 配置MQTT连接
   - 实现数据上传逻辑
   - 添加错误处理

### 自定义显示界面

1. **修改OLED显示内容**
   - 更新显示布局
   - 添加新的显示项目
   - 优化显示效果

2. **添加新的通信接口**
   - 实现新的通信协议
   - 添加数据格式转换
   - 集成到现有系统

## 代码架构介绍

### GPS定位项目代码结构

**核心数据结构**
```c
typedef struct {
    float latitude;      // 纬度
    float longitude;     // 经度
    float altitude;      // 海拔
    float speed;         // 速度
    float course;        // 航向
    int satellites;      // 卫星数量
    char timestamp[16];  // 时间戳
    char date[16];       // 日期
    bool valid;          // 数据是否有效
    int fix_quality;     // 定位质量
    float hdop;          // 水平精度因子
    float vdop;          // 垂直精度因子
    float pdop;          // 位置精度因子
    char fix_mode[8];    // 定位模式
} gps_data_t;
```

**主要功能模块**
- UART通信初始化与波特率自动检测
- NMEA协议数据解析（GGA、RMC、GSA、GSV等）
- 数据结构填充与格式化输出
- 硬件配置与模块命令下发

**关键函数举例**
- `gps_uart_init_pin()`：初始化UART引脚
- `gps_uart_init_config()`：配置UART参数
- `detect_baud_rate()`：自动检测波特率
- `parse_gpgga()`/`parse_gprmc()`：解析NMEA语句
- `process_nmea_data()`：处理串口接收数据
- `print_formatted_gps_data()`：格式化输出定位信息

**波特率自动检测算法简述**
```c
static bool detect_baud_rate(void) {
    for (int i = 0; i < BAUD_RATE_COUNT; i++) {
        current_baud_rate = baud_rates[i];
        gps_uart_init_config();
        // ...接收数据并统计有效字符...
        if (total_received > 0 && (float)valid_chars / total_received > 0.5) {
            return true;
        }
    }
    return false;
}
```

---

### MAX30102血氧检测项目代码结构

**核心数据结构**
```c
typedef struct {
    uint32_t red_led;    // 红光LED数值
    uint32_t ir_led;     // 红外光LED数值
    uint8_t heart_rate;  // 心率(BPM)
    uint8_t spo2;        // 血氧饱和度(%) 
    float temperature;   // 温度(℃)
} max30102_data_t;
```

**主要功能模块**
- I2C通信初始化
- MAX30102传感器驱动与数据采集
- 心率/血氧/温度算法处理
- WiFi联网与云端MQTT数据上传
- OLED显示实时数据

**关键函数举例**
- `MAX30102_Init()`：初始化传感器
- `MAX30102_StartMeasurement()`：开始测量
- `MAX30102_ReadFIFO()`：读取原始数据
- `MAX30102_GetHeartRateAndSpO2()`：计算心率和血氧
- `connect_wifi()`：WiFi连接
- `max30102_cloud_upload_data()`：上传数据到云端

**多任务架构示例**
```c
void max30102_sensor_task_entry(void) {
    // 初始化硬件
    uapi_i2c_master_init(1, baudrate, hscode);
    MAX30102_Init();
    MAX30102_StartMeasurement();
    while (1) {
        // 读取FIFO数据
        max30102_data_t fifo_data[4];
        retval = MAX30102_ReadFIFO(fifo_data, 4);
        // ...数据处理与上传...
        osDelay(1000);
    }
}
```

**血氧饱和度计算算法简述**
```c
// SpO2 = A - B * (R/IR)
uint32_t MAX30102_GetHeartRateAndSpO2(uint8_t *heart_rate, uint8_t *spo2) {
    float ratio = (float)red_avg / (float)ir_avg;
    *spo2 = (uint8_t)(104 - 17 * ratio);
    if (*spo2 > 100) *spo2 = 100;
    if (*spo2 < 70) *spo2 = 70;
    return 0;
}
```

---

## 版本信息

- **版本**: 1.0.0
- **开发环境**: OpenHarmony
- **硬件平台**: HiHope NearLink DK WS63E V03 / BearPi-Pico_H3863
- **GPS模块**: WHEELTEC_G60
- **血氧传感器**: MAX30102
- **云端平台**: 华为云IoT

## 许可证

本项目基于Apache License 2.0开源协议。

### v1.0.0 (2024-12-19)
- 初始版本发布
- 支持GPS定位功能
- 支持MAX30102血氧检测
- 集成华为云IoT平台
- 支持OLED显示
- 支持WiFi连接

---

**注意**: 使用前请确保硬件连接正确，并参考各项目的详细文档进行配置。
