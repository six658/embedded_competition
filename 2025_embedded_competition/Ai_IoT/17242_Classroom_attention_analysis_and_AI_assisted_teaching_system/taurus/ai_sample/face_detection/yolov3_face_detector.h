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

#ifndef YOLOV3_FACE_DETECTOR_H
#define YOLOV3_FACE_DETECTOR_H

#include "face_detection_types.h"
#include "sample_comm_nnie.h"
#include "ai_infer_process.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========== YOLOv3内部数据结构 ========== */

/**
 * @brief YOLOv3人脸检测器内部数据结构
 */
typedef struct {
    SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg;            // NNIE配置
    SAMPLE_SVP_NNIE_MODEL_S stModel;              // NNIE模型
    SAMPLE_SVP_NNIE_PARAM_S stNnieParam;          // NNIE参数
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S stSoftwareParam; // YOLOv3软件参数
    FaceDetectionConfig config;                   // 检测配置
    FaceDetectionStatus status;                   // 当前状态
    FaceDetectionStats stats;                     // 统计信息
    HI_U32 logLevel;                             // 日志级别
    HI_U64 lastInferenceTime;                    // 上次推理时间
} YOLOv3FaceDetector;

/* ========== YOLOv3内部函数 ========== */

/**
 * @brief 创建YOLOv3人脸检测器
 * @param modelPath 模型文件路径
 * @param config 检测配置
 * @return 检测器句柄，失败返回NULL
 */
YOLOv3FaceDetector* YOLOv3_CreateDetector(const char* modelPath, const FaceDetectionConfig* config);

/**
 * @brief 销毁YOLOv3人脸检测器
 * @param detector 检测器句柄
 */
void YOLOv3_DestroyDetector(YOLOv3FaceDetector* detector);

/**
 * @brief YOLOv3推理
 * @param detector 检测器句柄
 * @param inputFrame 输入帧
 * @param result 检测结果
 * @return 错误码
 */
FaceDetectionErrorCode YOLOv3_Inference(YOLOv3FaceDetector* detector,
                                        const VIDEO_FRAME_INFO_S* inputFrame,
                                        FaceDetectionResult* result);

/**
 * @brief 更新YOLOv3检测器配置
 * @param detector 检测器句柄
 * @param config 新配置
 * @return 错误码
 */
FaceDetectionErrorCode YOLOv3_UpdateConfig(YOLOv3FaceDetector* detector,
                                           const FaceDetectionConfig* config);

/* ========== YOLOv3后处理函数 ========== */

/**
 * @brief YOLOv3后处理：解析网络输出为检测结果
 * @param pstNnieParam NNIE参数
 * @param inputWidth 输入图像宽度
 * @param inputHeight 输入图像高度
 * @param config 检测配置
 * @param result 检测结果输出
 * @return 错误码
 */
FaceDetectionErrorCode YOLOv3_PostProcess(const SAMPLE_SVP_NNIE_PARAM_S* pstNnieParam,
                                          HI_U32 inputWidth,
                                          HI_U32 inputHeight,
                                          const FaceDetectionConfig* config,
                                          FaceDetectionResult* result);

/**
 * @brief 非极大值抑制(NMS)
 * @param faces 人脸数组
 * @param faceNum 人脸数量
 * @param nmsThresh NMS阈值
 * @param outputFaces 输出人脸数组
 * @param outputNum 输出人脸数量
 * @return 错误码
 */
FaceDetectionErrorCode YOLOv3_NonMaxSuppression(const FaceBox* faces,
                                                HI_U32 faceNum,
                                                HI_FLOAT nmsThresh,
                                                FaceBox* outputFaces,
                                                HI_U32* outputNum);

/**
 * @brief 计算两个边界框的IoU
 * @param box1 边界框1
 * @param box2 边界框2
 * @return IoU值
 */
HI_FLOAT YOLOv3_CalculateIoU(const FaceBox* box1, const FaceBox* box2);

/**
 * @brief 验证和修正人脸框
 * @param face 人脸框
 * @param imgWidth 图像宽度
 * @param imgHeight 图像高度
 * @param config 检测配置
 * @return HI_TRUE 有效，HI_FALSE 无效
 */
HI_BOOL YOLOv3_ValidateFaceBox(FaceBox* face,
                               HI_U32 imgWidth,
                               HI_U32 imgHeight,
                               const FaceDetectionConfig* config);

/* ========== 辅助函数 ========== */

/**
 * @brief 获取当前时间戳(毫秒)
 * @return 时间戳
 */
HI_U64 YOLOv3_GetTimestamp(void);

/**
 * @brief 更新统计信息
 * @param detector 检测器句柄
 * @param inferenceTime 推理时间(ms)
 * @param faceNum 检测到的人脸数量
 * @param success 是否成功
 */
void YOLOv3_UpdateStats(YOLOv3FaceDetector* detector,
                        HI_U32 inferenceTime,
                        HI_U32 faceNum,
                        HI_BOOL success);

/**
 * @brief 打印调试信息
 * @param detector 检测器句柄
 * @param level 日志级别
 * @param format 格式化字符串
 * @param ... 参数
 */
void YOLOv3_LogMessage(const YOLOv3FaceDetector* detector,
                       HI_U32 level,
                       const char* format, ...);

#ifdef __cplusplus
}
#endif

#endif // YOLOV3_FACE_DETECTOR_H 