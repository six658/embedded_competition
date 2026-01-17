# 星宇:基于WS63的智能家居系统设计

## 作品介绍

本产品通过星闪技术将两块WS63开发板连接，一块作为服务端用于提供数据以及调控各模块，一块作为客户端用于观察所有数据以及发送命令，同时客户端充当网关作用，通过mqtt协议与WiFi连接，软件后端通过华为云提供的接口与设备连接，从而实现远程无线操控。智能家居分有四种模式，每种模式都有自己的逻辑实现自动控制，同时客户端和软件可随时查看当前状态以及发送命令调控。



## 代码介绍

1.\\2025\_hisilicon\_embedded\_competition\\IOT\\14805NearLink\_Smart\_Home\\code\\SLE\_CLIENT目录下为客户端代码

 	--bsp\_ft6336.c 、bsp\_ili9341\_4line.c、hal\_bsp\_bmps.c、font.c文件中代码用于LCD触控屏的初始化以及显示；

 	--bsp\_init.c、hal\_bsp\_ap3216.c、hal\_bsp\_sht20.c文件中代码用于各GPIO口以及传感器的初始化；

 	--hal\_bsp\_nfc\_to\_wifi.c、hal\_bsp\_nfc.c、mqtt.c、wifi\_connect.c文件中代码用于WiFi初始化、连接以及mqtt连接；

 	--sle\_client.c文件中代码用于星闪客户端初始化。

2.\\2025\_hisilicon\_embedded\_competition\\IOT\\14805NearLink\_Smart\_Home\\code\\SLE\_SERVER目录下为客户端代码;

 	--bsp\_init.c、hal\_bsp\_ap3216.c、hal\_bsp\_sht20.c、hal\_bsp\_AGS10.c文件中代码用于各GPIO口以及传感器的初始化；

 	--fingerprint\_lock.c文件中代码用于指纹锁相关逻辑；

 	--hal\_bsp\_nfc\_to\_wifi.c、hal\_bsp\_nfc.c、mqtt.c、wifi\_connect.c文件中代码用于WiFi初始化、连接以及mqtt连接；

 	--sle\_server.c、sle\_server\_adv.c文件中代码用于星闪服务端初始化;

3.\\2025\_hisilicon\_embedded\_competition\\IOT\\14805NearLink\_Smart\_Home\\code\\software\\xingyu\_front\_end目录下为前端代码;

 	--\\unpakage\\App.vue为全局vue文件

 	--\\pages\\index\\index.html为主界面文件

 	--\\pages\\fireStatus\\index.html为火源传感器测试界面文件

4.\\2025\_hisilicon\_embedded\_competition\\IOT\\14805NearLink\_Smart\_Home\\code\\software\\xingyu\_behind\_end目录下为后端代码;

 	--\\.venv\\API.py为API撰写文件，此处创建了许多供前端调用的接口，同时也有MQTT的配置项;

 	--\\.venv\\client\_conf.py为配置文件，用于配置MQTT相关参数;

 	--\\.venv\\mqtt\_client.py为MQTTpython文件，用于连接MQTT;

