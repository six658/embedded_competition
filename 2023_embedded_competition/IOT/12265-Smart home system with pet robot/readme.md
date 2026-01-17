# 作品简介

- 本作品是基于芯片为hi3861v100的bearpi实现的手机端与桌面宠物机器人交互控制的陪伴式与便捷式智能家居系统

- 建立手机、桌面宠物机器人、家居设备通信网络，打造可通过手机端以及宠物机器人语音控制的具有灯光控制、风扇降温、门锁控制、空气加湿、入侵检测、温湿度检测等功能的智能家居系统，同时可通过手机或者语音对桌面机器人运动情况进行控制，使该作品集陪伴与便捷为一体。

# 代码介绍

- bearpi-home下的是家居端的主要代码，实现了蓝牙与桌面机器人进行信息传输的功能，并且通过接收桌面宠物机器人信息对门锁、加湿器、人体检测、风扇、灯光等各个家居模块进行控制。其中主函数在blue.c中。

![image-20230719144032724](https://gitee.com/t-eamo/2023_hisilicon_embedded_competition/blob/master/IOT/12265-Smart%20home%20system%20with%20pet%20robot/picture/image-20230719144032724.png)



- bearpi-udp目录下的是桌面宠物机器人的主要代码，实现了与手机udp通信进行信息传输、与家居端蓝牙通信及与语音模块的串口通信，通过接收手机信息实现对家居端和宠物机器人本身的控制，也可接收语音模块的信息对家居端和宠物机器人本身驱动电机的控制，是联系手机端和家居端的中介。其中demo.c是主函数。

![image-20230719144531609](https://gitee.com/t-eamo/2023_hisilicon_embedded_competition/blob/master/IOT/12265-Smart%20home%20system%20with%20pet%20robot/picture/image-20230719144531609.png)

