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
#include <math.h>
#include <time.h>
#include <sys/time.h>
#include <stdarg.h>

#include "face_detection_api.h"
#include "yolov3_face_detector.h"
#include "sample_media_ai.h"

/* ========== 全局变量 ========== */
static HI_U32 g_globalLogLevel = 2; // 默认日志级别：警告

/* ========== 错误码和状态转换 ========== */
static const char* g_errorMessages[] = {
    "Success",
    "Null pointer error",
    "Invalid parameter",
    "Model load failed",
    "Inference failed", 
    "No memory",
    "Unknown error"
};

static const char* g_statusMessages[] = {
    "Uninitialized",
    "Initialized", 
    "Running",
    "Error"
};

/* ========== 工具函数实现 ========== */

void FaceDetection_GetDefaultConfig(FaceDetectionConfig* config)
{
    if (config == NULL) {
        return;
    }
    
    config->confThresh = FACE_DETECT_CONF_THRESH;
    config->nmsThresh = FACE_DETECT_NMS_THRESH;
    config->minSize = FACE_DETECT_MIN_SIZE;
    config->maxSize = FACE_DETECT_MAX_SIZE;
    config->maxFaceNum = FACE_DETECT_MAX_NUM;
    config->enableNms = HI_TRUE;
}

HI_BOOL FaceDetection_ValidateConfig(const FaceDetectionConfig* config)
{
    if (config == NULL) {
        return HI_FALSE;
    }
    
    if (config->confThresh < 0.0f || config->confThresh > 1.0f) {
        return HI_FALSE;
    }
    
    if (config->nmsThresh < 0.0f || config->nmsThresh > 1.0f) {
        return HI_FALSE;
    }
    
    if (config->minSize >= config->maxSize) {
        return HI_FALSE;
    }
    
    if (config->maxFaceNum == 0 || config->maxFaceNum > FACE_DETECT_MAX_NUM) {
        return HI_FALSE;
    }
    
    return HI_TRUE;
}

const char* FaceDetection_ErrorToString(FaceDetectionErrorCode errorCode)
{
    if (errorCode >= sizeof(g_errorMessages) / sizeof(g_errorMessages[0])) {
        return "Invalid error code";
    }
    return g_errorMessages[errorCode];
}

const char* FaceDetection_StatusToString(FaceDetectionStatus status)
{
    if (status >= sizeof(g_statusMessages) / sizeof(g_statusMessages[0])) {
        return "Invalid status";
    }
    return g_statusMessages[status];
}

void FaceDetection_SetLogLevel(HI_U32 level)
{
    g_globalLogLevel = level;
}

/* ========== 核心API实现 ========== */

uintptr_t FaceDetection_Init(const char* modelPath, const FaceDetectionConfig* config)
{
    if (modelPath == NULL) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Model path cannot be NULL\n");
        return 0;
    }
    
    // 使用默认配置或验证用户配置
    FaceDetectionConfig finalConfig;
    if (config == NULL) {
        FaceDetection_GetDefaultConfig(&finalConfig);
    } else {
        if (!FaceDetection_ValidateConfig(config)) {
            SAMPLE_PRT("[FACE_DETECT][ERROR] Invalid configuration parameters\n");
            return 0;
        }
        finalConfig = *config;
    }
    
    // 创建YOLOv3检测器
    YOLOv3FaceDetector* detector = YOLOv3_CreateDetector(modelPath, &finalConfig);
    if (detector == NULL) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Failed to create YOLOv3 face detector\n");
        return 0;
    }
    
    SAMPLE_PRT("[FACE_DETECT][INFO] Face detection initialized successfully\n");
    SAMPLE_PRT("[FACE_DETECT][INFO] Config: confThresh=%.2f, nmsThresh=%.2f, minSize=%u, maxSize=%u\n",
               finalConfig.confThresh, finalConfig.nmsThresh, finalConfig.minSize, finalConfig.maxSize);
    
    return (uintptr_t)detector;
}

FaceDetectionErrorCode FaceDetection_Destroy(uintptr_t handle)
{
    if (handle == 0) {
        return FACE_DETECT_ERR_NULL_PTR;
    }
    
    YOLOv3FaceDetector* detector = (YOLOv3FaceDetector*)handle;
    
    SAMPLE_PRT("[FACE_DETECT][INFO] Destroying face detector...\n");
    
    // 打印最终统计信息
    if (g_globalLogLevel >= 3) {
        SAMPLE_PRT("[FACE_DETECT][INFO] Final statistics:\n");
        SAMPLE_PRT("  Total inferences: %u\n", detector->stats.totalInferences);
        SAMPLE_PRT("  Successful inferences: %u\n", detector->stats.successInferences);
        SAMPLE_PRT("  Total faces detected: %u\n", detector->stats.totalFacesDetected);
        if (detector->stats.totalInferences > 0) {
            SAMPLE_PRT("  Average inference time: %u ms\n", detector->stats.avgInferenceTime);
        }
    }
    
    YOLOv3_DestroyDetector(detector);
    
    SAMPLE_PRT("[FACE_DETECT][INFO] Face detector destroyed successfully\n");
    return FACE_DETECT_SUCCESS;
}

