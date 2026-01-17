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

#ifndef FACE_DISPLAY_ENHANCED_H
#define FACE_DISPLAY_ENHANCED_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/prctl.h>

#include "hi_common.h"
#include "hi_comm_video.h"
#include "hi_comm_sys.h"
#include "hi_comm_vi.h"
#include "hi_comm_vo.h"
#include "hi_comm_vpss.h"
#include "hi_comm_region.h"

#include "sample_comm.h"
#include "sample_comm_ive.h"
#include "mpi_vi.h"
#include "mpi_vo.h"
#include "mpi_vpss.h"
#include "mpi_sys.h"

#include "face_detection_api.h"
#include "face_detection_types.h"
#include "osd_img.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

/* ========== 常量定义 ========== */
#define MAX_FACE_COUNT          FACE_DETECT_MAX_NUM  // 最大支持人脸数量  
#define DETECTION_FRAME_SKIP    10      // 每N帧进行一次检测
#define DISPLAY_FRAME_RATE      30      // 显示帧率
#define FACE_BOX_COLOR          0x00FF00 // 绿色矩形框
#define FACE_INFO_COLOR         0xFFFFFF // 白色文字
#define OSD_REGION_COUNT        8       // OSD区域数量

/* ========== 矩形框绘制参数 ========== */
#define RECT_THICKNESS          3       // 矩形框线条粗细
#define FONT_SIZE_WIDTH         16      // 字体宽度
#define FONT_SIZE_HEIGHT        32      // 字体高度

/* ========== 颜色定义 ========== */
typedef enum {
    COLOR_RED    = 0xFF0000,
    COLOR_GREEN  = 0x00FF00,
    COLOR_BLUE   = 0x0000FF,
    COLOR_YELLOW = 0xFFFF00,
    COLOR_WHITE  = 0xFFFFFF,
    COLOR_BLACK  = 0x000000
} FaceDisplayColor;

/* ========== 绘制类型 ========== */
typedef enum {
    DRAW_TYPE_RECT_ONLY,        // 只绘制矩形框
    DRAW_TYPE_RECT_WITH_INFO,   // 绘制矩形框和信息文字
    DRAW_TYPE_FULL_INFO         // 绘制完整信息（包括统计）
} FaceDisplayType;

/* ========== 人脸显示信息结构 ========== */
typedef struct {
    HI_U32 x, y, width, height; // 人脸位置
    HI_U32 confidence;           // 置信度
    HI_U32 id;                   // 人脸ID（用于跟踪）
    HI_BOOL isValid;             // 是否有效
} FaceDisplayInfo;

/* ========== 显示统计信息 ========== */
typedef struct {
    HI_U32 totalFrames;          // 总帧数
    HI_U32 detectedFrames;       // 检测到人脸的帧数
    HI_U32 totalFaces;           // 累计检测到的人脸数
    HI_U32 avgFacesPerFrame;     // 平均每帧人脸数
    HI_U32 fps;                  // 当前FPS
    time_t startTime;            // 开始时间
} FaceDisplayStats;

/* ========== 显示配置结构 ========== */
typedef struct {
    HI_BOOL enableDisplay;       // 是否启用显示
    HI_BOOL enableOSD;           // 是否启用OSD文字覆盖
    HI_BOOL enableStats;         // 是否显示统计信息
    FaceDisplayType displayType; // 显示类型
    FaceDisplayColor boxColor;   // 矩形框颜色
    FaceDisplayColor textColor;  // 文字颜色
    HI_U32 minFaceSize;          // 最小人脸尺寸
    HI_U32 maxFaceSize;          // 最大人脸尺寸
    HI_FLOAT minConfidence;      // 最小置信度阈值
} FaceDisplayConfig;

/* ========== 显示上下文结构 ========== */
typedef struct {
    FaceDisplayConfig config;    // 显示配置
    FaceDisplayStats stats;      // 统计信息
    FaceDisplayInfo faces[MAX_FACE_COUNT]; // 当前帧人脸信息
    HI_U32 faceCount;            // 当前人脸数量
    
    // OSD相关
    OsdSet* osdSet;              // OSD设置
    RGN_HANDLE osdRegions[OSD_REGION_COUNT]; // OSD区域句柄
    HI_BOOL osdInitialized;      // OSD是否已初始化
    
    // 线程控制
    pthread_mutex_t displayMutex; // 显示互斥锁
    HI_BOOL isRunning;           // 是否正在运行
} FaceDisplayContext;

