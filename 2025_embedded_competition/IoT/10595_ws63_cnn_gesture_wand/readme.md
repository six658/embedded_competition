# 基于星闪WS63的智能家居遥控手杖

## 项目简介
本项目基于星闪WS63开发智能家居遥控手杖，创新性融合通感一体技术：1）通过星闪WS63大带宽、低时延特性实现全屋设备联动控制；2）利用内置LSM6DSV16X六轴传感器完成手势识别模型）的端侧部署。系统集成HomeAssistant生态，支持MQTT协议自动发现，扩展小智语音助手实现多模态交互。

## 目录结构说明
```
code/
├── Board/ #
│ └─── wand/ # 手杖的主控程序源码
│     ├── classifier # 实现CNN手写希腊字母识别
│     ├── nnom_lib # 模型推理依赖库
│     └── 其他相关源码文件 # 包含GPIO、WiFi连接、MQTT消息处理等辅助代码（官方SDK提供）
├── CNN/ # 使用 tensorflow 框架训练神经网络，使用 nnom 库进行量化
└── xiaozhi-server-plugin/ # 集成在xiaozhi-esp32-server中的homeassistant插件，用于控制灯光
```

## 主要功能介绍

### 1. 高精度手势识别
采用六轴传感器采集运动数据，基于CNN深度学习模型实现实时识别，支持识别α、β、γ等五种常见希腊字母手写体识别。
### 2. 智能家居平台集成
采用标准MQTT协议实现设备接入，无缝对接开源智能家居生态HomeAssistant，支持全屋智能场景定制。

### 3. 多模态交互体验
集成热门开源项目xiaozhi-esp32-server，开发LLM Function Calling插件，实现自然语言交互与手势控制的融合应用。


## 代码核心说明

### `mqtt/mqtt.c`
- 设备发现：向云端注册设备，更新设备的实体ID。
- 状态上报：周期性将当前设备状态上报HomeAssistant。

### `classifier.c` 和 `weights.h`
- 加载权重文件初始化模型。
- 载入传感器数据进行推理。


