#ifndef __FACE_DETECTION_IMPL_H__
#define __FACE_DETECTION_IMPL_H__

#include "face_detection_api.h"
#include "face_detection_types.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

/* ========== 工具函数声明 ========== */

/**
 * 获取默认配置
 * Get default configuration
 */
void FaceDetection_GetDefaultConfig(FaceDetectionConfig* config);

/**
 * 验证配置参数
 * Validate configuration parameters
 */
HI_BOOL FaceDetection_ValidateConfig(const FaceDetectionConfig* config);

/**
 * 错误码转字符串
 * Convert error code to string
 */
const char* FaceDetection_ErrorToString(FaceDetectionErrorCode errorCode);

/**
 * 状态转字符串
 * Convert status to string
 */
const char* FaceDetection_StatusToString(FaceDetectionStatus status);

/**
 * 设置日志级别
 * Set log level
 */
void FaceDetection_SetLogLevel(HI_U32 level);

/* ========== 核心API函数声明 ========== */

/**
 * 初始化人脸检测器
 * Initialize face detector
 */
uintptr_t FaceDetection_Init(const char* modelPath, const FaceDetectionConfig* config);

/**
 * 销毁人脸检测器
 * Destroy face detector
 */
FaceDetectionErrorCode FaceDetection_Destroy(uintptr_t handle);

/**
 * 执行人脸检测推理
 * Perform face detection inference
 */
FaceDetectionErrorCode FaceDetection_Inference(uintptr_t handle, 
                                              const VIDEO_FRAME_INFO_S* inputFrame,
                                              FaceDetectionResult* result);

/**
 * 获取检测器状态
 * Get detector status
 */
FaceDetectionStatus FaceDetection_GetStatus(uintptr_t handle);

/**
 * 更新配置
 * Update configuration
 */
FaceDetectionErrorCode FaceDetection_UpdateConfig(uintptr_t handle, 
                                                  const FaceDetectionConfig* config);

/**
 * 获取统计信息
 * Get statistics
 */
FaceDetectionErrorCode FaceDetection_GetStats(uintptr_t handle, FaceDetectionStats* stats);

/**
 * 重置统计信息
 * Reset statistics
 */
FaceDetectionErrorCode FaceDetection_ResetStats(uintptr_t handle);

/**
 * 打印检测结果
 * Print detection result
 */
void FaceDetection_PrintResult(const FaceDetectionResult* result, HI_BOOL showDetails);

/**
 * 自检函数
 * Self-check function
 */
FaceDetectionErrorCode FaceDetection_SelfCheck(uintptr_t handle);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* __FACE_DETECTION_IMPL_H__ */ 