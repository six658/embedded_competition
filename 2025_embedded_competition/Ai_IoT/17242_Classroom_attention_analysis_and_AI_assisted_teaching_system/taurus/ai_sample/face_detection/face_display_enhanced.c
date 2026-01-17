/*
 * Copyright (c) 2024 HiSilicon (Shanghai) Technologies CO., LIMITED.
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

#include "face_display_enhanced.h"
#include <time.h>
#include <math.h>

#ifndef SAMPLE_PRT
#define SAMPLE_PRT(fmt...)   \
    do { \
        printf("[%s]-%d: ", __FUNCTION__, __LINE__); \
        printf(fmt); \
    } while (0)
#endif

/* ========== 私有函数声明 ========== */
static HI_S32 DrawPixelYUV(VIDEO_FRAME_INFO_S* frame, HI_U32 x, HI_U32 y, FaceDisplayColor color);
static HI_VOID ConvertColorToYUV(FaceDisplayColor color, HI_U8* y_val, HI_U8* u_val, HI_U8* v_val);

/* ========== 公共函数实现 ========== */

/**
 * 获取默认显示配置
 */
HI_VOID FaceDisplayGetDefaultConfig(FaceDisplayConfig* config)
{
    if (config == NULL) {
        SAMPLE_PRT("Error: config is NULL\n");
        return;
    }
    
    config->enableDisplay = HI_TRUE;
    config->enableOSD = HI_FALSE;  // 简化版本先不启用OSD
    config->enableStats = HI_TRUE;
    config->displayType = DRAW_TYPE_RECT_WITH_INFO;
    config->boxColor = COLOR_GREEN;
    config->textColor = COLOR_WHITE;
    config->minFaceSize = 20;
    config->maxFaceSize = 400;
    config->minConfidence = 30.0f;
}

/**
 * 初始化人脸显示模块
 */
HI_S32 FaceDisplayInit(FaceDisplayContext* context, const FaceDisplayConfig* config, 
                       HI_U32 modHnd, HI_U32 chnHnd)
{
    if (context == NULL || config == NULL) {
        SAMPLE_PRT("Error: Invalid parameters\n");
        return HI_EINVAL;
    }
    
    // 初始化互斥锁
    if (pthread_mutex_init(&context->displayMutex, NULL) != 0) {
        SAMPLE_PRT("Error: Failed to initialize display mutex\n");
        return HI_FAILURE;
    }
    
    // 复制配置
    memcpy(&context->config, config, sizeof(FaceDisplayConfig));
    
    // 初始化统计信息
    memset(&context->stats, 0, sizeof(FaceDisplayStats));
    context->stats.startTime = time(NULL);
    
    // 初始化人脸信息
    memset(context->faces, 0, sizeof(context->faces));
    context->faceCount = 0;
    context->osdInitialized = HI_FALSE;
    context->isRunning = HI_TRUE;
    
    SAMPLE_PRT("Face display module initialized successfully\n");
    return HI_SUCCESS;
}

/**
 * 销毁人脸显示模块
 */
HI_S32 FaceDisplayDeinit(FaceDisplayContext* context)
{
    if (context == NULL) {
        return HI_EINVAL;
    }
    
    context->isRunning = HI_FALSE;
    pthread_mutex_destroy(&context->displayMutex);
    
    SAMPLE_PRT("Face display module deinitialized\n");
    return HI_SUCCESS;
}

/**
 * 在视频帧上绘制矩形框
 */
HI_S32 FaceDisplayDrawRect(VIDEO_FRAME_INFO_S* frame, HI_U32 x, HI_U32 y, 
                          HI_U32 width, HI_U32 height, FaceDisplayColor color, HI_U32 thickness)
{
    if (frame == NULL || thickness == 0) {
        return HI_EINVAL;
    }
    
    // 边界检查
    if (x >= frame->stVFrame.u32Width || y >= frame->stVFrame.u32Height) {
        return HI_EINVAL;
    }
    
    HI_U32 endX = (x + width < frame->stVFrame.u32Width) ? x + width : frame->stVFrame.u32Width - 1;
    HI_U32 endY = (y + height < frame->stVFrame.u32Height) ? y + height : frame->stVFrame.u32Height - 1;
    
    // 绘制矩形框（简化版本，只绘制边框）
    for (HI_U32 i = 0; i < thickness && (y + i) < frame->stVFrame.u32Height; i++) {
        // 上边
        for (HI_U32 px = x; px <= endX; px++) {
            DrawPixelYUV(frame, px, y + i, color);
        }
        // 下边
        for (HI_U32 px = x; px <= endX; px++) {
            DrawPixelYUV(frame, px, endY - i, color);
        }
    }
    
    for (HI_U32 i = 0; i < thickness && (x + i) < frame->stVFrame.u32Width; i++) {
        // 左边
        for (HI_U32 py = y; py <= endY; py++) {
            DrawPixelYUV(frame, x + i, py, color);
        }
        // 右边
        for (HI_U32 py = y; py <= endY; py++) {
            DrawPixelYUV(frame, endX - i, py, color);
        }
    }
    
    return HI_SUCCESS;
}

