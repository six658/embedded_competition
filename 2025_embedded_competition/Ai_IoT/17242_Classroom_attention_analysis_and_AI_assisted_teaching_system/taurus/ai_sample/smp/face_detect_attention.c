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
#include <unistd.h>
#include <math.h>

#include "face_attention_classify.h"
#include "sample_media_ai.h"
#include "base_interface.h"
#include "vgs_img.h"
#include "osd_img.h"
#include "ai_infer_process.h"

/*
 * 人脸检测和注意力分类组合处理
 * Combined face detection and attention classification processing
 */
HI_S32 FaceDetectAttentionProcess(VIDEO_FRAME_INFO_S *srcFrm, 
                                 VIDEO_FRAME_INFO_S *dstFrm,
                                 uintptr_t faceDetectModel,
                                 uintptr_t attentionModel)
{
    HI_S32 ret;
    FaceBox faceBoxes[DETECT_OBJ_MAX];
    FaceAttentionInfo attentionResult;
    VIDEO_FRAME_INFO_S faceFrame;
    HI_U32 faceNum = 0;
    
    if (srcFrm == NULL || faceDetectModel == 0 || attentionModel == 0) {
        SAMPLE_PRT("Error: Invalid input parameters\n");
        return HI_FAILURE;
    }
    
    // 执行人脸检测
    ret = FaceDetectCal(faceDetectModel, srcFrm, dstFrm, faceBoxes, &faceNum);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Face detection failed, ret=%#x\n", ret);
        return ret;
    }
    
    if (faceNum == 0) {
        SAMPLE_PRT("No face detected\n");
        return HI_SUCCESS;
    }
    
    SAMPLE_PRT("Detected %u faces\n", faceNum);
    
    // 处理第一个检测到的人脸
    RECT_S cropRect = {
        .s32X = faceBoxes[0].x,
        .s32Y = faceBoxes[0].y,
        .u32Width = faceBoxes[0].width,
        .u32Height = faceBoxes[0].height
    };
    
    // 裁剪人脸区域
    ret = MppFrmCrop(srcFrm, &faceFrame, &cropRect);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Face crop failed, ret=%#x\n", ret);
        return ret;
    }
    
    // 执行人脸注意力分类
    ret = FaceAttentionClassifyCal(attentionModel, &faceFrame, NULL, &attentionResult);
    if (ret == HI_SUCCESS) {
        SAMPLE_PRT("Face detected at (%u,%u), Emotion=%u, Attention=%u%%, Confidence=%u%%\n",
                   faceBoxes[0].x, faceBoxes[0].y, attentionResult.emotion_class,
                   attentionResult.attention_score, attentionResult.confidence);
                   
        // 在显示帧上绘制结果
        if (dstFrm != NULL) {
            char text[64];
            const char* emotionLabels[] = {"Neutral", "Happy", "Sad", "Surprise", "Fear", "Disgust", "Anger"};
            
            snprintf(text, sizeof(text), "%s:%u%% Att:%u%%", 
                     emotionLabels[attentionResult.emotion_class % 7],
                     attentionResult.confidence,
                     attentionResult.attention_score);
            
            POINT_S point = {faceBoxes[0].x, faceBoxes[0].y - 20};
            PutText(dstFrm, text, &point, RGB888_RED);
        }
    } else {
        SAMPLE_PRT("Face attention classification failed, ret=%#x\n", ret);
    }
    
    // 释放裁剪的人脸帧
    MppFrmDestroy(&faceFrame);
    
    return HI_SUCCESS;
}

/*
 * 简化的人脸检测处理函数（如果不需要注意力分类）
 * Simplified face detection processing function
 */
HI_S32 SimpleFaceDetectProcess(VIDEO_FRAME_INFO_S *srcFrm, 
                              VIDEO_FRAME_INFO_S *dstFrm,
                              uintptr_t faceDetectModel)
{
    HI_S32 ret;
    FaceBox faceBoxes[DETECT_OBJ_MAX];
    HI_U32 faceNum = 0;
    
    if (srcFrm == NULL || faceDetectModel == 0) {
        SAMPLE_PRT("Error: Invalid input parameters\n");
        return HI_FAILURE;
    }
    
    // 执行人脸检测
    ret = FaceDetectCal(faceDetectModel, srcFrm, dstFrm, faceBoxes, &faceNum);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Face detection failed, ret=%#x\n", ret);
        return ret;
    }
    
    if (faceNum == 0) {
        SAMPLE_PRT("No face detected\n");
    } else {
        SAMPLE_PRT("Detected %u faces\n", faceNum);
    }
    
    return HI_SUCCESS;
} 