/* ========== 函数声明 ========== */

/**
 * 初始化人脸显示模块
 * @param context 显示上下文
 * @param config 显示配置
 * @param modHnd 模块句柄
 * @param chnHnd 通道句柄
 * @return HI_SUCCESS 成功, 其他 失败
 */
HI_S32 FaceDisplayInit(FaceDisplayContext* context, const FaceDisplayConfig* config, 
                       HI_U32 modHnd, HI_U32 chnHnd);

/**
 * 销毁人脸显示模块
 * @param context 显示上下文
 * @return HI_SUCCESS 成功, 其他 失败
 */
HI_S32 FaceDisplayDeinit(FaceDisplayContext* context);

/**
 * 在视频帧上绘制人脸检测结果
 * @param context 显示上下文
 * @param frame 视频帧
 * @param faceBoxes 人脸检测结果
 * @param faceNum 人脸数量
 * @return HI_SUCCESS 成功, 其他 失败
 */
HI_S32 FaceDisplayDrawResults(FaceDisplayContext* context, VIDEO_FRAME_INFO_S* frame,
                              const FaceBox* faceBoxes, HI_U32 faceNum);

/**
 * 更新显示统计信息
 * @param context 显示上下文
 * @param faceNum 当前帧人脸数量
 */
HI_VOID FaceDisplayUpdateStats(FaceDisplayContext* context, HI_U32 faceNum);

/**
 * 在视频帧上绘制矩形框
 * @param frame 视频帧
 * @param x 起始X坐标
 * @param y 起始Y坐标  
 * @param width 宽度
 * @param height 高度
 * @param color 颜色
 * @param thickness 线条粗细
 * @return HI_SUCCESS 成功, 其他 失败
 */
HI_S32 FaceDisplayDrawRect(VIDEO_FRAME_INFO_S* frame, HI_U32 x, HI_U32 y, 
                          HI_U32 width, HI_U32 height, FaceDisplayColor color, HI_U32 thickness);

/**
 * 创建OSD文字区域
 * @param context 显示上下文
 * @param regionId 区域ID
 * @param text 文字内容
 * @param x X坐标
 * @param y Y坐标
 * @param color 颜色
 * @return HI_SUCCESS 成功, 其他 失败
 */
HI_S32 FaceDisplayCreateOSDRegion(FaceDisplayContext* context, HI_U32 regionId,
                                  const HI_CHAR* text, HI_U32 x, HI_U32 y, FaceDisplayColor color);

/**
 * 更新OSD统计信息显示
 * @param context 显示上下文
 * @return HI_SUCCESS 成功, 其他 失败
 */
HI_S32 FaceDisplayUpdateOSDStats(FaceDisplayContext* context);

/**
 * 获取默认显示配置
 * @param config 配置结构指针
 */
HI_VOID FaceDisplayGetDefaultConfig(FaceDisplayConfig* config);

/**
 * 设置显示配置
 * @param context 显示上下文
 * @param config 新配置
 * @return HI_SUCCESS 成功, 其他 失败
 */
HI_S32 FaceDisplaySetConfig(FaceDisplayContext* context, const FaceDisplayConfig* config);

/**
 * 打印显示统计信息
 * @param context 显示上下文
 */
HI_VOID FaceDisplayPrintStats(const FaceDisplayContext* context);

/**
 * 增强的人脸检测处理函数（集成显示功能）
 * @param frame 视频帧
 * @param faceDetectModel 人脸检测模型句柄
 * @param displayContext 显示上下文
 * @param voLayer VO层
 * @param voChn VO通道
 * @return HI_SUCCESS 成功, 其他 失败
 */
HI_S32 FaceDetectionProcessWithDisplay(VIDEO_FRAME_INFO_S* frame, uintptr_t faceDetectModel,
                                       FaceDisplayContext* displayContext, VO_LAYER voLayer, VO_CHN voChn);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* FACE_DISPLAY_ENHANCED_H */ 