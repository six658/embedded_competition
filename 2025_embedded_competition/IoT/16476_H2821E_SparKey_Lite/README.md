# 启旋星键Lite

## 作品简介

基于星闪的双芯片分布式智能键盘系统，采用**纽扣电池供电+全无线架构**，通过Hi2821E双芯片实现物理分离

-   **键盘端**：运行星闪LiteOS实时操作系统，驱动EC11旋钮、TFT LCD及5键矩阵，支持**单手操作**
-   **Dongle端**：专注星闪 HID多协议转换（含Surface Dial轮盘控制）
   -   **双模通信**：
  连接模式：PC生产力控制（办公/媒体）
 广播模式：直控智能家居（灯具/PWM调光）
-   **扩展创新**：
  软件终端支持自定义按键（一键启动软件/网站）
  无线无接口设计（纽扣电池供电，免除线材束缚）

以**星闪双模通信+分布式架构**为核心，结合**自定义扩展+无线无接口设计**，重新定义生产力工具边界。

## 硬件组成
 **键盘智控端**：
-   5个物理按键 + 1个EC11编码器(旋钮) + 1个1.8寸TFT-LCD显示屏
[![111.jpg](https://i.postimg.cc/QxF50Hms/111.jpg)](https://postimg.cc/xcScdjBF)
[![2025-07-09-171431-689.jpg](https://i.postimg.cc/JzwyxKtc/2025-07-09-171431-689.jpg)](https://postimg.cc/Tp9YYVVp)

**Dongle连接端**：

[![2025-07-09-171545-853.jpg](https://i.postimg.cc/C5B1HfgQ/2025-07-09-171545-853.jpg)](https://postimg.cc/p5vRPryf)
## 代码介绍

### 键盘智控端
[![20250709160041549.png](https://i.postimg.cc/sgRX7X0T/20250709160041549.png)](https://postimg.cc/gnNmPYph)

**核心功能**：
1.  **按键功能**：根据不同模式发送不同的控制命令

[![20250709154651441.png](https://i.postimg.cc/g0gkCKc7/20250709154651441.png)](https://postimg.cc/NyrcTmH8)

[![20250709154811772.png](https://i.postimg.cc/7h869ZZP/20250709154811772.png)](https://postimg.cc/5YgbN1zD)
  
  -   办公模式：锁屏/解锁、复制/粘贴、全屏截图、一键切屏
   -   家居模式：智能家居控制（包括WS63星闪灯，星闪门禁，风扇和空调）
   -   娱乐模式：方向键控制(上下左右)
   
2.  **编码器功能**：
    
   -   办公模式：实现了EC11旋转编码器的驱动和设置，通过发送特殊的HID设备报告描述符，使得PC端将设备识别为Surface Dial设备，支持Surface Dial全功能
 
[![20250709173348226.png](https://i.postimg.cc/XqkFbZ2q/20250709173348226.png)](https://postimg.cc/jnCC6jYY)

 [![20250709160116724.png](https://i.postimg.cc/50wQBYWg/20250709160116724.png)](https://postimg.cc/FdHKmKRk)
 
 [![20250709154329270.png](https://i.postimg.cc/1RrN4qH5/20250709154329270.png)](https://postimg.cc/2335K3MP)
  
  -   家居模式：通过SLE-PWM广播控制LED亮度
  
 [![20250709154811772.png](https://i.postimg.cc/7h869ZZP/20250709154811772.png)](https://postimg.cc/5YgbN1zD)

 [![20250709154905210.png](https://i.postimg.cc/yx1x0LP6/20250709154905210.png)](https://postimg.cc/8JYTSB9x)
 
   -   娱乐模式：视频连续播放控制
 
  [![20250709154905210.png](https://i.postimg.cc/yx1x0LP6/20250709154905210.png)](https://postimg.cc/8JYTSB9x)

3.  **显示功能**：LCD屏显示当前模式和按键功能，按键按下后有交互反应

[![20250709173749219.png](https://i.postimg.cc/C5byL0Dz/20250709173749219.png)](https://postimg.cc/30rfnPtT)

[![20250709173926730.png](https://i.postimg.cc/rwFH7xhd/20250709173926730.png)](https://postimg.cc/N5SbH9vY)

[![20250709174026296.png](https://i.postimg.cc/3RMnrvZF/20250709174026296.png)](https://postimg.cc/94pGJzKD)

### **Dongle桥接端**：

[![20250709174253491.png](https://i.postimg.cc/GhMK8NQ2/20250709174253491.png)](https://postimg.cc/RNHK2g25)

**核心功能**：

 1. **注册设备信息**：发送HID设备报告描述符，注册为HID设备
 
[![20250709160633772.png](https://i.postimg.cc/Sx3GVMHb/20250709160633772.png)](https://postimg.cc/PCbZ5PtS)

 [![20250709160116724.png](https://i.postimg.cc/50wQBYWg/20250709160116724.png)](https://postimg.cc/FdHKmKRk)


2.  **命令解析**：消息队列管理缓冲区，高频率使用不同功能无冲突，接收来自键盘端的5字节控制命令

[![20250709160633772.png](https://i.postimg.cc/Sx3GVMHb/20250709160633772.png)](https://postimg.cc/PCbZ5PtS)

3.  **HID模拟**：
  -   键盘功能：发送各种键盘组合键(Ctrl+C、Win+L等)
  -   Surface Dial功能：支持Surface Dial的旋转和按压

 [![20250709155931917.png](https://i.postimg.cc/4x9cfF2j/20250709155931917.png)](https://postimg.cc/75qhXXkN)

 [![20250709160116724.png](https://i.postimg.cc/50wQBYWg/20250709160116724.png)](https://postimg.cc/FdHKmKRk)
 
4.  **系统控制**：
   -   自动解锁(输入预设密码)
   -   锁屏、截图、切换桌面等系统操作
  
  [![20250709155931917.png](https://i.postimg.cc/4x9cfF2j/20250709155931917.png)](https://postimg.cc/75qhXXkN)



## **按键功能自定义终端**

键盘按键支持自定义，可以修改为其它功能
支持运行程序，打开文件，快捷键，发送文本，打开网页

在software目录下的名称为main的程序点击打开即可使用

[![20250709163449368.png](https://i.postimg.cc/63m6GByc/20250709163449368.png)](https://postimg.cc/DJ139kQ4)