/**
 * 更新显示统计信息
 */
HI_VOID FaceDisplayUpdateStats(FaceDisplayContext* context, HI_U32 faceNum)
{
    if (context == NULL) {
        return;
    }
    
    pthread_mutex_lock(&context->displayMutex);
    
    context->stats.totalFrames++;
    if (faceNum > 0) {
        context->stats.detectedFrames++;
        context->stats.totalFaces += faceNum;
    }
    
    // 计算平均值
    if (context->stats.detectedFrames > 0) {
        context->stats.avgFacesPerFrame = context->stats.totalFaces / context->stats.detectedFrames;
    }
    
    // 计算FPS
    time_t currentTime = time(NULL);
    time_t elapsed = currentTime - context->stats.startTime;
    if (elapsed > 0) {
        context->stats.fps = context->stats.totalFrames / elapsed;
    }
    
    pthread_mutex_unlock(&context->displayMutex);
}

/**
 * 在视频帧上绘制人脸检测结果
 */
HI_S32 FaceDisplayDrawResults(FaceDisplayContext* context, VIDEO_FRAME_INFO_S* frame,
                              const FaceBox* faceBoxes, HI_U32 faceNum)
{
    HI_S32 ret = HI_SUCCESS;
    
    if (context == NULL || frame == NULL) {
        return HI_EINVAL;
    }
    
    if (!context->config.enableDisplay || faceBoxes == NULL || faceNum == 0) {
        return HI_SUCCESS;
    }
    
    pthread_mutex_lock(&context->displayMutex);
    
    // 更新人脸信息
    context->faceCount = (faceNum > MAX_FACE_COUNT) ? MAX_FACE_COUNT : faceNum;
    
    for (HI_U32 i = 0; i < context->faceCount; i++) {
        const FaceBox* face = &faceBoxes[i];
        
        // 过滤小尺寸和低置信度的人脸
        if (face->width < context->config.minFaceSize || 
            face->height < context->config.minFaceSize ||
            face->width > context->config.maxFaceSize || 
            face->height > context->config.maxFaceSize ||
            face->confidence < context->config.minConfidence * 10) {
            continue;
        }
        
        // 更新显示信息
        context->faces[i].x = face->x;
        context->faces[i].y = face->y;
        context->faces[i].width = face->width;
        context->faces[i].height = face->height;
        context->faces[i].confidence = face->confidence;
        context->faces[i].id = i;
        context->faces[i].isValid = HI_TRUE;
        
        // 绘制矩形框
        ret = FaceDisplayDrawRect(frame, face->x, face->y, face->width, face->height, 
                                 context->config.boxColor, RECT_THICKNESS);
        if (ret != HI_SUCCESS) {
            SAMPLE_PRT("Warning: Failed to draw rect for face %u\n", i);
        }
        
        // 打印检测信息
        if (context->config.displayType != DRAW_TYPE_RECT_ONLY) {
            SAMPLE_PRT("[FACE_DISPLAY] Face[%u]: (%u,%u,%u,%u) conf=%.1f%%\n",
                       i, face->x, face->y, face->width, face->height, face->confidence / 10.0f);
        }
    }
    
    pthread_mutex_unlock(&context->displayMutex);
    
    // 更新统计信息
    FaceDisplayUpdateStats(context, faceNum);
    
    return HI_SUCCESS;
}

/**
 * 打印显示统计信息
 */
HI_VOID FaceDisplayPrintStats(const FaceDisplayContext* context)
{
    if (context == NULL) {
        return;
    }
    
    time_t elapsed = time(NULL) - context->stats.startTime;
    
    SAMPLE_PRT("========== Face Detection Display Stats ==========\n");
    SAMPLE_PRT("运行时间: %lld 秒\n", elapsed);
    SAMPLE_PRT("总帧数: %u\n", context->stats.totalFrames);
    SAMPLE_PRT("检测到人脸的帧数: %u\n", context->stats.detectedFrames);
    SAMPLE_PRT("累计检测人脸数: %u\n", context->stats.totalFaces);
    SAMPLE_PRT("平均每帧人脸数: %u\n", context->stats.avgFacesPerFrame);
    SAMPLE_PRT("当前FPS: %u\n", context->stats.fps);
    SAMPLE_PRT("当前人脸数: %u\n", context->faceCount);
    SAMPLE_PRT("================================================\n");
}

