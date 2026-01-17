# 基于WS63和星闪技术的多模态火情监测与智能消防疏散系统

---

## 📌 项目简介
本项目以集成星闪模块的WS63系列芯片为核心处理器，配合WS63专用SDK等开发工具设计开发，充分发挥星闪技术独立组网、直接通信的特点实现火情感知设备、门控设备与中控室的直接通信，不依赖第三方网络，保障信息传递快速稳定；通过温度、烟雾、火焰等多类传感器采集火情数据，结合WS63技术特性实现精准监测与预警；能通过星闪通信技术实时回传火灾信息，由中控室下发策略联动控制逃生门与隔离门，日常便于管理，紧急时确保通道畅通，且支持双向实时信息交互，提升应急效率。

---

## 🧱 项目结构

27595_Multi-mode fire monitoring and intelligent fire evacuation system based on WS63 and star flash technology/
├── bear/                      # 中控模块源码
│   ├── test/                  # 中控模块源码目录
│   │   ├── hal_bsp_ssd1306/                
│   │   │   └── hal_bsp_ssd1306.c/.h          # OLED驱动源码
│   │   ├── CMakeLists.txt                      # 配置文件
│   │   └── sle_02_client_multi_conn.c/.h           # 包括中继节点功能（接收并发送数据），OLED显示数据源码
│   ├── CMakeLists.txt                   # 配置文件
│   └── Kconfig                     # 配置文件
├── door/                             # 智能门控与疏散模块源码
│   ├── test/             # 智能门控与疏散模块模块源码目录
│   │   ├── sle_server.c/.h         # 包括接收星闪数据，解析并联动消防门，疏散引导逻辑源码
│   │   ├── sle_server_adv.c/.h           # 星闪广播源码
│   │   └── CMakeLists.txt                      # 配置文件
│   ├── CMakeLists.txt               # 配置文件
│   └── Kconfig                      # 配置文件
├── fire_sle_client/                             # 火情感知模块源码
│   ├── test/             # 火情感知模块源码目录
│   │   ├── bsp/         
│   │   │   └── bsp.c/.h         # 蜂鸣器驱动源码
│   │   ├── sht20/    
│   │   │   └── hal_bsp_sht20.c/.h         # sht20传感器驱动源码
│   │   ├── sle_server.c/.h         # 包括获取烟雾传感器、温度传感器、热释电红外传感器数据，控制蜂鸣器，发送星闪数据源码
│   │   ├── sle_server_adv.c/.h           # 星闪广播源码
│   │   └── CMakeLists.txt                    # 配置文件
│   ├── CMakeLists.txt                   # 配置文件
│   └── Kconfig                      # 配置文件
├── CMakeLists.txt                             # 配置文件
├── Kconfig                             # 配置文件
└── README.md                        # 项目说明文档（即本文件）

