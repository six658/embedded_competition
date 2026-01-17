#### 系统概述

本系统实现了嵌入式设备同时支持 TCP、本地 MQTT 和云端 MQTT 通信的功能，可广泛应用于智能家居、环境监测等物联网场景。系统通过多任务机制实现不同通信协议的并发运行，并整合了传感器数据采集、设备控制等功能。


##### 功能特点

1. 多协议通信：同时支持 TCP、本地 MQTT、云端 MQTT 通信、BLE通信和SLE通信
2. 传感器数据采集：支持温湿度、光照等环境数据采集
3. 设备控制：支持电机、LED、继电器等设备控制
4. 网络切换：支持 WiFi 网络动态切换与重连
5. 多任务处理：基于 RTOS 实现任务间并发执行


#### 目录结构

main/
├── devices/
│   ├── third_part/ （第三方库相关）
│   ├── ble_init.c
│   ├── ble_init.h
│   ├── ble_server_adv.c
│   ├── ble_server_adv.h
│   ├── ble_server.h
│   ├── bsp.c
│   ├── bsp.h
│   ├── DC_motor.c
│   ├── DC_motor.h
│   ├── hal_bsp_ap3216.c
│   ├── hal_bsp_ap3216.h
│   ├── hal_bsp_aw2013.c
│   ├── hal_bsp_aw2013.h
│   ├── hal_bsp_sht20.c
│   ├── hal_bsp_sht20.h
│   ├── hal_bsp_ssd1306.c
│   ├── hal_bsp_ssd1306.h
│   ├── mqtt_user.c
│   ├── mqtt_user.h
│   ├── sle_init.c
│   ├── sle_init.h
│   ├── sle_server_adv.c
│   ├── sle_server_adv.h
│   ├── sle_server.h
│   ├── step_motor.c
│   ├── step_motor.h
│   ├── TCP.c
│   ├── TCP.h
│   ├── uart_yuy.c
│   └── uart_yuy.h
│   ├── wifi_connect.c
│   └── wifi_connect.h
├── CMakeLists.txt （CMake构建配置文件）
└── main.c （主程序入口）


##### 系统架构

系统采用模块化设计，主要包含以下模块：

1. 通信模块：TCP 通信、本地 MQTT、云端 MQTT
2. 传感器模块：温湿度传感器、光照传感器
3. 设备控制模块：电机控制、LED 控制、继电器控制
4. 网络模块：WiFi 连接、网络状态监测
5. 任务管理模块：多任务创建与调度


#### 通信协议说明
1. TCP 通信
功能：实现设备与 TCP 服务器的长连接通信，支持数据收发与心跳检测
连接流程：
创建 Socket 套接字
连接到指定 IP 和端口的服务器
发送心跳包保持连接
接收服务器指令并处理

2. 本地 MQTT 通信
功能：实现设备与本地 MQTT 服务器的通信，支持数据发布与订阅
主题设计：
发布主题：MQTT_TOPIC_PUB - 发布环境数据
订阅主题：switch、fan、motor等 - 接收设备控制指令

3. 云端 MQTT 通信
功能：实现设备与云端 MQTT 服务器的通信，支持属性上报与指令接收
数据交互：
上报属性：温度、湿度、光照强度、设备状态
接收指令：设备控制、参数配置

4. 传感器与设备接口
传感器接口
温湿度传感器：SHT20，支持温度和湿度数据采集
环境传感器：AP3216C，支持红外、光照、接近检测
电源管理：AW2013，支持电源管理与 RGB 控制
设备控制接口
步进电机：支持正反转控制与速度调节
直流电机：支持速度控制
GPIO 控制：支持 LED、继电器等设备控制
OLED 显示：SSD1306，支持状态显示与数据展示


#### 任务结构

系统采用多任务机制，主要任务包括：

1. TCP 通信任务：负责 TCP 连接管理与数据交互
2. 本地 MQTT 任务：负责本地 MQTT 通信与数据发布订阅
3. 云端 MQTT 任务：负责云端 MQTT 通信与属性上报
4. BLE 通信任务：负责蓝牙通信与网络切换管理
5. SLE 通信任务：负责 SLE 协议通信与设备控制


#### 编译与运行
1. 环境要求
WS63鸿蒙星闪开发板（支持 WiFi 与多任务系统）
开发工具链（根据具体平台配置）
MQTT 服务器（本地与云端）
TCP 服务器

2. 编译步骤
配置开发环境与工具链
导入项目文件到开发环境
配置 WiFi 连接参数（SSID 与密码）
配置 MQTT 服务器连接参数
编译项目生成可执行文件

3. 运行说明
将程序烧录到开发板
设备自动连接 WiFi 网络
各通信任务自动启动并建立连接
通过服务器端发送指令测试功能
设备状态通过 OLED 显示屏实时显示


#### 代码结构说明
1. /* 主要文件结构 */
- app_init.h: 应用初始化
- common_def.h: 公共定义
- wifi_device.h: WiFi设备接口
- MQTTClientPersistence.h: MQTT持久化接口
- devices/: 设备驱动目录
  - mqtt_user.h: MQTT用户接口
  - TCP.h: TCP通信接口
  - 各类传感器与设备驱动
- 主要任务函数:
  - tcp_communication_task: TCP通信任务
  - mqtt_communication_task: 本地MQTT任务
  - mqtt_cloud_communication_task: 云端MQTT任务
  - ble_main_task: BLE通信任务
  - sle_server_task: SLE通信任务
- main_task: 主任务，负责创建各子任务


#### 配置与调试
1. 网络配置
// WiFi配置 - 修改为实际使用的WiFi信息
if (wifi_connect("lhj", "20242023") == ERRCODE_SUCC) {

2. MQTT 配置
// MQTT服务器配置 - 根据实际情况修改
MQTTClient mqtt_client_1 = mqtt_local_init();   mqtt_user.h的 #define MQTT_SERVER_1_URL "192.168.43.67:1883" 

3. TCP 配置
// TCP服务器IP配置 - 修改为实际TCP服务器IP。TCP服务器即为打开APP的平板或手机。
char *tcp_server_ip = "192.168.43.42";


#### 调试输出
系统通过printf输出调试信息，包括：

网络连接状态
任务启动状态
数据收发记录
错误信息提示


#### 注意事项

使用前需修改 WiFi 连接参数为实际网络信息
MQTT 服务器地址需根据实际情况配置
TCP 服务器 IP 地址需正确设置

网络切换时会重新初始化各通信任务
设备控制指令需与协议定义一致
故障排除
网络连接失败：
检查 WiFi 名称与密码是否正确
检查网络信号强度
确认路由器配置

MQTT 连接失败：
检查 MQTT 服务器地址与端口
确认 MQTT 服务器运行状态
检查客户端 ID 与认证信息

TCP 连接失败：
检查 TCP 服务器 IP 与端口
确认 TCP 服务器运行状态
检查网络连通性
数据收发异常：
检查数据格式是否符合协议
确认通信主题是否正确
检查数据缓冲区大小