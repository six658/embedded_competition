## 作品简介


本作品主要通过hi3861为主控来实现分布式物联网粮食仓储环境管理系统
本作品分为两个边缘端和一个终端，均使用hi3861为主控。边缘端可采集温湿度以及光照强度，在温湿度超过设定值开启风扇以及光照强度低于设定值开启补光灯同时将采集到的数据通过Socket通信传输给终端。终端可实时将数据显示在OLED屏上。


## 代码介绍


code/D3_iot_tcp_client/目录下面是本作品终端的主要代码，实现接收边缘端的数据并将数据显示在OLED屏上，具体代码结构如下图所示：
![Alt text](Figure1.png)

code/D4_iot_tcp_server/目录下面是本作品边缘端的主要代码，实现数据的采集和环境的调节以及将数据上传给终端，具体代码结构如下图所示：
![Alt text](Figure2.png)

# 说明：
code/D4_iot_tcp_server/tcp_server.c文件因为有两个边缘端，边缘端有固定的mac地址和端口，因此更换边缘端需修改tcp_server.c文件中的端口以及code/D4_iot_tcp_server/wifi/wifi_connect.c文件里的mac地址，需要修改部分如下图所示：
![Alt text](Figure3.png)
![Alt text](<Figure4 .png>)

code/D3_iot_tcp_client/tcp_server.c文件中的要连接的服务器IP和端口也需要修改，需要修改部分如下图所示：
![Alt text](Figure5.png)

