# 作品简介

- 本作品为基于Pegaus和Taurus套件的机动车驾驶行为监测与安全交互系统。
- 使用Hi3861V100实现对底层数据的采集与控制，并通过各类传感器获取车辆内部环境信息，实时在OLED屏幕上显示相关数据。同时将采集的环境数据、异常警报信息及定位信息同步上传至华为云平台，实现远程监控与智能分析。
- 使用Hi3516DV300实现AI图像智能分析，利用YOLOv5进行图像处理，实现对驾驶过程中的危险行为检测，并根据检测结果进行相应的语音提醒。同时，系统支持手势识别功能，可根据不同手势通过串口控制Pegasus。视频画面通过RTSP协议进行实时传输，便于用户远程观测以及监控。
- 通过微信小程序实现车辆环境数据的可视化展示与环境调节控制，同时根据上传的预警信息与经纬度数据，进行相应的警告处理、地图展示及定位导航功能。


# 代码介绍

代码部分分为Pegasus端代码、Taurus代码以及微信小程序代码三部分

### Pegasus代码

- Pegasus 端代码主要负责传感器的数据采集与驱动控制，并将采集到的数据上报至华为云平台，同时通过串口与Taurus进行通信

  1.`bsp_aht20.c`实现驱动AHT20模块进行温湿度数据采集

  2.`bsp_bh1750.c`实现驱动BH1750模块进行光照数据采集

  3.`bsp_gps.c`用于对GPS模块进行数据解析，得到经纬度信息

  4.`bsp_hx711.c`实现对碰撞信息进行检测

  5.`bsp_led.c`这个文件实现车内的所有驱动设备

  6.`bsp_sg90.c`实现舵机的驱动，控制车门车窗

  7.`bsp_uart.c`串口定义以及驱动

  8.`oled_ssd1306.c`实现oled的显示与驱动

  9.`oled_fonts.h`存储oled字库数据

  10.`iot_config.h`存放WiFi热点信息和华为云三元组信息

  11.`my_demo_iot.c`代码功能主要实现部分，包括传感器数据采集、控制、云平台数据上报和Taurus串口数据交互


  具体代码结构如下所示：

  ![image-20250708114811231](README.assets/image-20250708114811231.png)

### Taurus代码

- Taurus目录下面是AI端主体功能实现部分，包括yolov5图像处理，手势识别，RTSP视频推流，音频播报以及Pegasus串口数据交互

- ai_sample目录下包含Taurus端代码，目录结构如下：
![image-20250708121235234](README.assets/image-20250708121235234.png)

- 其中ai_infer_process 包含模型的创立，图像的推理，图像识别置信度的调节等，目录结构如下：
![image-20250708124976876](README.assets/image-20250708124976876.png)

- interconnection_server 文件包含 GPIO 引脚的定义，以及串口的发送与接收功能，是实现串口互联的关键文件。目录结构如下：
![image-20250708125841272](README.assets/image-20250708125841272.png)

- scenario 目录下的hand_classify文件是本项目AI功能实现的核心文件，主要功能均在该文件中完成。目录结构如下：
![image-20250708130564545](README.assets/image-20250708130564545.png)

- smp 文件是程序的主要运行之处，负责实现按键控制、光敏传感器读取、镜片切换、AI处理、RTSP推流以及串口数据接收等功能，目录结构如下：
![image-20250708131345643](README.assets/image-20250708131345643.png)

- rtsp_sample 目录主要包含视频编码与解码流程的实现，以及RTSP连接的相关过程，其目录结构如下：
![image-20250708131989878](README.assets/image-20250708131989878.png)

- acc_file 目录下存放与不同行为对应的语音播报文件，其中的 models子目录包含本项目使用的AI模型文件，目录结构如下：
![image-20250708133067543](README.assets/image-20250708133067543.png)

具体移植请查看:[<u>进行参考</u>](https://gitee.com/HiSpark/HiSpark_NICU2023/blob/master/5.5%20%E9%99%84%E5%BD%95.md#https://gitee.com/link?target=https%3A%2F%2Fblog.csdn.net%2FWu_GuiMing%2Farticle%2Fdetails%2F116425367)

### 微信小程序代码

- 位于App目录中，主要负责对Pegasus进行驱动控制。在检测到异常信息时，系统可自动触发报警机制，并结合位置信息实现地图可视化展示与实时导航引导，目录结构如下：

![image-20250708134336489](README.assets/image-20250708134336489.png)

