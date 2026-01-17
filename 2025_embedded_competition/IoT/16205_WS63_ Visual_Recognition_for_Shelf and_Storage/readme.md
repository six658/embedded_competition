作品介绍
本设计基于华为星闪开发板（WS63E 芯片）与 ESP32-CAM 模块，构建了一套 
集货物识别、定位与交互于一体的智能系统。系统通过摄像头实时采集带文字或 
二维码标签的货物图像，数据在边缘端完成预处理后，通过 UART 方式上传至 WS63E 主控，并经 MQTT 协议与华为云 IoT 平台互联存储与分析。

代码介绍

1.mqtt/中的mqtt_demo是本系统的主代码，实现了WS63E与 ESP32-CAM 模块的通信，并接收AHT20中的输出信息控制OLED屏幕的显示，和把摄像头扫描的信息上传云端，具体代码为mqtt_demo.c

2.mqtt/environment中是本系统中AHT20和OLED屏幕相关的代码，实现温湿度测量和OLED显示控制，具体代码为aht20.c; aht20_test.c; ssd1306.c; ssd1306_fonts.c

3.mqtt/cjson中是本系统中创建上传云端所需要的JSON的代码，实现WS63E与云端的互联，具体代码为cjson_demo.c

4.mqtt/wifi中是本系统中连接WIFI的代码，实现WS63E的联网，具体代码为wifi_connect.c

5.mqtt/beep中是本系统中控制蜂鸣器的代码（可选），实现蜂鸣器的响应，具体代码为pwm_demo.c
