@[TOC](Smoke__Fire)

# 欢迎来到CV烟雾火灾项目



## code部分
本来应该的框架如此，
~/Code
│  BUILD.gn                    # 编译ohos ai_sample需要的gn文件
├─ai_infer_process             # AI前处理、推理、后处理相关接口
│  ├─ai_infer_process.c
│  └─ai_infer_process.h
├─dependency   # 火灾检测中的语音播报，被fire_detect.c调用实现功能
│  ├─audio_test.c
│  └─audio_test.h
├─ext_util			# 常用的基础接口、可移植操作系统接口posix等
│  ├─base_interface.c
│  ├─base_interface.h
│  ├─misc_util.c
│  ├─misc_util.h
│  ├─posix_help.c
│  └─posix_help.h
├─mpp_help        # 封装的媒体相关接口、在此处实现了osd屏幕显示
│  ├─include
│  │  ├─ive_img.h
│  │  └─vgs_img.h
│  │  └─osd_img.h
│  └─src
│    ├─ive_img.c
│    └─vgs_img.c
│    └─osd_img.c
├─scenario
│  ├─fire_detect            # 烟雾火灾检测sample
│  │   ├─fire_detect.c
│  │   ├─fire_detect.h
│  │   ├─yolov2_fire_detect.c
│  │   └─yolov2_fire_detect.h
└─smp					   # ai sample主入口及媒体处理文件
  ├─sample_ai_main.cpp
  ├─sample_media_ai.c
  └─sample_media_ai.h
  
但是只需要上传重要（修改的）代码，因此我只传了一部分（都是能正确ｒｕｎ的未改），详细可以见代码：
！！请注意，我在实现代码过程中，为了方便/不触及底层代码，在有关于hand的函数／文件你就认为是fire的就行，我也在旁边中文注释了。

## BUILD.gn

这个BUILD.gn是在比赛文件中~/sdk_linux下的，经过了细微的调整

## SD Card

顾名思义，是我使用SD卡进行了挂载，里面包含本次项目所需的一些模型、音频等文件
