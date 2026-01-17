## 作品简介

* 本作品主要是通过网络和摄像头获取图像数据进行分析。
* 进行目标以及车道线检测
* 根据结果坐标信息进行后处理



## 代码介绍

* code/目录下面是本作品 Hi3516DV300端代码，实现了目标检测以及车道线检测，并将推理的结果通过串口发送结果，具体代码结构如下图所示：

```
---code
----ai_infer_process
----ext_util
----interconnection_server
----mpp_help
----senario
----smp
```

函数入口在smp中的sample_ai_main.cpp

共设有两个场景，分别为senario中的voc_detect和lane

lane包含目标检测和车道线识别

voc_detect仅包含目标检测