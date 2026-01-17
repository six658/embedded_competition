# 双端云AIOT主控部分

#### 样例介绍

本项目除了实现传统的上位机通过本地MQTT控制开关灯、转风扇及查看温湿度、光照度等基本功能之外，最大的创新点是借助WS63的 SLE/BLE/WiFi 多端互联能力，结合端云MQTT+端云AI+AIOT的方式，进行家居控制和护理。
（1）当端侧AI模型诊断出相关心肺音疾病之后，ws63主控会询问主人身体状况，并且根据室内外的温湿度、光照度等情况让云测AI通过华为云iotDA调整家中灯光系统、空调系统和通风系统。
（2）借助SLE三星闪定位，找到可以控制家居的星闪遥控器。
 (3) 可通过BLE进行WIFI换网
（4）可通过相关软件远程监护家中主人的身体状况和室内环境.为家居医疗护理、远程医疗监护贡献一份力量。

#### 样例目录

share/
├── main/                          # WS63主控运行程序
│   ├── device/                    # 外设控制文件夹
│   ├── wifi/                      # WiFi连接模块
│   ├── main.c                     # 主程序入口
│   └── CMakeLists.txt             # CMake构建文件
├── sle_server/                    # 另一块WS63开发板运行程序
│   ├── device/                    # 外设控制文件夹
│   ├── sle_server.c               # 服务器主程序
│   └── CMakeLists.txt             # CMake构建文件
└── sle_client/                    # 华清远见WS63遥控器运行程序
    ├── device/                    # 外设控制文件夹
    ├── sle_client.c               # 客户端主程序
    ├── sle_client.h               # 客户端头文件
    └── CMakeLists.txt             # CMake构建文件



#### 准备环境

1. 将share文件夹放在D:\fbb_ws63\src\application\samples路径下

2. (1)在D:\fbb_ws63\src\application\samples\Kconfig添加以下代码

    config ENABLE_SHARE_SAMPLE
    bool
    prompt "Enable the Sample of SHARE."
    default n
    depends on SAMPLE_ENABLE
    help
        This option means enable the sample of SHARE.   

    if ENABLE_SHARE_SAMPLE
    osource "application/samples/share/Kconfig"
    endif

   (2)在D:\fbb_ws63\src\application\samples\CMakeLists.txt添加以下代码
   
    if(DEFINED CONFIG_ENABLE_SHARE_SAMPLE)
    add_subdirectory_if_exist(share)
    endif()


#### 代码修改
main文件夹
    (1)修改WIFI名称和密码
    main.c里面找到"/* 外设初始化 */",再找到"wifi_connect("lhj","20242023")",将wifi名称和密码修改成你的wifi

    (2)修改TCP所连服务器IP
    main.c里面找到"/* TCP 通信函数 */",再找到“char *tcp_server_ip = "192.168.43.42" ”，修改为APP设备所连接的wifi IP
    
    (3)MQTT所连接服务器地址
    D:\fbb_ws63\src\application\samples\share\main\devices\mqtt_user.h里面找到MQTT_SERVER_1_URL，修改里面的内容。可根据两种方式修改。第一种按照代码有关本地MQTT的内容，自行搭建HomeAssistant有关MQTT的服务器，然后填自己的URL（HomeAssistant为家居自动化开源平台，网上一大堆教程）。第二种联系我们，我们通过内网穿透将已经搭建好的服务器内网IP变成公网IP，你直接用我们的服务器进行操作。若主要重复的功能不是这项，可选择忽略，只不过WS63初始化需要等待久一点。


​    

#### 样例运行
准备2块华清远见WS63开发板，一块做主控，运行main.c，一块做三星闪定位服务器之一，运行sle_server.c。准备一块华清远见WS63星闪遥控器,运行sle_client.c

1. 运行main.c
    1. 点击"系统配置"按钮，选择"Application-Enable Sample->Enable the Sample of SHARE->SUPPORT MAIN Sample"

    2. 重编译样例源码。

    3. 连接好WS63主控，烧录进开发板

2. 运行sle_server.c
    1. 点击"系统配置"按钮，选择"Application-Enable Sample->Enable the Sample of SHARE->SUPPORT SLE_SERVER Sample"

    2. 重编译样例源码。

    3. 连接好另一块WS63开发板，烧录进开发板

2. 运行sle_client.c
    1. 点击"系统配置"按钮，选择"Application-Enable Sample->Enable the Sample of SHARE->SUPPORT SLE_CLIENT Sample"

    2. 重编译样例源码。

    3. 连接好华清远见WS63星闪遥控器，烧录进开发板


#### 相关操作

1. 以上所有步骤若顺利进行，则先会再WS63的ssd1306屏幕上显示“initialition”，此时WS63正在初始化各外设、连接WIFI以及连接QTT服务器，若HomeAssistant服务器连接成功，则可以较快地在ssd1306屏幕上看见温湿度、光照度等信息；若HomeAssistant服务器未连接成功，大约要等1-2分钟才能看见ssd1306屏幕上的温湿度、光照度等信息。

2. 按照香橙派昇腾AIpro的readme.md进行配置之后，打开香橙派至运行。

3. 按照QT_app的readme获取软件，也可联系我们获得最新版本的软件APP。安装好APP后，打开APP，即可看见华清远见WS63主控板的ssd1306屏幕上有所闪动，并且最终显示“TCP CONNECT”字样。

4. 打开软件，会有“蓝牙换网”，“AI家居”，“远程监护”三个按钮。
    蓝牙换网按钮：蓝牙换网功能。操作步骤“发现蓝牙设备—>选中‘lhj_zks_ncq_ble’—>连接蓝牙—>输入WIFI名称和密码—>发送—>观察WS63的ssd1306查看状态” ， 开发板ssd1306会显示开发板换网的情况。而香橙派换网是在ws63换好网之后5-6s进行，换好后，华清远见ws63主控会亮1s的绿色灯。若等待两分钟后一直不亮，则需要重新打开软件重复以上操作。

    AI家居按钮：双端云AIOT功能。点击“心肺听诊”，用户可选择相应心肺	音频发送至香橙派AIpro，等待一段时间会在界面显示诊断结果和相关药方等信息；点击“家居护理”，系统会询问用户相关问题(用户只需回答‘对的’	和‘不是’)，然后界面会显示AI深度思考的过程、控制家居的信息以及鼓	励用户的话语，最后对系统进行控制；点击“家居控制”，会跳转至一个web网站，在网站里面可以看到家居温湿度、光照度等信息以及点击家具模型相应位置相应设备即可对设备进行控制；点击“心电图”，会展示对刚刚的音频文件所画的心电图。

    远程监护按钮：里面在远离家居的地方显示出家里主人的身体状况、家居环境。


#### 其他事项

由于该项目内容均由三名本科生开发，水平有限，不能保证您重复得非常顺利。若重复过程有所阻塞，可联系我们。