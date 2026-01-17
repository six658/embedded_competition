# **15602_Computer Vision-based Intelligent Weed Removal Robot**

## 作品简介

基于机器视觉的智能除草机器人，利用YOLOv5实现对杂菜与秧苗的识别。第二清理株间杂草，利用Taurus模块识别出的秧苗位置，通过Hi3861V100控制后方机械结构（四自由度），实现株间除草且不伤害秧苗，在达到除草目的的同时避免了传统化学除草方式所带来的负面作用。、

当Taurus的摄像头捕捉到杂草时，Taurus会把推理的结果发送给Pegasus端，Pegasus收到杂草的检测框后通过分析矩形框底部到画面底部的距离，控制STM32和机械臂来停车与除草。

## 代码介绍

- code/STM32/目录下为拓展版上电机控制 1.STM32与HI3861之间通过I2C连接的接收、发送、应答等代码 2.接收杂草位置信息（x,y,z）并驱动电机行驶方向 3. BSP总调用文件

![image-20230720110459771.png](https://img1.imgtp.com/2023/07/20/Rqxmz7wW.png)

- code/pegasus/目录下1.sg部分为除草模块位置的算法和控制运动部2.histreaming和stm32是两个通信模块\3. move是对小车移动控制的算法

![image-20230720110728860.png](https://img1.imgtp.com/2023/07/20/UcyT4onY.png)



- code/taurus目录下1.yolov5_crop_detect实现了谷物和杂草的检测识别，并将推理的结果通过串口发送给Pegasus端

![image-20230720110859611.png](https://img1.imgtp.com/2023/07/20/FArvF33z.png)

