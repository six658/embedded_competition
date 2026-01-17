## 作品简介

- 本作品主要通过Taurus进行无人机检测和追踪，并使用Pegasus构建智能监控与预警系统，构建集实时检测、智能预警、策略生成于一体的低空域安全管理解决方案。
- 目前，已经实现YOLOv5无人机与鸟类分类检测和结合KCF的无人机追踪功能

#### 任务列表

- [x] YOLOv5无人机—鸟类分类检测
- [x] YOLOv5-KCF无人机目标追踪
- [ ] Taurus-Pegasus通信，传输检测和追踪信息，Pegasus进行预警和监控
- [ ] 上位机处理数据，进行AI分析，给出AI大模型决策
- [ ] 实现APP和云台，便于交互

#### 代码介绍

`Taurus/svp`目录下主要放置YOLOv5和KCF的无人机追踪代码，主程序在`/Taurus/svp/ive/sample/sample_ive_kcf.c`中。加入了支持YOLOv5网络的相关代码，并在相关目录下移植了相关代码进行编译，位于`sdk_linux/sample/build/ive.mk`也一并放于目录下参考

![image1](Pic/image1.png)

`Taurus/ai_sample`目录下主要放置YOLOv5的分类检测代码，主程序在`Taurus/ai_sample/smp/sample_media_ai.c`中，使用的主要是`yolov2_hand_detect.c`和`hand_classify.c`进行无人机和鸟类的相关分类和检测。

![image2](Pic/image2.png)