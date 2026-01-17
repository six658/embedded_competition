# 2023 Embedded Chip and Design Contest - Hisilicon Track by Team Thunder Rat

![Python3.7](https://img.shields.io/badge/Python-3.7+-blue.svg) 
![maven](https://img.shields.io/badge/Django-3.7+-yellow.svg) 
![maven](https://img.shields.io/badge/C/C++-gray.svg) 
![maven](https://img.shields.io/badge/Yolo-v5-green.svg) 
![maven](https://img.shields.io/badge/PlateNet-gray.svg) 
![maven](https://img.shields.io/badge/Hi3516-DV300-yellow.svg) 
![maven](https://img.shields.io/badge/Hi3861-gray.svg) 

[中文](README.md) | English

## Project Architecture

This project consists of three layers: Edge devices, Cloud server, and Front-end interaction system.
- The edge device adopts Hi3516 as the AI Camera mainboard and Hi3861 as the gimbal control board.
- The cloud server is mainly based on the Django framework, responsible for web backend management, RTSP real-time stream processing, and database operations.
- The front-end interaction system handles gimbal control, information visualization, and parking lot management.

![Product Architecture v1.0 by xiaonancheng](./img/系统框架-test.png)

## Functionality Overview

### Edge Device
- Using Hi3516 to achieve the following functions:
1. Real-time streaming of the parking lot video to the cloud through the RTSP protocol.
2. Utilizing the HTTP protocol to fetch parking lot information and upload vehicle parking data.
3. Receiving control instructions through TCP protocol and forwarding control information to Hi3861 via serial port.
4. Employing YoloV5 for vehicle license plate detection and localization, PlateNet for license plate recognition, and 3D-ParkIOU for parking status detection.
- Using Hi3861 to accomplish the following functions:
1. Receiving control information from the AI mainboard through UART.
2. Precise control of the gimbal's posture using the gimbal control protocol.

![Edge Device Architecture v1.0 by xiaonancheng](./img/边缘设备-test.png)

### Front-end Web System
1. The data visualization system provides visualizations for parking space detection, parking information, and revenue information.
2. The device control system handles parking space configuration, device control, and parking lot information settings.

![Front-end Web System Architecture v1.0 by xiaonancheng](./img/Web系统框架图-test.png)

## Directory Structure

- Hi3516DV300 Source Code  
  └── ai_sample: AI Camera-related code

- Hi3861 Source Code  
  └── demo: Gimbal control code   

## Contributors

[@kevin](https://gitee.com/zjl0609): `AI algorithm development` `Hi3516 development`  
[@xiaonancheng Gitee](https://gitee.com/dragonlord) or [@xiaonancheng Github](https://gitee.com/dragonlord): `Web system development`  
[@申小毛](https://gitee.com/shen-xiaomao): `Hi3861 development` `TCP Server setup`

## Acknowledgments

### hisi_nnie

#### caffe
- [caffe install](https://blog.csdn.net/weixin_42981609/article/details/127133979)

#### onnx2caffe
- [onnx2caffe](https://github.com/MTLab/onnx2caffe)
- [op_adaptation](https://bbs.huaweicloud.com/blogs/266306?utm_source=infoq&utm_medium=bbs-ex&utm_campaign=other&utm_content=content)

#### nnie_node
- [op_adaptation](https://blog.csdn.net/tangshopping/article/details/110038605)

### car_plate_detect
- [yolov5](https://github.com/ultralytics/yolov5.git)
- [yolo_caffe_inference](https://github.com/Wulingtian/yolov5_caffe/blob/master/tools/caffe_yolov5s.cpp)
- [dataset](https://github.com/we0091234/Car_recognition#%E6%A3%80%E6%B5%8B%E8%AE%AD%E7%BB%83)

### plate_recognitions
- [PlateNet](https://github.com/we0091234/crnn_plate_recognition)
- [dataset](https://github.com/we0091234/crnn_plate_recognition#%E6%95%B0%E6%8D%AE)