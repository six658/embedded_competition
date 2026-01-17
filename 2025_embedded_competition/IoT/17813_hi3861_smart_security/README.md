基于 Hi3861 的家庭智能安防系统开发文档
一、项目简介
本项目基于华为 Hi3861V100 开发板，构建家庭智能安防系统。集成烟雾、人体红外等传感器，依托鸿蒙 OS 多任务调度与 Wi-Fi 通信（借助wifi_connector相关代码实现 ），结合pca9555拓展 I/O 功能，实现环境实时监测、异常智能报警、状态本地显示与云端上报，为家庭安全提供低成本、高可靠的物联网解决方案，守护居家环境安全。
二、目录结构说明.  
├── app_demo_iot.c       // 系统主控逻辑，集成传感器任务、报警与联动控制  
├── app_demo_iot.h       // 主控模块头文件，定义全局变量、函数声明  
├── BUILD.gn             // 编译配置文件，指定源码依赖、编译规则  
├── cjson_init.c         // CJSON 初始化与封装，用于数据格式化（适配云端通信）  
├── cjson_init.h         // CJSON 功能头文件，定义 JSON 操作接口  
├── hal_iot_adc.c        // ADC 驱动实现，支持烟雾传感器模拟量采集  
├── hal_iot_gpio_ex.c    // GPIO 拓展驱动，适配红外传感器、蜂鸣器等外设控制  
├── hwyw_control.c       // 设备控制逻辑，包含蜂鸣器等执行器操作  
├── iot_adc.h            // ADC 驱动头文件，定义 ADC 初始化、读取接口  
├── iot_config.h         // 系统配置文件，定义传感器阈值、引脚映射等常量  
├── iot_gpio_ex.h        // GPIO 拓展头文件，声明 GPIO 复用、方向设置函数  
├── iot_main.c           // 系统入口封装，初始化任务、启动调度  
├── iot_main.h           // 主入口头文件，定义任务创建、系统初始化接口  
├── iot_profile.c        // 设备Profile 实现，规范传感器数据上报格式（适配华为云等平台）  
├── iot_profile.h        // Profile 头文件，定义数据上报、解析结构体  
├── oled_ssd1306.c       // OLED 显示驱动，实现本地状态可视化输出  
├── oled_ssd1306.h       // OLED 驱动头文件，声明显示控制函数  
├── pca9555.c            // PCA9555 拓展芯片驱动，扩展 I/O 接口功能  
├── pca9555.h            // PCA9555 头文件，定义拓展 I/O 操作接口  
├── wifi_connector.c     // Wi-Fi 连接模块，实现开发板网络接入、保持通信  
├── wifi_connector.h     // Wi-Fi 头文件，声明网络连接、数据收发函数  
└── README.md            // 项目说明文档，含功能介绍
三、主要功能介绍
1. 传感器数据采集
烟雾检测：通过hal_iot_adc.c驱动 ADC 采集 MQ-2 传感器模拟量，经ReadSmokeConcentration函数转换为浓度值（结合iot_config.h中阈值判断异常 ）；
人体红外监测：hal_iot_gpio_ex.c配置 GPIO7 为输入，ReportHumanDetectionStatus实时读取 HC-SR501 电平，判断人体活动；
数据输出：烟雾浓度、人体状态通过oled_ssd1306.c在 OLED 本地显示，同时经iot_profile.c封装为标准格式，准备上报云端。
2. 异常智能报警
烟雾报警：当烟雾浓度≥iot_config.h中SMOKE_THRESHOLD时，触发hwyw_control.c中蜂鸣器逻辑，通过 PWM 驱动蜂鸣器分级报警；
入侵报警：检测到人体且系统处于警戒模式时，hwyw_control.c调用iot_profile.c相关函数，经wifi_connector上报报警信息。
3. 设备联动控制
本地联动：烟雾报警时，hwyw_control.c自动控制蜂鸣器，降低风险；
远程控制：通过wifi_connector接收云端指令，修改iot_config.h中阈值，远程启停传感器采集。
4. 物联网通信与控制
通信协议：基于wifi_connector实现 Wi-Fi 接入，配合cjson_init封装 JSON 数据，通过 MQTT 协议对接华为云；
功能支持：定时通过iot_profile上报传感器数据，接收云端控制指令并解析执行，网络中断后自动重连恢复通信。
5. 设备状态管理
本地状态：oled_ssd1306.c驱动 OLED 屏，循环显示烟雾浓度、人体状态、系统模式；
云端状态：借助iot_profile规范数据格式，云端存储设备在线状态。
四、代码核心说明
1. app_demo_iot.c
功能：系统主控逻辑，集成传感器任务创建、设备初始化、报警联动调度；
关键逻辑：
void SensorMonitoringSystemEntry(void) {  
    // 初始化硬件、创建任务  
    GA12N20Init(); //初始化  
    osThreadNew(SmokeDetectionTask, NULL, &smokeAttr); // 烟雾检测任务  
    osThreadNew(HumanDetectionTask, NULL, &irAttr);    // 红外检测任务  }  
2. iot_profile.c
功能：规范设备数据上报格式，适配物联网平台华为云；
核心操作：
void ReportSmokeToCloud(uint32_t conc, bool isAlarm) {  
    cJSON *root = cJSON_CreateObject();  
    cJSON_AddNumberToObject(root, "smoke_conc", conc);  
    cJSON_AddBoolToObject(root, "is_alarm", isAlarm);  
    // 结合 wifi_connector 发送 JSON 数据  
    SendToCloud(root);  
    cJSON_Delete(root);  }  
3. wifi_connector.c
功能：实现 Hi3861 网络接入、数据收发；
关键函数：
void WifiConnect(void) {  
    WifiInit(); // 初始化 Wi-Fi 驱动  
    WifiStartScan(); // 扫描热点  
    WifiConnectToAP("SSID", "PASSWORD"); // 连接家庭网络  }  
4. BUILD.gn
作用：配置编译依赖与模块规则；
关键配置：
static_library("hwyw_control") {
  sources = [
    "hal_iot_gpio_ex.c",
    "hwyw_control.c",
    "oled_ssd1306.c",
    "hal_iot_adc.c",
    "//third_party/ssd1306/ssd1306_fonts.c",
    "app_demo_iot.c",
    "cjson_init.c",
    "iot_main.c",
    "iot_profile.c",
    "pca9555.c",
    "wifi_connecter.c",
  ]

  include_dirs = [
    "./",
    "//utils/native/lite/include",
    "//kernel/liteos_m/kal/cmsis",
    "//base/iot_hardware/peripheral/interfaces/kits",
    "//third_party/ssd1306",
    "//device/soc/hisilicon/hi3861v100/sdk_liteos/include/base",
    "//device/soc/hisilicon/hi3861v100/sdk_liteos/third_party/lwip_sack/include/lwip",
    "//third_party/cJSON",
    "//device/hisilicon/hispark_pegasus/sdk_liteos/third_party/mbedtls/include/mbedtls",
    "//foundation/communication/wifi_lite/interfaces/wifiservice",
    "//device/hisilicon/hispark_pegasus/sdk_liteos/third_party/paho.mqtt.c/include/mqtt",
    "//device/hisilicon/hispark_pegasus/sdk_liteos/third_party/libcoap/include/coap2",
    "//kernel/liteos_m/kal/libmemory:libmemory",
    "//device/hisilicon/hispark_pegasus/sdk_liteos:libmem",
    "//base/iot_hardware/peripheral/interfaces/kits:mem",
    ]
}

通过本文档，可快速理解系统架构、功能实现与开发流程，适配家庭安防场景的二次开发（如扩展传感器、优化云端交互 ）。