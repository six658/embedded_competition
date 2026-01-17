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

#ifndef FACE_DETECTION_API_H
#define FACE_DETECTION_API_H

#include "face_detection_types.h"
#include "hi_comm_video.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========== 核心API接口 ========== */

/**
 * @brief 初始化人脸检测模型
 * @param modelPath 模型文件路径
 * @param config 检测配置参数，可为NULL使用默认配置
 * @return 成功返回模型句柄，失败返回0
 */
uintptr_t FaceDetection_Init(const char* modelPath, const FaceDetectionConfig* config);

/**
 * @brief 销毁人脸检测模型
 * @param handle 模型句柄
 * @return FaceDetectionErrorCode 错误码
 */
FaceDetectionErrorCode FaceDetection_Destroy(uintptr_t handle);

/**
 * @brief 执行人脸检测
 * @param handle 模型句柄
 * @param inputFrame 输入视频帧
 * @param result 检测结果输出
 * @return FaceDetectionErrorCode 错误码
 */
FaceDetectionErrorCode FaceDetection_Inference(uintptr_t handle, 
                                              const VIDEO_FRAME_INFO_S* inputFrame,
                                              FaceDetectionResult* result);

/**
 * @brief 获取模型状态
 * @param handle 模型句柄
 * @return FaceDetectionStatus 模型状态
 */
FaceDetectionStatus FaceDetection_GetStatus(uintptr_t handle);

/**
 * @brief 更新检测配置
 * @param handle 模型句柄
 * @param config 新的配置参数
 * @return FaceDetectionErrorCode 错误码
 */
FaceDetectionErrorCode FaceDetection_UpdateConfig(uintptr_t handle, 
                                                  const FaceDetectionConfig* config);

/* ========== 工具函数 ========== */

/**
 * @brief 获取默认配置
 * @param config 配置结构体指针
 */
void FaceDetection_GetDefaultConfig(FaceDetectionConfig* config);

/**
 * @brief 验证配置参数
 * @param config 配置参数
 * @return HI_TRUE 有效，HI_FALSE 无效
 */
HI_BOOL FaceDetection_ValidateConfig(const FaceDetectionConfig* config);

/**
 * @brief 错误码转字符串
 * @param errorCode 错误码
 * @return 错误描述字符串
 */
const char* FaceDetection_ErrorToString(FaceDetectionErrorCode errorCode);

/**
 * @brief 状态转字符串
 * @param status 状态
 * @return 状态描述字符串
 */
const char* FaceDetection_StatusToString(FaceDetectionStatus status);

/* ========== 调试和统计功能 ========== */

/**
 * @brief 获取检测统计信息
 * @param handle 模型句柄
 * @param stats 统计信息输出
 * @return FaceDetectionErrorCode 错误码
 */
FaceDetectionErrorCode FaceDetection_GetStats(uintptr_t handle, FaceDetectionStats* stats);

/**
 * @brief 重置统计信息
 * @param handle 模型句柄
 * @return FaceDetectionErrorCode 错误码
 */
FaceDetectionErrorCode FaceDetection_ResetStats(uintptr_t handle);

/**
 * @brief 打印检测结果
 * @param result 检测结果
 * @param showDetails 是否显示详细信息
 */
void FaceDetection_PrintResult(const FaceDetectionResult* result, HI_BOOL showDetails);

/* ========== 高级功能 ========== */

/**
 * @brief 设置日志级别
 * @param level 日志级别 (0:关闭, 1:错误, 2:警告, 3:信息, 4:调试)
 */
void FaceDetection_SetLogLevel(HI_U32 level);

/**
 * @brief 执行模型自检
 * @param handle 模型句柄
 * @return FaceDetectionErrorCode 错误码
 */
FaceDetectionErrorCode FaceDetection_SelfCheck(uintptr_t handle);

#ifdef __cplusplus
}
#endif

#endif // FACE_DETECTION_API_H 