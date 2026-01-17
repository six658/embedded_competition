# UAV_detect

#### 介绍
UAV_detect主要是海思嵌入式大赛相关代码， 无人机检测主要采用YOLOV5，代码主要包括三部分，一部分是VI--VPSS--VO初始化,RTSP推流以及VENC视频保存。一部分是模型的加载，视频数据读入，NNIE推导。最后一部分是对候选框进行NMS抑制，增加图像去雾功能、在原图上标出目标物体以及发送位置信息。

#### 软件架构
软件架构说明


#### 安装教程

1.  xxxx
2.  xxxx
3.  xxxx

#### 使用说明

1.  sample_media.c主要包括海思VI、VPSS、VO、VENC的初始化，加载YOLOV5模型。
2.  UAV_detect.c主要包括对每视频数据的读取，图片尺寸缩放，送入YOLOV5识别网络，增加图像去雾功能、在原图上标出目标物体以及发送位置信息。
3.  ai_infer_process.c主要包括YOLOV5处理数据，NMS。

#### 参与贡献

1.  Fork 本仓库
2.  新建 Feat_xxx 分支
3.  提交代码
4.  新建 Pull Request


#### 特技

1.  使用 Readme\_XXX.md 来支持不同的语言，例如 Readme\_en.md, Readme\_zh.md
2.  Gitee 官方博客 [blog.gitee.com](https://blog.gitee.com)
3.  你可以 [https://gitee.com/explore](https://gitee.com/explore) 这个地址来了解 Gitee 上的优秀开源项目
4.  [GVP](https://gitee.com/gvp) 全称是 Gitee 最有价值开源项目，是综合评定出的优秀开源项目
5.  Gitee 官方提供的使用手册 [https://gitee.com/help](https://gitee.com/help)
6.  Gitee 封面人物是一档用来展示 Gitee 会员风采的栏目 [https://gitee.com/gitee-stars/](https://gitee.com/gitee-stars/)
