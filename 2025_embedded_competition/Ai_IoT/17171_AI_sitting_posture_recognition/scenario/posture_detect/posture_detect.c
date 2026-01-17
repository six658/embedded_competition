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

#include "posture_detect.h"
#include "audio_test.h"
#include "sample_comm.h"
#include "hi_common.h"
#include "osd_img.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

static SAMPLE_SVP_NNIE_CFG_S* g_posture_model = NULL;
static const char* g_model_path = NULL;

/* 音频文件路径 */
static const char* g_good_audio_file = "/userdata/audio/good.wav";
static const char* g_bad_audio_file = "/userdata/audio/bad.wav";

/* 初始化姿势检测 */
HI_S32 PostureDetectInit(const char* model_path)
{
    HI_S32 ret = HI_SUCCESS;
    
    if (model_path == NULL) {
        SAMPLE_PRT("Error: model_path is NULL\n");
        return HI_FAILURE;
    }
    
    g_model_path = model_path;
    
    /* 加载姿势检测模型 - 使用CNN分类模型 */
    ret = CnnCreate(&g_posture_model, model_path);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: Failed to load posture model: %s\n", model_path);
        return HI_FAILURE;
    }
    
    SAMPLE_PRT("Posture detection model loaded successfully: %s\n", model_path);
    return HI_SUCCESS;
}

/* 执行姿势检测 */
HI_S32 PostureDetectProcess(const IVE_IMAGE_S* img, PostureDetectInfo* result)
{
    HI_S32 ret = HI_SUCCESS;
    RecogNumInfo detect_results[10];  // 最多检测10个类别
    int result_count = 0;
    
    if (g_posture_model == NULL || img == NULL || result == NULL) {
        SAMPLE_PRT("Error: Invalid parameters for posture detection\n");
        return HI_FAILURE;
    }
    
    /* 验证图像数据 */
    if (img->au64VirAddr[0] == 0) {
        SAMPLE_PRT("Error: Invalid image data - virtual address is NULL\n");
        return HI_FAILURE;
    }
    
    SAMPLE_PRT("Processing image: width=%d, height=%d, stride=%d\n", 
               img->u32Width, img->u32Height, img->au32Stride[0]);
    
    /* 执行模型推理 - 使用CNN分类模型 */
    ret = CnnCalU8c1Img(g_posture_model, img, detect_results, 10, &result_count);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: Failed to process posture detection, ret=%d\n", ret);
        return HI_FAILURE;
    }
    
    /* 分析检测结果 */
    if (result_count > 0) {
        /* 找到置信度最高的检测结果 */
        float max_confidence = 0.0f;
        int best_index = 0;
        
        for (int i = 0; i < result_count; i++) {
            if (detect_results[i].score > max_confidence) {
                max_confidence = detect_results[i].score;
                best_index = i;
            }
        }
        
        /* 根据类别判断姿势好坏 */
        /* 假设模型输出：类别0为good，类别1为bad */
        if (detect_results[best_index].num == 0) {
            result->result = POSTURE_GOOD;
            result->audio_file = g_good_audio_file;
        } else if (detect_results[best_index].num == 1) {
            result->result = POSTURE_BAD;
            result->audio_file = g_bad_audio_file;
        } else {
            result->result = POSTURE_UNKNOWN;
            result->audio_file = NULL;
        }
        
        result->confidence = max_confidence / 4096.0f;  // 转换为0-1范围
        
        SAMPLE_PRT("Posture detection result: %s, confidence: %.3f\n", 
                   (result->result == POSTURE_GOOD) ? "GOOD" : 
                   (result->result == POSTURE_BAD) ? "BAD" : "UNKNOWN",
                   result->confidence);
    } else {
        result->result = POSTURE_UNKNOWN;
        result->confidence = 0.0f;
        result->audio_file = NULL;
        SAMPLE_PRT("No posture detected\n");
    }
    
    return HI_SUCCESS;
}

/* 播放姿势检测结果音频 */
HI_S32 PostureDetectPlayAudio(const PostureDetectInfo* result)
{
    if (result == NULL || result->audio_file == NULL) {
        SAMPLE_PRT("Error: Invalid audio file for posture result\n");
        return HI_FAILURE;
    }
    
    /* 这里可以调用音频播放函数 */
    /* 具体实现需要根据音频播放接口来调用 */
    SAMPLE_PRT("Playing audio file: %s\n", result->audio_file);
    
    /* 示例：调用系统命令播放音频 */
    char cmd[256];
    snprintf(cmd, sizeof(cmd), "aplay %s", result->audio_file);
    system(cmd);
    
    /* 同时在屏幕上显示结果（可选功能） */
    const char* result_text = (result->result == POSTURE_GOOD) ? "GOOD" : "BAD";
    OsdShowPostureResult(result_text, (HI_U32)(result->confidence * 100));
    
    return HI_SUCCESS;
}

/* 销毁姿势检测资源 */
void PostureDetectDestroy(void)
{
    if (g_posture_model != NULL) {
        CnnDestroy(g_posture_model);
        g_posture_model = NULL;
    }
    SAMPLE_PRT("Posture detection resources destroyed\n");
} 