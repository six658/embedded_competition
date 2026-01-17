# Star Pupil Guardian - a children's intelligent positioning and safety early warning system based on Starlight technology

## 作品简介

- **“星瞳守护”(Star Pupil Guardian)** 是一个专为儿童与宠物设计的家庭安全定位与防护系统。它旨在解决传统防丢产品精度低、功能单一、被动响应的痛点，通过主动干预机制，将安全防护从事后响应转变为事前预防，有效降低家庭意外伤害风险。

- 系统以低功耗的华为海思 WS63 芯片为核心，利用**星闪 (NearLink)**技术实现高精度室内定位。可穿戴信标（儿童端）发出信号，由家中多个固定接收器采集RSSI（信号强度）数据并上传至华为云。云端部署的**机器学习模型**实时分析位置数据，精准判断目标是否进入用户通过微信小程序设定的危险区域（如厨房、阳台）。

- 当系统判定儿童或宠物进入危险区域时，会立即触发多端报警机制：可穿戴设备上的蜂鸣器会发出声光警报，同时微信小程序也会向家长推送预警信息。这种端云协同的设计，在确保高精度和实时性的同时，也兼顾了设备的低功耗运行，为家庭安全提供了一套创新、可靠的解决方案。

## 代码介绍

- ModelArts_MLP Prediction/model 目录下是本作品云端机器学习的相关代码。代码包含了模型的训练代码mlpTrain.ipynb，部署至云端需要的推理服务函数重写代码customize_service.py，云端部署需要的配置文件config.json，以及其他文件。这些代码实现了一个简单的5层MLP多层感知机神经网络的构建，数据清洗，训练与验证。如有复现需要，可以参考模型训练代码构建对应的数据集。在ModelArts平台上复现该云端在线预测服务时，该model文件夹可直接通过华为云obs服务上传至平台。代码结构如下：
![alt text](images/image.png)
- WeChat mini-program section 目录下是本作品微信小程序的相关代码，包含了页面逻辑 (pages)、全局配置 (app.)、公共资源 (images, utils) 和项目工具配置 (project., .git 等)。小程序可以从华为云物联网平台上获取设备影子信息，构造一定格式的json请求消息，通过token鉴权方式调用云端预测服务的API，接受预测结果后通过物联网平台对设备下发对应命令。代码结构如下：
![alt text](images/image-1.png)
- WS63_Children wear parts 目录下是儿童穿戴端(ws63)的相关代码。其中Signal Broadcast Section文件夹内代码实现了基于星闪协议的信号广播，Issuing Instructions section文件夹内代码实现了基于MQTT协议的下发指令接收功能。穿戴段除ws63本体还携带声光提醒装置，可以在设备接到危险区域对应的下发指令后进行报警，达到守护儿童/宠物等的目的。代码结构如下：
![alt text](images/image-2.png)
![alt text](images/image-3.png)
- WS63_Signal reception section 目录下是信号接收端(ws63)的相关代码。代码实现了接受儿童穿戴端信标信号，发送信号强度RSSI值至云端的功能。代码结构如下：
![alt text](images/image-4.png)