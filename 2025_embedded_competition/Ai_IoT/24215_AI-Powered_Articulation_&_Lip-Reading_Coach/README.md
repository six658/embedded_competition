# 作品简介

- 本作品是一个完全本地的不依赖互联网的国际化聋人发音唇语矫正系统，Hi3516DV300实现人脸的识别与人脸图片的裁剪与发送，音频的录制和发送，PC端控制整个过程，实现系统检测，控制板端进行图片的发送、视频生成，语音录制及发送，对视频、音频做处理，恢复聋人的正常发音（聋人大部分并不哑，并且听觉丧失程度也不同，经过训练的聋人可以达到唇形正确但是发音模糊，使得与无手语基础的听人交流困难，本系统恢复了聋人的正常发音，便利聋人听人之间的交流，并且对嘈杂的环境具有鲁棒性），由于聋人学习说话本身就困难，本系统还实现了唇形视频回看和生成音频重复播放功能，帮助聋人学习发声矫正发音。


# 代码介绍

代码部分分为PC端代码和Taurus两部分

### PC端代码

- PC端代码目录下是本作品PC端主要代码，用于系统控制和语音降噪、唇语识别和音色模仿的核心逻辑的实现，本地部署并使用了GitHub开源模型`mockvox`（（https://github.com/mockvox/mockvox）用于音色模仿，是`GPT-SoVITS`的命令行版本（https://github.com/RVC-Boss/GPT-SoVITS））、`Chaplin`（（https://github.com/amanvirparhar/chaplin）用于英文句子级唇语识别，a part of the [Auto-AVSR](https://github.com/mpc001/auto_avsr) project）、`voicefixer`（（https://github.com/haoheliu/voicefixer）用于音频修复，Liu, H., Kong, Q., Tian, Q., Zhao, Y., Wang, D., Huang, C., & Wang, Y. (2021). **VoiceFixer: Toward General Speech Restoration With Neural Vocoder**. *arXiv preprint arXiv:2109.13731*.）

  1.`resource`文件夹用于存放系统使用的图片、视频、音频等

  2.`app_controller.py`用于绘制和控制整个系统界面

  3.`data_receive_audio.py`用于接收PC端音频

  4.`lip_detect.py`用于启动唇语识别

  5.`main.py`程序入口

  6.`main_sound.py`控制音频传输的入口

  7.`program_runner.py`系统主要功能文件

  8.`program_runner_test.py`系统测试文件

  9.`send_to_HiTool.py`与HiTool交互文件

  10.`shape_predictor_68_face_landmarks.dat`人脸关键点的模型

  11.`test.py`用于控制三种模型的处理流程，实现自动化控制

  12.`text_display.py`系统仿真命令行部分

  13.`video.py`将板子传来的图片合成视频

  14.`video_player.py`播放视频回看唇形

  结构如下所示：

  ![image-20250701232059135](README.assets/image-20250701232059135.png)

### Taurus

- Taurus目录下面是本作品Hi3516DV300端的主要代码，其中`face_detect`文件夹中的代码实现了人脸的识别与人脸图片的裁剪、发送逻辑，`smp`文件夹中的代码实现了图像、语音录制的双线程运行，具体代码结构如下图所示：

![image-20250701235933644](README.assets/image-20250701235933644.png)
