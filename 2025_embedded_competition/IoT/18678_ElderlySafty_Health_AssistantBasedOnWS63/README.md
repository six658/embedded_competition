# 作品简介

- 本作品为基于WS63的老年人安全健康助理
- 使用WS63实现该设备核心功能包括实时检测房间内可燃气体浓度、温度与湿度变化，通过高精度传感器确保数据精准无误。当参数数据超出预定可接受范围蜂鸣器便会响起提示音以警示人们。同时家人或监护人可以通过小程序远程实时监控各项数据。一旦监测指标出现异常，小程序也会发出提示标志，确保相关人员能及时知晓情况。其操作简单，界面友好，易于安装和使用，能够为家庭安全提供全方位的保障。
- 离线状态下，微信小程序通过蓝牙连接获取数据；设备联网在线状态下，微信小程序通过收集云服务器设备属性获取数据。

# 运行逻辑

- 当温湿度传感器和可燃气体浓度传感器更新数据时，oled屏幕会同步更新数据。通过蓝牙uuid传输办法从服务端将数据广播给已连接的蓝牙设备；通过mqtt协议向华为云服务器iot上传数据与设备状态。
- 同时搭建微信小程序通过两种方式获取数据，并提供报警服务。

# 代码介绍

代码部分分为两部分：hispark代码、Wechat_miniprogramme代码

# hispark代码

hispark代码分为两部分：bt和peripheral

- bt目录下的ble_gatt_server代码配置了ws63的相关蓝牙参数，定义了蓝牙uuid传输函数
![alt text](images/ble.png)
    `ble_gatt_server.c`
    `ble_server_adv.c`

- peripheral目录下的beep代码定义了蜂鸣器pwm通道配置和初始化设置
![alt text](images/beep.png)
    `pwm_example.c`

- peripheral目录下的prj_client代码实现了主要功能
- 其中SensorAndShow包含了传感器驱动；oled驱动；oled字符库；报警判断函数
![alt text](images/sensor_and_show.png)
    `aht20.c`
    `aht20_test.c`
    `ssd1306.c`
    `ssd1306_fonts.c`

- 剩余的Prj_Client代码则是包装了SensorAndShow中的任务线程，用于循环刷新数据和蓝牙离线传输
![alt text](images/Prj_Client.png)
    `Prj_Client.c`
    `Prj_ctrl.c`

- peripheral目录下的mqtt文件夹内提供了wifi连接方法与json格式转化函数和mqtt连接函数
![alt text](images/mqtt.png)
    `wifi_connect.c`
    `cjson_demo.c`
    `mqtt_demo.c`

# weWechat_miniprogramme代码
该目录代码实现了微信小程序通过华为IAM账户以及API接入对用户华为云服务器下设备属性影子的抓取
![alt text](images/wechat.png)