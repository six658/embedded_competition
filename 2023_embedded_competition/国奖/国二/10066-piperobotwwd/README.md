## 灌溉管道视觉巡检卫士

* 鉴于黄河流域水流泥沙含量高且碱性较大，管道更容易产生沉积物，且国产化设备方面存在欠缺，增加了成本和技术依赖。为使管道机器人更适用于黄河流域灌溉管道的工作环境，本团队采用Taurus & Pegasus AI计算机视觉开发套件开发支持信创的国产化农机作业设备。本产品采用YOLOv2构建目标检测模型，使用自做图像数据集，可实现管道裂缝、沉淀、青苔、障碍物等数种缺陷类型的自动分类，同时可将缺陷位置等信息上传给小程序并记录本次缺陷。Pegasus在接收到泥沙等可清理信息后，就会启动螺旋清理装置。小程序通过腾讯云与设备连接，可采集GPS，当前速度和距离等信息，也可云端下达命令，控制设备的适应管径大小（280-400mm）和设备的移动等。

#### Pegasus部分代码

##### 目录结构
--app  
----include  
---- src  
--Wechat  
----TencentCloud

##### 文件介绍
###### include 目录
修改&添加的头文件
###### src 目录
*.c源文件
- app_demo_iot.c       （主函数，腾讯云MQTT，GPS, 陀螺仪，串口通信相关）
- robot_sg90.c         （小车控制，步进电机控制相关）
###### TencentCloud 目录
此目录包含腾讯云与小程序通信的核心代码。包含解码，编码，界面设计等。

#### Taurus部分代码
##### 目录结构
--ai_infer_process  
--audio  
--include  
--src  
--models  
----resnet18  
----yolov2

##### 文件介绍
###### ai_infer_process目录
- ai_infer_process.c        多目标识别相关
###### audio目录
- audio_test.c             音频播放相关
- x.acc                    相关音频
###### include目录
修改&添加的头文件
###### src目录
- hand_classify.c                  分类网（包含串口通信）
- yolov2_hand_detect.c             检测网（包含功能的初始化）
- sample_media_ai.c                整个流程，包含RTSP协议的应用
###### models目录
此目录下包含训练出的resnet18模型和yolov2模型，包含caffemode，prototxt及wk权重文件。
piperobotttt为可执行的文件

