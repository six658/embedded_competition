作品简介：

1\.本作品通过电脑端和主板间的双端互通实现对小车运动的实时控制和小车对环境的实时监测；

2\.通过TCP通信，电脑像小车发送运动指令，小车向电脑发送环境变量等多种数据；

代码介绍

1.application是基于ws63开发的小车运作代码，将其覆盖海思官方的fbb\_ws63\_master中的application即可使用；

2.application/samples/peripheral中的my\_tcp,movie,environment,autoa,blinky模块分别实现了与电脑端的双端互通，小车运行逻辑，获取环境数据，显示LED屏的功能

3.Windows\_app是在windows平台下开发的与本项目中小车双端互通的电脑端代码，在于小车进行TCP连接后即可正常使用本项目所有功能

