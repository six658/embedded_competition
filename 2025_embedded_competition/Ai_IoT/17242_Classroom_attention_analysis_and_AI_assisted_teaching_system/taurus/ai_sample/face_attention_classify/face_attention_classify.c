/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <sys/prctl.h>
#include <math.h>

#include "face_attention_classify.h"
#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "base_interface.h"
#include "posix_help.h"
#include "vgs_img.h"
#include "osd_img.h"
#include "ai_infer_process.h"

#define FACE_ATTENTION_EMOTION_CLASSES 4  // 4种情感类别,专注，困惑，困倦，低头
#define FACE_ATTENTION_THRESH_MIN 0.5     // 最小置信度阈值
#define FACE_ATTENTION_NORMALIZE_BASE 255.0f  // 归一化基数

/*
 * 情感类别标签
 * Emotion class labels  
 */
const char* g_emotionLabels[FACE_ATTENTION_EMOTION_CLASSES] = {
    "Focused",    // 专注
    "Confused",  // 困惑  
    "Drowsy",    // 困倦
    "HeadDown",   // 低头
};

/*
 * 人脸注意力预处理
 * Face attention preprocessing
 */
HI_S32 FaceAttentionPreprocess(const IVE_IMAGE_S *srcImg, IVE_IMAGE_S *dstImg)
{
    /* 当前版本未使用该接口，仅保留空实现避免链接错误 */
    (void)srcImg;
    (void)dstImg;
    return HI_SUCCESS;
}

/*
 * 从推理结果中提取人脸注意力信息
 * Extract face attention information from inference result
 */
HI_S32 FaceAttentionExtractResult(const HI_FLOAT *output, HI_U32 outputSize, 
    FaceAttentionInfo *result)
{
    if (output == NULL || result == NULL) {
        SAMPLE_PRT("Error: Input parameters cannot be NULL\n");
        return HI_FAILURE;
    }

    if (outputSize < FACE_ATTENTION_EMOTION_CLASSES) {
        SAMPLE_PRT("Error: Output size %u is less than expected %d\n", 
                   outputSize, FACE_ATTENTION_EMOTION_CLASSES);
        return HI_FAILURE;
    }

    // 找到最大概率的情感类别
    HI_U32 maxClass = 0;
    HI_FLOAT maxProb = output[0];
    
    for (HI_U32 i = 1; i < FACE_ATTENTION_EMOTION_CLASSES; i++) {
        if (output[i] > maxProb) {
            maxProb = output[i];
            maxClass = i;
        }
    }

    // 计算注意力分数 (基于最大类别的置信度)
    HI_U32 attentionScore = (HI_U32)(maxProb * 100);
    if (attentionScore > 100) {
        attentionScore = 100;
    }

    // 填充结果
    result->emotion_class = maxClass;
    result->attention_score = attentionScore;
    result->confidence = attentionScore;

    SAMPLE_PRT("Face attention result: emotion=%s, attention_score=%u, confidence=%u\n",
               g_emotionLabels[maxClass], attentionScore, result->confidence);

    return HI_SUCCESS;
}

/*
 * 初始化ResNet18 CBAM人脸注意力分类模型
 * Initialize ResNet18 CBAM face attention classification model
 */
HI_S32 FaceAttentionClassifyInit(uintptr_t* model, const char* modelFile)
{
    SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg = NULL;
    HI_S32 ret;

    if (model == NULL || modelFile == NULL) {
        SAMPLE_PRT("Error: Input parameters cannot be NULL\n");
        return HI_FAILURE;
    }

    SAMPLE_PRT("Face attention classify init start, model file: %s\n", modelFile);

    // 使用现有的CNN创建接口初始化ResNet18 CBAM模型
    ret = CnnCreate((SAMPLE_SVP_NNIE_CFG_S**)&pstNnieCfg, modelFile);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: CnnCreate failed, ret=%#x\n", ret);
        return ret;
    }

    *model = (uintptr_t)pstNnieCfg;
    SAMPLE_PRT("Face attention classify init success\n");

    return HI_SUCCESS;
}

/*
 * 去初始化ResNet18 CBAM人脸注意力分类模型
 * Deinitialize ResNet18 CBAM face attention classification model
 */
