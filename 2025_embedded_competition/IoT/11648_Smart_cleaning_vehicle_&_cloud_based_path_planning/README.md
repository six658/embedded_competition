##作品简介
-本项目支持用户通过云自定义清洁范围与路径，同时支持智能自动避障清洁，用户可通过云一键切换扫地，拖地清洁模式，实现与清洁小车的实时数据交互，用户可通过云实时查看清洁进度等信息。
##代码介绍
—app\目录下是配置文件和代码文件夹oc.demo
![alt text](pic/image.png)
-app\oc.demo\目录下是源代码，实现连接手机热点，连接华为云，接受云端指令来自定义清洁路径，开启智能自动避障清洁，切换扫地，拖地，上传清洁进度和当前状态等功能。
依赖于官方sample中的oc_demo，并对其作出修改，共计修改两个文件代码，开发者在获取到代码之后，需要更换oc_demo中的：

1. **app_demo_iot.c** 核心代码。

2. **iot_config.h** 主要修改WIFI账号密码，及华为云鉴权。开发者在获取到代码后，需修改此文件下的WIFI账号密码和鉴权为自己的之后方可使用。
3. **BUILD.gn**工程配置
需要添加十个文件代码
**gyro.c**
**gyro.h**
**hcsr04.c**
**hcsr04.h**
**motor_control.c**
**motor_control.h**
**oled_ssd1306.c**
**oled_ssd1306.h**
**sg92r_control.c**
**sg92r_control.h**
**ssd1306_fonts.c**
**ssd1306_fonts.h**
![alt text](pic/image2.png)