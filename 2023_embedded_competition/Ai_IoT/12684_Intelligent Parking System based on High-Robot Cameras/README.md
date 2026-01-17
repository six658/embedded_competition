# 2023年嵌入式芯片与设计大赛海思赛道雷电鼠大队参赛作品

![Python3.7](https://img.shields.io/badge/Python-3.7+-blue.svg) 
![maven](https://img.shields.io/badge/Django-3.7+-yellow.svg) 
![maven](https://img.shields.io/badge/C/C++-gray.svg) 
![maven](https://img.shields.io/badge/Yolo-v5-green.svg) 
![maven](https://img.shields.io/badge/PlateNet-gray.svg) 
![maven](https://img.shields.io/badge/Hi3516-DV300-yellow.svg) 
![maven](https://img.shields.io/badge/Hi3861-gray.svg) 

中文|[English](README.en.md)

## 作品架构

本作品主要包括三层架构：边缘设备，云服务器，前端交互系统。
- 边缘设备端采用Hi3516作为AI Camera主板、Hi3861作为云台控制板
- 云服务器端主要基于Django框架完成Web后端管理，RTSP实时流处理以及数据库操作
- 前端交互系统完成云台控制、信息可视化、停车场信息管理等功能
  

![产品架构 v1.0 by xiaonancheng](./img/系统框架-test.png)

## 功能介绍

### 边缘设备端
- 使用Hi3516主要实现以下功能：
1. 通过RTSP协议将停车场视频实时推送到云端
2. 使用http协议获取停车场信息，以及上传车辆停车信息
3. 通过TCP协议完成控制指令接收，并通过串口将控制信息转发给Hi3816
4. 使用YoloV5完成车辆车牌检测定位，使用PlateNet完成车牌识别，使用3D-ParkIOU完成停车状态检测
- 使用Hi3861主要实现以下功能：
1. 通过UART接收AI主板的控制信息
2. 使用云台控制协议完成云台姿态精准控制

![边缘设备架构 v1.0 by xiaonancheng](./img/边缘设备-test.png)

### 前端Web系统
1. 数据可视化系统完成车位检测、停车信息可视化、收入信息可视化
2. 设备控制系统完成车位设置、设备控制、停车场信息设置
   

![Web系统架构 v1.0 by xiaonancheng](./img/Web系统框架图-test.png)


## 目录结构

- Hi3516DV300源码  
  └── ai_sample：AI Camera相关代码

- Hi3861源码  
  └── demo：云台控制代码   

## 贡献

[@kevin](https://gitee.com/zjl0609):`AI算法开发` `Hi3516开发`  
[@小南橙 Gitee](https://gitee.com/dragonlord) or [@xiaonancheng Github](https://gitee.com/dragonlord): `Web系统开发`  
[@申小毛](https://gitee.com/shen-xiaomao):`Hi3861开发` `TCPSever搭建`

## 致谢

### hisi_nnie

#### caffe
- [caffe 安装](https://blog.csdn.net/weixin_42981609/article/details/127133979)

#### onnx2caffe
- [onnx2caffe](https://github.com/MTLab/onnx2caffe)
- [op_adaptation](https://bbs.huaweicloud.com/blogs/266306?utm_source=infoq&utm_medium=bbs-ex&utm_campaign=other&utm_content=content)

#### nnie_node
- [op_adaptation](https://blog.csdn.net/tangshopping/article/details/110038605)

### car_plate_detect
- [yolov5](https://github.com/ultralytics/yolov5.git)
- [yolo_caffe_inference](https://github.com/Wulingtian/yolov5_caffe/blob/master/tools/caffe_yolov5s.cpp)
- [数据集](https://github.com/we0091234/Car_recognition#%E6%A3%80%E6%B5%8B%E8%AE%AD%E7%BB%83)

### plate_recognitions
- [PlateNet](https://github.com/we0091234/crnn_plate_recognition)
- [数据集](https://github.com/we0091234/crnn_plate_recognition#%E6%95%B0%E6%8D%AE)