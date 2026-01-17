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

#include "face_attention_classify.h"
#include "face_detection_api.h"
#include "sample_media_ai.h"
#include "vgs_img.h"
#include "osd_img.h"

/* ========== 重构后的人脸检测API实现 ========== */

/*
 * 初始化人脸检测模型（重构版本）
 * Initialize face detection model (refactored version)
 */
HI_S32 FaceDetectInit(uintptr_t* model, const char* modelFile)
{
    if (model == NULL || modelFile == NULL) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Input parameters cannot be NULL\n");
        return HI_FAILURE;
    }

    SAMPLE_PRT("[FACE_DETECT][INFO] Initializing refactored face detection model: %s\n", modelFile);

    // 获取默认配置
    FaceDetectionConfig config;
    FaceDetection_GetDefaultConfig(&config);
    
    // 使用新的人脸检测API初始化
    uintptr_t handle = FaceDetection_Init(modelFile, &config);
    if (handle == 0) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Failed to initialize face detection model\n");
        return HI_FAILURE;
    }

    *model = handle;
    
    SAMPLE_PRT("[FACE_DETECT][INFO] Refactored face detection model initialized successfully\n");
    SAMPLE_PRT("[FACE_DETECT][INFO] Configuration:\n");
    SAMPLE_PRT("  - Confidence Threshold: %.2f\n", config.confThresh);
    SAMPLE_PRT("  - NMS Threshold: %.2f\n", config.nmsThresh);
    SAMPLE_PRT("  - Min Face Size: %u pixels\n", config.minSize);
    SAMPLE_PRT("  - Max Face Size: %u pixels\n", config.maxSize);
    SAMPLE_PRT("  - Max Face Number: %u\n", config.maxFaceNum);

    return HI_SUCCESS;
}

/*
 * 去初始化人脸检测模型（重构版本）
 * Deinitialize face detection model (refactored version)
 */
HI_S32 FaceDetectDeinit(uintptr_t model)
{
    if (model == 0) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Model handle is invalid\n");
        return HI_FAILURE;
    }

    SAMPLE_PRT("[FACE_DETECT][INFO] Deinitializing refactored face detection model\n");

    // 获取并打印最终统计信息
    FaceDetectionStats stats;
    FaceDetectionErrorCode ret = FaceDetection_GetStats(model, &stats);
    if (ret == FACE_DETECT_SUCCESS) {
        SAMPLE_PRT("[FACE_DETECT][INFO] Final Statistics:\n");
        SAMPLE_PRT("  - Total Inferences: %u\n", stats.totalInferences);
        SAMPLE_PRT("  - Successful Inferences: %u\n", stats.successInferences);
        SAMPLE_PRT("  - Total Faces Detected: %u\n", stats.totalFacesDetected);
        if (stats.totalInferences > 0) {
            SAMPLE_PRT("  - Average Inference Time: %u ms\n", stats.avgInferenceTime);
            SAMPLE_PRT("  - Max Inference Time: %u ms\n", stats.maxInferenceTime);
            SAMPLE_PRT("  - Min Inference Time: %u ms\n", stats.minInferenceTime);
            SAMPLE_PRT("  - Success Rate: %.1f%%\n", 
                       (100.0f * stats.successInferences) / stats.totalInferences);
        }
    }

    // 销毁模型
    ret = FaceDetection_Destroy(model);
    if (ret != FACE_DETECT_SUCCESS) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Failed to destroy face detection model: %s\n",
                   FaceDetection_ErrorToString(ret));
        return HI_FAILURE;
    }

    SAMPLE_PRT("[FACE_DETECT][INFO] Refactored face detection model deinitialized successfully\n");
    return HI_SUCCESS;
}

/*
 * 转换FaceBox到RectBox格式用于绘制
 * Convert FaceBox to RectBox format for drawing
 */
static void ConvertFaceBoxToRectBox(const FaceBox* faceBoxes, HI_U32 faceNum, RectBox* rectBoxes)
{
    for (HI_U32 i = 0; i < faceNum; i++) {
        rectBoxes[i].xmin = faceBoxes[i].x;
        rectBoxes[i].ymin = faceBoxes[i].y;
        rectBoxes[i].xmax = faceBoxes[i].x + faceBoxes[i].width;
        rectBoxes[i].ymax = faceBoxes[i].y + faceBoxes[i].height;
    }
}

/*
 * 人脸检测推理（重构版本）
 * Face detection inference (refactored version)
 */