HI_S32 FaceAttentionClassifyDeinit(uintptr_t model)
{
    SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg = (SAMPLE_SVP_NNIE_CFG_S*)model;

    if (pstNnieCfg == NULL) {
        SAMPLE_PRT("Error: Model is NULL\n");
        return HI_FAILURE;
    }

    SAMPLE_PRT("Face attention classify deinit start\n");

    // 使用现有的CNN销毁接口
    CnnDestroy(pstNnieCfg);

    SAMPLE_PRT("Face attention classify deinit success\n");
    return HI_SUCCESS;
}

/*
 * ResNet18 CBAM人脸注意力分类推理
 * ResNet18 CBAM face attention classification inference
 */
HI_S32 FaceAttentionClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, 
    VIDEO_FRAME_INFO_S *resFrm, FaceAttentionInfo *result)
{
    SAMPLE_PRT("Begin FaceAttentionClassifyCal\n");
    
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    IVE_IMAGE_S img;
    VIDEO_FRAME_INFO_S resizeFrm;
    VIDEO_FRAME_INFO_S cropFrm;
    RecogNumInfo resBuf[RET_NUM_MAX] = {0};
    HI_S32 resLen = 0;
    HI_S32 ret;
    static HI_CHAR prevOsd[NORM_BUF_SIZE] = "";
    HI_CHAR osdBuf[NORM_BUF_SIZE] = "";

    if (self == NULL || srcFrm == NULL || result == NULL) {
        SAMPLE_PRT("Error: Input parameters cannot be NULL\n");
        return HI_FAILURE;
    }

    // 检查有效的人脸区域
    if (srcFrm->stVFrame.u32Width == 0 || srcFrm->stVFrame.u32Height == 0) {
        SAMPLE_PRT("Error: Invalid face frame dimensions\n");
        return HI_FAILURE;
    }

    // 将帧大小调整为224x224 (ResNet18输入尺寸)
    ret = MppFrmResize(srcFrm, &resizeFrm, FRM_WIDTH, FRM_HEIGHT);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: MppFrmResize failed, ret=%#x\n", ret);
        return ret;
    }

    // 将帧转换为IVE图像
    ret = FrmToOrigImg(&resizeFrm, &img);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: FrmToOrigImg failed, ret=%#x\n", ret);
        MppFrmDestroy(&resizeFrm);
        return ret;
    }

    // 执行CNN推理
    ret = CnnCalImg(self, &img, resBuf, RET_NUM_MAX, &resLen);
    MppFrmDestroy(&resizeFrm);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: CnnCalImg failed, ret=%#x\n", ret);
        return ret;
    }

    // 从CNN结果中提取人脸注意力信息
    if (resLen > 0) {
        // 将RecogNumInfo转换为FaceAttentionInfo
        result->emotion_class = resBuf[0].num % FACE_ATTENTION_EMOTION_CLASSES;
        result->confidence = (resBuf[0].score * 100) / SCORE_MAX;
        result->attention_score = result->confidence;

        if (result->confidence > 100) {
            result->confidence = 100;
        }
        if (result->attention_score > 100) {
            result->attention_score = 100;
        }

        SAMPLE_PRT("Face attention result: emotion=%s(%u), attention=%u%%, confidence=%u%%\n",
                   g_emotionLabels[result->emotion_class], result->emotion_class,
                   result->attention_score, result->confidence);

        // 生成OSD显示文本
        snprintf_s(osdBuf, sizeof(osdBuf), sizeof(osdBuf) - 1,
                   "Face Emotion: %s (%.1f%%) | Attention: %u%%",
                   g_emotionLabels[result->emotion_class],
                   (float)result->confidence,
                   result->attention_score);
    } else {
        SAMPLE_PRT("Warning: No face attention result\n");
        result->emotion_class = 0; // neutral
        result->attention_score = 0;
        result->confidence = 0;
        
        snprintf_s(osdBuf, sizeof(osdBuf), sizeof(osdBuf) - 1, "No face detected");
    }

    // 更新OSD显示
    if (resFrm != NULL && strcmp(osdBuf, prevOsd) != 0) {
        HiStrxfrm(prevOsd, osdBuf, sizeof(prevOsd));
        // 注：OSD文字显示需要在VO层处理，这里仅保存文字内容
        SAMPLE_PRT("OSD Text: %s\n", osdBuf);
    }

    SAMPLE_PRT("FaceAttentionClassifyCal completed successfully\n");
    return HI_SUCCESS;
} 