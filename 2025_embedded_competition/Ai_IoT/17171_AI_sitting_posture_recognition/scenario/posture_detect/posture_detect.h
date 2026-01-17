/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef POSTURE_DETECT_H
#define POSTURE_DETECT_H

#include "sample_comm.h"
#include "ai_infer_process.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 姿势检测结果 */
typedef enum {
    POSTURE_GOOD = 0,  // 姿势良好
    POSTURE_BAD = 1,   // 姿势不良
    POSTURE_UNKNOWN = 2 // 未知状态
} PostureResult;

/* 姿势检测信息 */
typedef struct PostureDetectInfo {
    PostureResult result;  // 检测结果
    float confidence;      // 置信度
    char* audio_file;      // 对应的音频文件
} PostureDetectInfo;

/* 初始化姿势检测 */
HI_S32 PostureDetectInit(const char* model_path);

/* 执行姿势检测 */
HI_S32 PostureDetectProcess(const IVE_IMAGE_S* img, PostureDetectInfo* result);

/* 播放姿势检测结果音频 */
HI_S32 PostureDetectPlayAudio(const PostureDetectInfo* result);

/* 销毁姿势检测资源 */
void PostureDetectDestroy(void);

#ifdef __cplusplus
}
#endif

#endif // POSTURE_DETECT_H 