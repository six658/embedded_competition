# 作品简介
+ 本项目针对酒店行李寄存管理中存在的行李数量多、查找困难、系统成本高等问题，提出一种基于星闪（SLE）技术的智能行李寄存系统。系统以4G星闪网关为核心，通过低功耗星闪标签绑定行李，并结合移动端APP实现用户信息管理与行李匹配，快速寻呼，提升存取效率。星闪技术具备超低功耗、低延迟等优势，确保标签长期稳定运行，降低维护成本。该系统有效解决传统行李寄存管理混乱、用户体验差等问题，助力酒店实现智能化、高效化运营。

## 项目结构
+ code/BS21_tag 目录下是 BS21行李标签程序源码，实现了根据不同场景切换睡眠/工作状态，并在适合的时机恢复外设，控制蜂鸣器和灯光，在星闪接收方面，设计了相关报文，包括目的mac和消息版本号以及国密加密通信来保证只处理来自特定网关的消息。
```
code/
└── BS21_tag/
    ├──.vscode/
    ├── low_power/
    ├── main/
    ├── my_gpio/
    ├── my_pwm/
    ├── my_secret/
    ├── my_timer/
    └── sle_protocol/
```

+ code/WS63_4G_Gateway 目录下是WS63 4G Cat.1网关的程序源码，实现了4G L610模块和WS63之间的串口通信，在星闪收发方面，设置了设计了相关报文，包括目的mac和消息版本号以及国密加密通信来保证发送到特定设备，实现消息的准确性和低时延。还基于MQTT 设计了4G OTA升级方案，实现快速远程维护。
```
WS63_4G_Gateway/
├──.vscode/
├── inc/
└── src/
    ├── CMakeLists.txt
    ├── component.c
    ├── gt_common.c
    ├── l610_uart.c
    ├── main.c
    ├── nv_data.c
    ├── OTA.c
    ├── Queue.c
    ├── sle_announce.c
    ├── sle_client.c
    ├── sle_component.c
    ├── sle_uart.c
    └── CMakeLists.txt
```