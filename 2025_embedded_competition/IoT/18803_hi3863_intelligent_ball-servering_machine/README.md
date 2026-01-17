# 智能乒乓球发球机项目

---

## 📌 项目简介
本项目基于 Hi3863 嵌入式平台与 Android App，设计实现了一套具有角度闭环控制、BLE蓝牙低功耗通信、云台式舵机结构的智能乒乓球发球机系统。用户可通过手机App远程设置发球参数，实现多模式、高精准度、低延迟的自动发球控制。

---

## 🧱 项目结构

18803_hi3863_intelligent_ball-servering_machine/
├── Android_app/                      # Android App 源码
│   └── PingPong/                    # App完整工程目录
├── code/                             # 嵌入式端源码
│   ├── ble_uart_server/             # BLE连接模块与驱动模块源码目录
│   │   ├── ble_uart_server.c/.h         # BLE服务主逻辑（注册、接收指令、派发控制）
│   │   ├── ble_uart_server_adv.c/.h     # 广播信息配置模块
│   │   ├── motor_control.c/.h           # 电机驱动模块
│   │   ├── servo_control.c/.h           # 舵机控制（左右、上下、旋转）
│   │   ├── pid_control.c/.h             # PID控制算法（闭环角度调节）
│   │   ├── mpu6050.c/.h                 # MPU6050传感器驱动（姿态采集）
│   │   └── ...                          # 其他驱动或辅助模块
│   ├── ble_uart.c                   # main函数入口 + BLE串口适配逻辑
│   ├── board.json                   # 板级资源配置文件（引脚、设备树等）
│   ├── CMakeLists.txt               # LiteOS构建脚本
│   └── Kconfig                      # 编译选项配置文件
└── README.md                        # 项目说明文档（即本文件）


## ⚙️ 备注  
以上源代码都只是重要代码，也就是节选，并不能直接下载复现
