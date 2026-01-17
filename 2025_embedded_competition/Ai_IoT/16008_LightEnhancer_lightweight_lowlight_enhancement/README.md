## 作品简介
- 本作品在Taurus套件平台上实现了轻量级、实时的低光图像增强功能，并可通过Wi-Fi、网线直连等网络连接手段进行远程监控。
- 在程序启动后，你可以通过Taurus的两个按键来选择是在Taurus的MIPI屏幕上显示视频（按下K1）还是通过网络远程显示（按下K2）。按下按键后，就可以在选择的显示设备（MIPI屏或串流软件如VLC）上看到增强后的视频。
- 受限于实现方式和目标场景，你应该在低光照（夜间、密闭微光等）环境下使用本作品，在正常光照或强光环境下本作品将失效。
- 关于网络远程显示：程序目前固定使用默认局域网ip（在rtsp_ai.c文件里，全局变量SERVER_RTSP_IP），也就是用网线连接。如有Wi-Fi需要，请自行更改程序中硬编码的ip地址，并根据官方教程开启开发板的Wi-Fi。

## 代码介绍
- 此代码分为Taurus开发板代码（Taurus）和torch2caffe模型转换代码（Models）
- 把Taurus目录放到SDK的sample/taurus目录下，然后将Taurus目录里的enhance.mk放到sample/build目录下，接着在build目录下的Makefile文件中，找到TARGETS行，在其下加上一句：TARGETS += enhance，最后在build目录下执行 make enhance_clean && make enhance 即可完成此代码的编译，并可在sample/output下找到可执行文件 enhance
- Taurus开发板代码的主函数在main.c里，整个代码可分为以下几部分
    - media：摄像头及ISP、视频相关设备、显示屏的设置和初始化及“去初始化”（约等于资源释放）
    - nnie：NNIE硬件相关，包括前向传播参数设置、推理所需的内存申请等
    - model：模型相关，包括辅助内存的申请、推理结果的后处理等（不同类型的模型有不同的后处理方法，比如图像到图像的模型推理结果是32bit图，需要转化为8bit图像，而分类模型的结果则不需要）
    - task：任务相关，包括帧队列的管理（本作品采用的多帧融合降噪方法需要用到）等
    - rtsp：包括ringfifo、rtputils、rtsputils、rtspservice、rtsp_ai、venc_ai、sample_comm_venc这些文件。ringfifo是用于视频流传输的缓冲区，venc_ai包含视频编码的代码，sample_comm_venc里包含将编码视频流写入ringfifo的代码（HisiPutH264DataToBuffer函数）
    - switch：按键相关
    - image process：图像处理相关，包括ive_img和vgs_img两个文件，里面包含图像缩放、裁切等图像操作，以及图像帧创建和释放等代码
    - utils：其他代码，主要是一些信息打印的函数宏
- Models代码包括模型定义、损失函数、训练和测试、torch转caffe，以及已经练好的模型和转好的模型，将转好的.wk文件移动到开发板系统上与可执行文件 enhance 同级的目录下即可
    - 若你想自己把torch模型转换为caffe模型，需要注意：
        - 代码生成的prototxt是有问题的：首先，它没有正确处理多帧输入，要手动复制；其次，“add1”这一层没有生成“bottom”，要手动输入；最后，所有池化层都要把“ceil_mode: False”这一行删掉。建议保存我们提供的prototxt文件，以作对比
        - 量化时，在Dynamic Parameters一栏里，把所有blob的image_type置为YVU420SP，RGB_order置为BGR，norm_type置为data_scale，data_scale置为0.0039062（即1/256），image_list按需选择，但要保证：所有blob的image_list包含的图像，应该按顺序一一对应地具有相同的内容，只能有不同的噪声，因为这些blob是用来融合去噪的。对比下图：![alt text](image.png)

