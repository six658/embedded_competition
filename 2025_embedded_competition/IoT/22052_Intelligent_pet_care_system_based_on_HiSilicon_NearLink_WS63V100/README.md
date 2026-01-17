# 作品简介

- 本作品主要是通过智能宠物球来提供远程情感陪伴给家中的宠物。
- 当宠物球识别到猫咪的行为或情绪变化时，会通过物联网技术将数据发送到云端进行分析，然后根据分析结果调整与猫咪的互动方式,以提供适当的情感关怀和陪伴。

# 代码介绍

- client目录下面是本作品client文件即为本项目客户端的主执行代码文件，包含dtof的数据获取和串口的通信，具体代码结构如下所示：
```plaintext
client/
├── dtof/          # DTOF激光雷达数据处理
│   ├── range.c
│   └── range.h
├── sle_client/    # SLE客户端通讯
│   ├── sle_client.c
│   └── sle_client.h
├── uart/          # UART通讯
│   ├── port.c
│   └── port.h
└── client.c       # 客户端主程序

- server/目录下为项目服务器端代码，包含电机控制，mqtt，和sle星闪通讯，server文件即为本项目服务端的主执行代码文件，具体代码结构如下所示：
```plaintext
server/
├── pwm_demo/      # PWM电机控制
│   ├── pwm_control.c
│   └── pwm_control.h
├── sle_mqtt/      # MQTT通讯
│   ├── cjson/
│   │   ├── cjson_demo.c
│   │   └── cjson_demo.h
├── sle/           # SLE通讯协议
│   ├── inc/
│   │   ├── server.h
│   │   └── sle_adv.h
│   ├── src/
│   │   ├── server.c
│   │   └── sle_adv.c
├── wifi/          # WIFI连接管理
│   ├── wifi_connect.c
│   └── wifi_connect.h
├── mqtt_demo.c    # MQTT客户端功能
└── server.c       # 主程序