/**
 * 增强的人脸检测处理函数（集成显示功能）
 */
HI_S32 FaceDetectionProcessWithDisplay(VIDEO_FRAME_INFO_S* frame, uintptr_t faceDetectModel,
                                       FaceDisplayContext* displayContext, VO_LAYER voLayer, VO_CHN voChn)
{
    HI_S32 ret;
    FaceDetectionResult result = {0};
    
    if (frame == NULL || displayContext == NULL) {
        return HI_EINVAL;
    }
    
    // 执行人脸检测
    FaceDetectionErrorCode detectRet = FaceDetection_Inference(faceDetectModel, frame, &result);
    if (detectRet != FACE_DETECT_SUCCESS) {
        SAMPLE_PRT("Face detection failed, ret=%d\n", detectRet);
        return HI_FAILURE;
    }
    
    // 绘制检测结果
    if (displayContext->config.enableDisplay && result.faceNum > 0) {
        ret = FaceDisplayDrawResults(displayContext, frame, result.faces, result.faceNum);
        if (ret != HI_SUCCESS) {
            SAMPLE_PRT("Warning: Failed to draw results, ret=%#x\n", ret);
        }
        
        if (displayContext->config.displayType == DRAW_TYPE_FULL_INFO) {
            SAMPLE_PRT("[FACE_DISPLAY][SUMMARY] 检测到 %u 个人脸\n", result.faceNum);
        }
    }
    
    // 发送处理后的帧到VO显示
    ret = HI_MPI_VO_SendFrame(voLayer, voChn, frame, 0);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("HI_MPI_VO_SendFrame failed, ret=%#x\n", ret);
    }
    
    return ret;
}

/* ========== 私有函数实现 ========== */

/**
 * 将颜色值转换为YUV分量
 */
static HI_VOID ConvertColorToYUV(FaceDisplayColor color, HI_U8* y_val, HI_U8* u_val, HI_U8* v_val)
{
    HI_U8 r = (color >> 16) & 0xFF;
    HI_U8 g = (color >> 8) & 0xFF;
    HI_U8 b = color & 0xFF;
    
    // RGB to YUV 转换
    *y_val = (HI_U8)(0.299 * r + 0.587 * g + 0.114 * b);
    *u_val = (HI_U8)(128 + (-0.169 * r - 0.331 * g + 0.5 * b));
    *v_val = (HI_U8)(128 + (0.5 * r - 0.419 * g - 0.081 * b));
}

/**
 * 在帧上绘制单个像素（YUV格式）
 */
static HI_S32 DrawPixelYUV(VIDEO_FRAME_INFO_S* frame, HI_U32 x, HI_U32 y, FaceDisplayColor color)
{
    if (frame == NULL) {
        return HI_EINVAL;
    }
    
    // 边界检查
    if (x >= frame->stVFrame.u32Width || y >= frame->stVFrame.u32Height) {
        return HI_EINVAL;
    }
    
    // 只处理YUV420SP格式
    if (frame->stVFrame.enPixelFormat != PIXEL_FORMAT_YVU_SEMIPLANAR_420) {
        return HI_EINVAL;
    }
    
    HI_U8 y_val, u_val, v_val;
    ConvertColorToYUV(color, &y_val, &u_val, &v_val);
    
    // 计算Y分量地址
    HI_U8* yAddr = (HI_U8*)(uintptr_t)frame->stVFrame.u64VirAddr[0];
    if (yAddr != NULL) {
        HI_U32 yOffset = y * frame->stVFrame.u32Stride[0] + x;
        yAddr[yOffset] = y_val;
    }
    
    // UV分量地址（每2x2像素共享一个UV值）
    HI_U8* uvAddr = (HI_U8*)(uintptr_t)frame->stVFrame.u64VirAddr[1];
    if (uvAddr != NULL && (x % 2 == 0) && (y % 2 == 0)) {
        HI_U32 uvOffset = (y / 2) * frame->stVFrame.u32Stride[1] + x;
        uvAddr[uvOffset] = v_val;     // V分量
        uvAddr[uvOffset + 1] = u_val; // U分量
    }
    
    return HI_SUCCESS;
} 