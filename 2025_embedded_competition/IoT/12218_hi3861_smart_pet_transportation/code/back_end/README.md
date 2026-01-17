# 安心宠必达-后端代码文件夹

#### 介绍

后端程序基于 Spring Boot，支持用户注册、登录；摄像头注册、运动信息记录；连接mqtt服务器进行数据收发，以及对相关数据类的增查；通过rtsp流生成mjpeg流与hls备份等

#### 目录结构

```
demo
    │  .gitattributes
    │  .gitignore
    │  mvnw
    │  mvnw.cmd
    │  pom.xml
    │  
    ├─.mvn
    │  └─wrapper
    │          maven-wrapper.properties
    │          
    ├─src
    │  ├─main
    │  │  ├─java
    │  │  │  └─com
    │  │  │      └─axcbd
    │  │  │          └─demo
    │  │  │              │  DemoApplication.java
    │  │  │              │  
    │  │  │              ├─config
    │  │  │              │      GlobalCorsConfig.java
    │  │  │              │      WebConfig.java
    │  │  │              │      
    │  │  │              ├─controller
    │  │  │              │      AccelerationController.java
    │  │  │              │      CameraController.java
    │  │  │              │      CameraInformationController.java
    │  │  │              │      HlsVideoBackupController.java
    │  │  │              │      HumidityController.java
    │  │  │              │      MqttController.java
    │  │  │              │      TemperatureController.java
    │  │  │              │      UserController.java
    │  │  │              │      VideoBackupController.java
    │  │  │              │      VideoStreamController.java
    │  │  │              │      WaterLevelController.java
    │  │  │              │      
    │  │  │              ├─dto
    │  │  │              │  └─response
    │  │  │              │          ApiResponse.java
    │  │  │              │          
    │  │  │              ├─model
    │  │  │              │      Acceleration.java
    │  │  │              │      Camera.java
    │  │  │              │      CameraInformation.java
    │  │  │              │      Humidity.java
    │  │  │              │      Temperature.java
    │  │  │              │      User.java
    │  │  │              │      WaterLevel.java
    │  │  │              │      
    │  │  │              ├─mqtt
    │  │  │              │      MqttConfiguration.java
    │  │  │              │      MqttPushClient.java
    │  │  │              │      MqttSubClient.java
    │  │  │              │      PushCallback.java
    │  │  │              │      
    │  │  │              ├─repository
    │  │  │              │      AccelerationRepository.java
    │  │  │              │      CameraInformationRepository.java
    │  │  │              │      CameraRepository.java
    │  │  │              │      HumidityRepository.java
    │  │  │              │      TemperatureRepository.java
    │  │  │              │      UserRepository.java
    │  │  │              │      WaterLevelRepository.java
    │  │  │              │      
    │  │  │              ├─request
    │  │  │              │      CameraRequest.java
    │  │  │              │      
    │  │  │              └─service
    │  │  │                      AccelerationService.java
    │  │  │                      CameraInformationService.java
    │  │  │                      CameraService.java
    │  │  │                      HlsVideoBackupService.java
    │  │  │                      HumidityService.java
    │  │  │                      TemperatureService.java
    │  │  │                      UserService.java
    │  │  │                      VideoBackupService.java
    │  │  │                      WaterLevelService.java
    │  │  │                      
    │  │  └─resources
    │  │      │  application.properties
    │  │      │  
    │  │      └─scripts
    │  │              rtsp_move_rec_mjpeg_improve.py
    │  │              
    │                          
    ...
                            

```



#### 技术栈

Spring Boot:3.5.0<br>

数据库:MySQL<br>

依赖管理:Maven<br>

#### 环境依赖

Java:21或更高    
Maven:3.9.9     
MySQL:8.0.39   

#### 快速开始

##### 1.配置数据库

修改 src/main/resources/application.properties 文件中的数据库连接配置，例如：  
spring.datasource.url=jdbc:mysql://localhost:3306/your_database_name   
spring.datasource.username=your_username  
spring.datasource.password=your_password  

##### 2.配置mqtt服务器 

修改 src/main/resources/application.properties 文件中的mqtt连接配置，例如：   
ximo.mqtt.host=your_host   
ximo.mqtt.username=your_username   
ximo.mqtt.password=your_password   
ximo.mqtt.clientid=your_clientid   

##### 3.调用接口

接口文档请参考：https://apifox.com/apidoc/shared-cbc67436-583a-4a76-9ab0-d8051901c4ea