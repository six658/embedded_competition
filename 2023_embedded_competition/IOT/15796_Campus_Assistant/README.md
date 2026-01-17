# 作品简介

* 本作品主要是以hi3861v100作为主控板，控制搭载在stm32上的墨水屏上的显示，墨水屏显示的内容包括：时间、温湿度、光照强度、课程表、调整课表时间
* 当搭载在hi3861上的按钮按下时，输出信号实现墨水屏显示功能的切换，包括选课、刷新、换课等
* 同时，手机、电脑与hi3861可以通过UDP协议建立网络互连，手机、电脑通过发送请求可随时查看hi3861读取到的温湿度与光照强度，也可以发送特定指令控制墨水屏刷新，实现远程控制

# 代码介绍

* A2_kernel_timer目录下面是软件定时器代码，实现了每隔1s修改一次发送数据位，使串口发送数据，具体代码结构如下图所示：![image-20230720060540685](C:\Users\DELL\AppData\Roaming\Typora\typora-user-images\image-20230720060540685.png)

* anjian目录下面是16键键盘控制代码，通过识别电平的方式改变发送数据位，使串口发送用于控制墨水屏界面的数据，具体代码结构如下图所示：![image-20230720060845873](C:\Users\DELL\AppData\Roaming\Typora\typora-user-images\image-20230720060845873.png)

* bh1750目录下是光照传感器信息采集代码，它可以时刻读取并更新光照的数值，具体代码结构如下图所示：![image-20230720060947487](C:\Users\DELL\AppData\Roaming\Typora\typora-user-images\image-20230720060947487.png)

* D4_iot_udp_server目录下基于UDP协议联网的代码，它可以让hi3861、手机、电脑建立起网络通讯，实现发送数据与接收指令，具体代码结构如下图所示：

![image-20230720061152455](C:\Users\DELL\AppData\Roaming\Typora\typora-user-images\image-20230720061152455.png)

* dht11目录下是温湿度传感器信息采集代码，它可以时刻读取并更新温湿度的数值，具体代码结构如下图所示：![image-20230720061246340](C:\Users\DELL\AppData\Roaming\Typora\typora-user-images\image-20230720061246340.png)

* uart_demo目录下是使能uart1发送串口数据的代码，它可以通过串口向stm32发送命令，并让stm32接收，以实现对墨水屏的控制，具体代码结构如下图所示：![image-20230720061413104](C:\Users\DELL\AppData\Roaming\Typora\typora-user-images\image-20230720061413104.png)

* iot_gpio.h：很多核心代码所需要用到的依赖库
* main.c:stm32的main函数，主要实现了中断调用、墨水屏显示模式确定等
* Hardware:墨水屏显示函数库，其中定义了墨水屏主要调用所需的函数，具体代码结构如下图所示：![image-20230720062017100](C:\Users\DELL\AppData\Roaming\Typora\typora-user-images\image-20230720062017100.png)