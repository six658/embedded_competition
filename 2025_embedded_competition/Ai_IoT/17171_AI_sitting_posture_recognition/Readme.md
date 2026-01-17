 人体姿势健康识别系统

 项目概述

这是一个基于海思Hi3516DV300芯片的人体姿势健康识别系统，使用`posture_inst.wk`模型进行姿势检测，支持语音提示和屏幕显示功能。

 功能特性

 1. 姿势检测
- 使用YOLOv2模型进行人体姿势检测
- 支持两种结果：`good`（姿势良好）和`bad`（姿势不良）
- 实时检测和反馈

 2. 语音提示
- 检测到良好姿势时播放`good.wav`音频
- 检测到不良姿势时播放`bad.wav`音频
- 支持自定义音频文件

 3. 屏幕显示
- 在MIPI屏幕上显示检测结果
- 显示姿势状态和置信度
- 实时更新显示内容

 文件结构

```
├── BUILD.gn                            构建配置文件
├── sample_ai_posture.conf              姿势检测配置文件
├── smp/                                主程序文件
│   ├── sample_ai_main.cpp              主入口文件
│   ├── sample_media_ai.c               媒体处理实现
│   └── sample_media_ai.h               媒体处理头文件
├── scenario/posture_detect/            姿势检测模块
│   ├── posture_detect.c                姿势检测实现
│   └── posture_detect.h                姿势检测头文件
├── mpp_help/                           媒体处理帮助库
│   ├── include/
│   │   ├── ive_img.h
│   │   ├── vgs_img.h
│   │   └── osd_img.h                   OSD头文件
│   └── src/
│       ├── ive_img.c
│       ├── vgs_img.c
│       └── osd_img.c                   OSD实现文件
└── ai_infer_process/                   推理处理
    ├── ai_infer_process.c
    └── ai_infer_process.h
```

 编译和部署

 1. 编译项目
```bash
cd /home/openharmony/sdk_linux/sample/build
make ai_sample_clean && make ai_sample
```

 2. 部署文件
将以下文件部署到开发板：

可执行文件：
- `ohos_camera_ai_demo` → `/userdata/`

模型文件：
- `posture_inst.wk` → `/userdata/models/`

音频文件：
- `good.wav` → `/userdata/audio/`
- `bad.wav` → `/userdata/audio/`

配置文件：
- `sample_ai_posture.conf` → `/userdata/`

 3. 创建目录结构
```bash
mkdir -p /userdata/models
mkdir -p /userdata/audio
```

 4. 设置权限
```bash
chmod 777 /userdata/ohos_camera_ai_demo
chmod 644 /userdata/audio/*.wav
```

 使用方法

 1. 运行姿势检测
```bash
cd /userdata
./ohos_camera_ai_demo 3
```

 2. 功能说明
- 选项0：垃圾分类检测
- 选项1：手势识别
- 选项2：跌倒检测（未实现）
- 选项3：姿势检测（主内容）

 3. 检测结果
- 良好姿势：播放`good.wav`，屏幕显示"POSTURE: GOOD"
- 不良姿势：播放`bad.wav`，屏幕显示"POSTURE: BAD"
- 未知状态：不播放音频，不显示文字

 音频文件要求

 1. 文件格式
- 格式：WAV
- 采样率：16kHz
- 声道：单声道
- 位深：16bit

 2. 文件内容建议
- `good.wav`：播放"姿势良好"或"Good posture"
- `bad.wav`：播放"姿势不良"或"Bad posture"

 模型文件要求

 1. 模型格式
- 格式：`.wk`（海思NNIE格式）
- 兼容性：Hi3516DV300 NNIE

 2. 模型输出
- 类别0：良好姿势（good）
- 类别1：不良姿势（bad）
- 输出：检测框坐标、类别、置信度

 配置说明

 1. 配置文件示例
```ini
; 姿势检测配置文件

[audio_player]
support_audio = true ; 姿势检测语音播放

[ai_function]
support_ai = true ; 是否支持推理

[trash_classify_switch]
support_trash_classify = false ; 是否支持垃圾分类功能

[hand_classify_switch]
support_hand_classify = false ; 是否手势检测识别功能

[posture_detect_switch]
support_posture_detect = true ; 是否支持姿势检测功能
```

 2. 参数调整
- 置信度阈值：在`posture_detect.c`中修改`confidence > 0.5f`
- 音频文件路径：在`posture_detect.c`中修改音频文件路径
- 显示位置：在`osd_img.c`中修改显示坐标

 故障排除

 1. 编译错误
- 确保所有源文件路径正确
- 检查头文件包含是否正确
- 确认海思SDK环境配置正确

 2. 运行错误
- 检查模型文件是否存在
- 确认音频文件格式正确
- 验证文件权限设置

 3. 检测问题
- 调整置信度阈值
- 检查模型输出格式
- 确认摄像头工作正常

 扩展功能

 1. 添加新的检测类别
修改`posture_detect.c`中的类别判断逻辑：
```c
if (detect_results[best_index].cls == 0) {
    result->result = POSTURE_GOOD;
} else if (detect_results[best_index].cls == 1) {
    result->result = POSTURE_BAD;
} else if (detect_results[best_index].cls == 2) {
    result->result = POSTURE_NEW_CATEGORY;
}
```

 2. 自定义显示内容
修改`osd_img.c`中的显示函数：
```c
HI_S32 OsdShowCustomText(const char* text, HI_U32 x, HI_U32 y, HI_U32 color)
{
    return OsdShowText(text, x, y, color);
}
```

 3. 添加新的音频提示
在`posture_detect.c`中添加新的音频文件路径：
```c
static const char* g_new_audio_file = "/userdata/audio/new.wav";
```

 版本信息

- 版本：1.0.0
- 芯片平台：Hi3516DV300
- SDK版本：海思SDK
- 开发语言：C/C++
- 操作系统：OpenHarmony 