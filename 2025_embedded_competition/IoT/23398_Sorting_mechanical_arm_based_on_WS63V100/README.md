在海参智能分拣系统中，海思星闪WS63EV100作为核心通信板，承担视觉识别模块（昇腾 Atlas 200I DK A2）与机械臂控制模块的无线数据交互任务。
依托星闪原生的低时延特性，实现视觉检测结果（海参位姿、分类信息）与机械臂状态指令的实时传递，保障 “检测 - 决策 - 执行” 链路的高效衔接；其抗干扰能力适配分拣场景的复杂环境，确保通信稳定性；通过主从设备架构设计，星闪链路无缝融入系统现有控制逻辑，为视觉与机械臂的协同提供可靠无线连接支撑

sle_wifi_coexist  # SLE与WiFi共存技术项目
├─ README.md  # 项目概述与使用指南
├─ CMakeLists.txt  # CMake构建配置文件
├─ Kconfig  # 内核配置选项（用于系统裁剪与功能选择）

# 机械臂控制客户端模块（与下位机通信）
├─ SLE_UNITREE_Client  
│  ├─ inc  # 头文件目录
│  │  ├─ uart_unitree.h  # 宇树机械臂串口通信协议定义
│  │  └─ SLE_UNTREE_Client.h  # 客户端核心接口（声明初始化、数据发送/接收函数）
│  └─ src  # 源代码目录
│     ├─ SLE_UNTREE_Client.c  # 客户端核心实现（连接管理、消息循环）
│     └─ uart_unitree.c  # 串口通信底层实现（数据帧封装、校验、发送接收）

# 服务器端模块（与上位机/视觉系统通信）
└─ SLE_UNITREE_Server  
   ├─ inc  # 头文件目录
   │  ├─ SLE_UNTREE_Server.h  # 服务器基础接口（初始化、启动/停止服务）
   │  └─ SLE_UNTREE_Server_adv.h  # 高级功能接口（数据缓存、多连接管理）
   └─ src  # 源代码目录
      ├─ SLE_UNTREE_Server.c  # 服务器基础实现（TCP/UDP连接建立、消息分发）
      └─ SLE_UNTREE_Server_adv.c  # 高级功能实现（数据压缩、错误恢复、性能优化）