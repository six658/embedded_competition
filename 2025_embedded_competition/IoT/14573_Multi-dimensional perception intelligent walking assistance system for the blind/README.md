## 1.1 作品简介

**功能介绍：** 本作品是通过GPIO 00和 GPIO 01实现超声波测距，通过GPIO 07和 GPIO 08复用为UART功能实现RFID识别，通过GPIO 15,GPIO 16复用为UART功能实现蓝牙连接手机，手机接收蓝牙发送的距离与卡号信息实现导航与路况识别功能。 当读卡器读取到卡号时，通过蓝牙发送到手机；单片机通过超声波模块的高电平时间计算出距离时，也通过蓝牙发送到手机。

**软件概述：** GPIO引脚输出高低电平状态

**硬件概述：** 通过GPIO 00连接超声波TRIG和 GPIO 01连接超声波ECHO，通过GPIO 07复用为UART_RXD和 GPIO 08复用为UART_TXD连接M4255-HA RFID读卡器，通过GPIO 15复用为UART_TXD,GPIO 16复用为UART_RXD连接HC-06蓝牙无线通信模块。

## 1.2 约束与限制

### 1.2.1 支持应用运行的芯片和开发板

本示例支持开发板：HiHope_NearLink_DK3863E_V03

### 1.2.2 支持API版本、SDK版本

本示例支持版本号：1.10.101及以上

### 1.2.3 支持IDE版本、支持配套工具版本

本示例支持IDE版本号：1.0.0.6及以上；

## 2.1代码介绍
在\IOT\14573_Multi-dimensional perception intelligent walking assistance system for the blind\blind_navigation_system_demo目录下是盲人多维感知智慧行走辅助系统的核心代码，实现了 UART 串口通信、超声波测距、RFID 识别 及模块协同控制功能，具体代码结构如下所示：
![硬件具体代码结构图](image.png)
而在\IOT\14573_Multi-dimensional perception intelligent walking assistance system for the blind\SpeakAndListen2目录下是盲人多维感知智慧行走辅助系统应用程序的源码，软件部分主要是Android应用程序，负责数据处理、算法实现和用户界面，具体代码结构如下所示：
![应用程序具体代码结构图](image-1.png)
