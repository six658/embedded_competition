### **作品简介：**

基于WS63的森林火灾动态预警系统与星闪/NB-IoT异构通信优化

本森林防火预测预警装置基于海思 ws63 芯片开发，由监测端、网关和手机 App 构成。

**监测端**：部署于森林关键区域，通过 DHT11 温湿度传感器、HX711 称重传感器等传感器采集环境数据，由星闪发送至网关。

**网关**：负责数据中转，通过星闪低延迟接收监测端数据，解析整理后通过NBIOT转发至OneNET物联网平台。

**手机 App** ：实时展示温湿度、重量等数据，综合传感器数据计算可燃物的含水率和森林火险的几率，当数据超安全阈值时触发预警。

### 代码结构：

```plaintext
code
├── Monitoring  # 监测端代码目录
│   ├── CMakeLists.txt  # 监测端的CMake配置文件
│   ├── main.c  # 监测端主程序文件
│   ├── AD.c  # 模拟数字转换相关功能的实现文件
│   ├── AD.h  # 模拟数字转换功能的头文件
│   ├── SLE_Server.c  # SLE服务器
│   ├── HX711.c  # HX711称重传感器
│   ├── DHT11.c  # DHT11温湿度传感器
│   ├── SLE_Server_adv.c  # SLE服务器广播
│   ├── HX711.h  # HX711称重传感器功能的头文件
│   ├── DHT11.h  # DHT11温湿度传感器功能的头文件
│   ├── SLE_Server.h  # SLE服务器功能的头文件
│   ├── SLE_Server_adv.h  # SLE服务器广播功能的头文件
├── Gateway  # 网关代码目录
│   ├── CMakeLists.txt  # 网关的CMake配置文件
│   ├── main.c  # 网关主程序文件
│   ├── SSD1306_Data.c  # OLED显示所需的数据文件
│   ├── SSD1306.c  # OLED显示驱动
│   ├── SLE_Client.c  # SLE客户端
│   ├── NBIOT.c  # NBIoT通信
│   ├── SSD1306_Data.h  # SSD1306显示数据的头文件
│   ├── SSD1306.h  # SSD1306显示驱动功能的头文件
│   ├── SLE_Client.h  # SLE客户端功能的头文件
│   ├── NBIOT.h  # NBIoT通信功能的头文件
```