FaceDetectionErrorCode FaceDetection_Inference(uintptr_t handle, 
                                              const VIDEO_FRAME_INFO_S* inputFrame,
                                              FaceDetectionResult* result)
{
    if (handle == 0 || inputFrame == NULL || result == NULL) {
        return FACE_DETECT_ERR_NULL_PTR;
    }
    
    YOLOv3FaceDetector* detector = (YOLOv3FaceDetector*)handle;
    
    if (detector->status != FACE_DETECT_STATUS_INITIALIZED && 
        detector->status != FACE_DETECT_STATUS_RUNNING) {
        return FACE_DETECT_ERR_INVALID_PARAM;
    }
    
    // 执行推理
    detector->status = FACE_DETECT_STATUS_RUNNING;
    FaceDetectionErrorCode ret = YOLOv3_Inference(detector, inputFrame, result);
    
    if (ret == FACE_DETECT_SUCCESS) {
        detector->status = FACE_DETECT_STATUS_INITIALIZED;
        
        if (g_globalLogLevel >= 4) { // 调试级别
            SAMPLE_PRT("[FACE_DETECT][DEBUG] Detected %u faces in %ux%u image\n",
                       result->faceNum, result->imgWidth, result->imgHeight);
        }
    } else {
        detector->status = FACE_DETECT_STATUS_ERROR;
        SAMPLE_PRT("[FACE_DETECT][ERROR] Inference failed: %s\n", 
                   FaceDetection_ErrorToString(ret));
    }
    
    return ret;
}

FaceDetectionStatus FaceDetection_GetStatus(uintptr_t handle)
{
    if (handle == 0) {
        return FACE_DETECT_STATUS_ERROR;
    }
    
    YOLOv3FaceDetector* detector = (YOLOv3FaceDetector*)handle;
    return detector->status;
}

FaceDetectionErrorCode FaceDetection_UpdateConfig(uintptr_t handle, 
                                                  const FaceDetectionConfig* config)
{
    if (handle == 0 || config == NULL) {
        return FACE_DETECT_ERR_NULL_PTR;
    }
    
    if (!FaceDetection_ValidateConfig(config)) {
        return FACE_DETECT_ERR_INVALID_PARAM;
    }
    
    YOLOv3FaceDetector* detector = (YOLOv3FaceDetector*)handle;
    return YOLOv3_UpdateConfig(detector, config);
}

/* ========== 统计和调试功能 ========== */

FaceDetectionErrorCode FaceDetection_GetStats(uintptr_t handle, FaceDetectionStats* stats)
{
    if (handle == 0 || stats == NULL) {
        return FACE_DETECT_ERR_NULL_PTR;
    }
    
    YOLOv3FaceDetector* detector = (YOLOv3FaceDetector*)handle;
    *stats = detector->stats;
    
    return FACE_DETECT_SUCCESS;
}

FaceDetectionErrorCode FaceDetection_ResetStats(uintptr_t handle)
{
    if (handle == 0) {
        return FACE_DETECT_ERR_NULL_PTR;
    }
    
    YOLOv3FaceDetector* detector = (YOLOv3FaceDetector*)handle;
    memset(&detector->stats, 0, sizeof(FaceDetectionStats));
    detector->stats.minInferenceTime = 0xFFFFFFFF; // 设置为最大值
    
    SAMPLE_PRT("[FACE_DETECT][INFO] Statistics reset\n");
    return FACE_DETECT_SUCCESS;
}

void FaceDetection_PrintResult(const FaceDetectionResult* result, HI_BOOL showDetails)
{
    if (result == NULL) {
        return;
    }
    
    SAMPLE_PRT("[FACE_DETECT][RESULT] Found %u faces in %ux%u image\n",
               result->faceNum, result->imgWidth, result->imgHeight);
    
    if (showDetails && result->faceNum > 0) {
        for (HI_U32 i = 0; i < result->faceNum; i++) {
            const FaceBox* face = &result->faces[i];
            SAMPLE_PRT("  Face[%u]: x=%u, y=%u, w=%u, h=%u, conf=%.1f%%\n",
                       i, face->x, face->y, face->width, face->height, 
                       face->confidence / 10.0f);
        }
    }
}

FaceDetectionErrorCode FaceDetection_SelfCheck(uintptr_t handle)
{
    if (handle == 0) {
        return FACE_DETECT_ERR_NULL_PTR;
    }
    
    YOLOv3FaceDetector* detector = (YOLOv3FaceDetector*)handle;
    
    // 检查基本状态
    if (detector->pstNnieCfg == NULL) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Self-check failed: NNIE config is NULL\n");
        return FACE_DETECT_ERR_MODEL_LOAD_FAIL;
    }
    
    // 检查配置有效性
    if (!FaceDetection_ValidateConfig(&detector->config)) {
        SAMPLE_PRT("[FACE_DETECT][ERROR] Self-check failed: Invalid configuration\n");
        return FACE_DETECT_ERR_INVALID_PARAM;
    }
    
    SAMPLE_PRT("[FACE_DETECT][INFO] Self-check passed\n");
    return FACE_DETECT_SUCCESS;
} 