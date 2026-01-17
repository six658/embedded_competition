# 基于WS63的智能家居安全联动系统

----------------



## 作品简介

#### 本作品实现了家居安全的三大核心任务：火灾检测、防盗功能与环境监测，同时各功能均可通过星闪通信实现OLED报警信息输出：

- ##### **火灾检测：**

  融合烟雾、温度、光敏等多传感器信息判断火情，在高温（超过40°C）时系统自动解锁门锁，辅助住户在危险中逃生，并通过OLED与蜂鸣器联动报警提示。

- ##### 防盗功能：

  依靠人体红外传感器识别频繁靠近与试探性动作，一旦检测到异常移动，立即触发报警信号提醒住户注意防范。

- ##### 环境监测：

  实时采集温湿度数据，保障居住环境舒适性；在无异常情况下，用户可通过按键手动控制门锁开关。

- ##### 联动预警：

  系统基于星闪通信技术构建多主板协同架构，当任一主板检测到异常情况时，可将报警信息无线传输至其他主板并在OLED上显示，增强局域范围内的联动预警能力。

- ##### 应用场景：

  可以用于现代家居环境，有火灾预报警需求的家庭或工厂，不宜工作人员长时间靠近（非工作人员全程检测）的工厂环境及有重要设备有防盗安全考量的技术场所。

## 代码介绍

### 目录结构说明

```
├─buttonunlock                    # 按键实现门禁解锁，以下两个模块通用
│      button_unlock.c
│      CMakeLists.txt
│
├─environment                     # 安全系统的本地实现，除去了星闪通信部分，可以在本地实现OLED显示
│      aht20.c
│      aht20.h
│      aht20_test.c
│      aht20_test.h
│      CMakeLists.txt
│      README.md
│      ssd1306.c
│      ssd1306.h
│      ssd1306_fonts.c
│      ssd1306_fonts.h
│
└─SLE_LED                          # 智能家居安全系统的主文件，两块主板实现星闪通信
    │  CMakeLists.txt              # 编译选项
    │  Kconfig 
    │  README.md
    │
    ├─SLE_LED_Client               # 安全系统客户端模块（终端显示）
    │  ├─inc
    │  │      SLE_LED_Client.h     # 客户端模块对外提供的接口头文件
    │  │
    │  └─src
    │          SLE_LED_Client.c    # 客户端主逻辑源文件，实现控制逻辑与通信处理
    │          ssd1306.c           # OLED驱动源文件
    │          ssd1306.h           # OLED驱动头文件
    │          ssd1306_fonts.c     # OLED显示用的字体库源文件
    │          ssd1306_fonts.h     # 字体库头文件
    │
    └─SLE_LED_Server
        ├─inc
        │      SLE_LED_Server.h    # 服务端基础功能接口头文件
        │      SLE_LED_Server_adv.h# 服务端扩展功能
        │
        └─src
                aht20.c            # 温湿度传感器（AHT20）驱动源文件
                aht20.h
                aht20_test.h      
                SLE_LED_Server.c   # 服务端主逻辑源文件，实现基础安全逻辑
                SLE_LED_Server_adv.c# 服务端扩展逻辑源文件，实现高级检测与处理功能
                ssd1306.c
                ssd1306.h
                ssd1306_fonts.c
                ssd1306_fonts.h    # 预留服务端OLED显示接口
```



### 核心函数说明

```c
static void *adc_task(void *arg);
```

控制所有ADC通道，包括光敏传感器、人体红外传感器、可燃气体传感器。

```c
static void *pwm_task(void *arg);
```

控制蜂鸣器报警。

```c
static void *led_task(void *arg);
```

控制LED灯闪烁报警。

```c
static void example_oled(char* m);
```

控制OLED屏输出。

```c
static int example_sle_led_server_task(const char *arg);
```

控制星闪设备服务端连接主函数。

```c
static int example_sle_led_client_task(const char *arg）;
```

控制星闪设备客户端连接主函数。

```c
static void *button_task(const char *arg);
```

按键控制门禁解锁。

###  引脚定义

| 模块 / 设备    | 引脚             |
| -------------- | ---------------- |
| 按键           | GPIO14           |
| OLED显示屏     | TXD1,RXD1(主板1) |
| YELLOW_LED     | GPIO10           |
| 蜂鸣器         | GPIO9            |
| 门锁           | GPIO2            |
| 温湿度传感器   | TXD1,RXD1(主板2) |
| 光敏电阻传感器 | GPIO8（ADC1）    |
| 人体红外传感器 | GPIO12（ADC5）   |
| 可燃气体传感器 | GPIO11（ADC4）   |