HI_S32 FaceDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S* srcFrm, 
                     VIDEO_FRAME_INFO_S* dstFrm, FaceBox* faceBoxes, HI_U32* faceNum)
{
    if (model == 0 || srcFrm == NULL || faceBoxes == NULL || faceNum == NULL) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Invalid input parameters\n");
        return HI_FAILURE;
    }

    // 检查模型状态
    FaceDetectionStatus status = FaceDetection_GetStatus(model);
    if (status == FACE_DETECT_STATUS_ERROR) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Face detection model is in error state\n");
        return HI_FAILURE;
    }

    // 执行人脸检测推理
    FaceDetectionResult result;
    FaceDetectionErrorCode ret = FaceDetection_Inference(model, srcFrm, &result);
    
    if (ret != FACE_DETECT_SUCCESS) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Face detection inference failed: %s\n",
                   FaceDetection_ErrorToString(ret));
        *faceNum = 0;
        return HI_FAILURE;
    }

    // 复制检测结果
    *faceNum = result.faceNum;
    for (HI_U32 i = 0; i < result.faceNum; i++) {
        faceBoxes[i] = result.faces[i];
    }

    // 如果提供了目标帧，绘制检测结果
    if (dstFrm != NULL && result.faceNum > 0) {
        // 复制源帧到目标帧
        memcpy(dstFrm, srcFrm, sizeof(VIDEO_FRAME_INFO_S));
        
        // 转换为绘制格式
        RectBox rectBoxes[DETECT_OBJ_MAX];
        ConvertFaceBoxToRectBox(result.faces, result.faceNum, rectBoxes);
        
        // 绘制人脸检测框
        for (HI_U32 i = 0; i < result.faceNum; i++) {
            MppFrmDrawRects(dstFrm, rectBoxes + i, 1, RGB888_GREEN, DRAW_RETC_THICK);
            
            // 绘制置信度信息
            char confidenceStr[32];
            snprintf(confidenceStr, sizeof(confidenceStr), "Face %.1f%%", 
                     result.faces[i].confidence / 10.0f);
            
            // 简单的文本位置计算（左上角上方）
            HI_U32 textX = result.faces[i].x;
            HI_U32 textY = (result.faces[i].y > 20) ? (result.faces[i].y - 20) : 0;
            
            // 这里可以添加文本绘制功能，如果有相应的API
            SAMPLE_PRT("[FACE_DETECT][DEBUG] Face[%u]: (%u,%u) %ux%u conf=%.1f%%\n",
                       i, result.faces[i].x, result.faces[i].y, 
                       result.faces[i].width, result.faces[i].height,
                       result.faces[i].confidence / 10.0f);
        }
    }

    // 打印检测结果摘要
    if (result.faceNum > 0) {
        SAMPLE_PRT("[FACE_DETECT][RESULT] Detected %u face(s) in %ux%u image\n",
                   result.faceNum, result.imgWidth, result.imgHeight);
    }

    return HI_SUCCESS;
}

/*
 * 获取人脸检测性能统计信息
 * Get face detection performance statistics
 */
HI_S32 FaceDetectGetStats(uintptr_t model, FaceDetectionStats* stats)
{
    if (model == 0 || stats == NULL) {
        return HI_FAILURE;
    }
    
    FaceDetectionErrorCode ret = FaceDetection_GetStats(model, stats);
    return (ret == FACE_DETECT_SUCCESS) ? HI_SUCCESS : HI_FAILURE;
}

/*
 * 重置人脸检测统计信息
 * Reset face detection statistics
 */
HI_S32 FaceDetectResetStats(uintptr_t model)
{
    if (model == 0) {
        return HI_FAILURE;
    }
    
    FaceDetectionErrorCode ret = FaceDetection_ResetStats(model);
    return (ret == FACE_DETECT_SUCCESS) ? HI_SUCCESS : HI_FAILURE;
}

/*
 * 更新人脸检测配置
 * Update face detection configuration
 */
HI_S32 FaceDetectUpdateConfig(uintptr_t model, HI_FLOAT confThresh, HI_FLOAT nmsThresh, 
                              HI_U32 minSize, HI_U32 maxSize)
{
    if (model == 0) {
        return HI_FAILURE;
    }
    
    FaceDetectionConfig config;
    config.confThresh = confThresh;
    config.nmsThresh = nmsThresh;
    config.minSize = minSize;
    config.maxSize = maxSize;
    config.maxFaceNum = FACE_DETECT_MAX_NUM;
    config.enableNms = HI_TRUE;
    
    FaceDetectionErrorCode ret = FaceDetection_UpdateConfig(model, &config);
    if (ret == FACE_DETECT_SUCCESS) {
        SAMPLE_PRT("[FACE_DETECT][INFO] Configuration updated successfully\n");
        SAMPLE_PRT("  - Confidence Threshold: %.2f\n", confThresh);
        SAMPLE_PRT("  - NMS Threshold: %.2f\n", nmsThresh);
        SAMPLE_PRT("  - Min/Max Size: %u/%u pixels\n", minSize, maxSize);
        return HI_SUCCESS;
    } else {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Failed to update configuration: %s\n",
                   FaceDetection_ErrorToString(ret));
        return HI_FAILURE;
    }
}

/*
 * 执行人脸检测模型自检
 * Perform face detection model self-check
 */
HI_S32 FaceDetectSelfCheck(uintptr_t model)
{
    if (model == 0) {
        return HI_FAILURE;
    }
    
    FaceDetectionErrorCode ret = FaceDetection_SelfCheck(model);
    if (ret == FACE_DETECT_SUCCESS) {
        SAMPLE_PRT("[FACE_DETECT][INFO] Self-check passed\n");
        return HI_SUCCESS;
    } else {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Self-check failed: %s\n",
                   FaceDetection_ErrorToString(ret));
        return HI_FAILURE;
    }
} 