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

#ifndef FACE_DETECTION_TYPES_H
#define FACE_DETECTION_TYPES_H

#include "hi_comm_svp.h"
#include "sample_comm_nnie.h"

#ifdef __cplusplus
extern "C" {
#endif

/* ========== 基础常量定义 ========== */
#define FACE_DETECT_MAX_NUM         32      // 最大人脸检测数量
#define FACE_DETECT_CONF_THRESH     0.25f   // 人脸检测置信度阈值
#define FACE_DETECT_NMS_THRESH      0.02f   // NMS阈值
#define FACE_DETECT_MIN_SIZE        20      // 最小人脸尺寸
#define FACE_DETECT_MAX_SIZE        400     // 最大人脸尺寸

/* ========== YOLOv3模型相关常量 ========== */
#define YOLOV3_MODEL_WIDTH          416     // YOLOv3模型输入宽度
#define YOLOV3_MODEL_HEIGHT         416     // YOLOv3模型输入高度
#define YOLOV3_CLASS_NUM            1       // 人脸类别数（专门的人脸检测模型）
#define YOLOV3_ANCHOR_NUM           3       // 每个特征图的anchor数量
#define YOLOV3_SCALE_NUM            3       // 特征图尺度数量
#define YOLOV3_MAX_BBOX_NUM         25200   // 最大边界框数量

/* ========== 模型文件路径 ========== */
#define FACE_DETECTION_MODEL_PATH   "/userdata/models/yolov3_face.wk"

/* ========== 数据结构定义 ========== */

/**
 * @brief 人脸边界框信息
 */
typedef struct {
    HI_U32 x;           // 人脸左上角x坐标
    HI_U32 y;           // 人脸左上角y坐标  
    HI_U32 width;       // 人脸宽度
    HI_U32 height;      // 人脸高度
    HI_U32 confidence;  // 置信度分数 (0-100)
} FaceBox;

/**
 * @brief 人脸检测结果
 */
typedef struct {
    FaceBox faces[FACE_DETECT_MAX_NUM]; // 检测到的人脸数组
    HI_U32 faceNum;                     // 检测到的人脸数量
    HI_U32 imgWidth;                    // 原始图像宽度
    HI_U32 imgHeight;                   // 原始图像高度
    HI_U64 timestamp;                   // 检测时间戳
} FaceDetectionResult;

/**
 * @brief 人脸检测配置参数
 */
typedef struct {
    HI_FLOAT confThresh;    // 置信度阈值
    HI_FLOAT nmsThresh;     // NMS阈值
    HI_U32 minSize;         // 最小人脸尺寸
    HI_U32 maxSize;         // 最大人脸尺寸
    HI_U32 maxFaceNum;      // 最大检测人脸数量
    HI_BOOL enableNms;      // 是否启用NMS
} FaceDetectionConfig;

/**
 * @brief 人脸检测模型状态
 */
typedef enum {
    FACE_DETECT_STATUS_UNINITIALIZED = 0,  // 未初始化
    FACE_DETECT_STATUS_INITIALIZED,        // 已初始化
    FACE_DETECT_STATUS_RUNNING,            // 运行中
    FACE_DETECT_STATUS_ERROR               // 错误状态
} FaceDetectionStatus;

/**
 * @brief 人脸检测错误码
 */
typedef enum {
    FACE_DETECT_SUCCESS = 0,            // 成功
    FACE_DETECT_ERR_NULL_PTR,           // 空指针错误
    FACE_DETECT_ERR_INVALID_PARAM,      // 无效参数
    FACE_DETECT_ERR_MODEL_LOAD_FAIL,    // 模型加载失败
    FACE_DETECT_ERR_INFERENCE_FAIL,     // 推理失败
    FACE_DETECT_ERR_NO_MEMORY,          // 内存不足
    FACE_DETECT_ERR_UNKNOWN             // 未知错误
} FaceDetectionErrorCode;

/**
 * @brief 人脸检测统计信息
 */
typedef struct {
    HI_U32 totalInferences;     // 总推理次数
    HI_U32 successInferences;   // 成功推理次数
    HI_U32 totalFacesDetected;  // 总检测人脸数
    HI_U32 avgInferenceTime;    // 平均推理时间(ms)
    HI_U32 maxInferenceTime;    // 最大推理时间(ms)
    HI_U32 minInferenceTime;    // 最小推理时间(ms)
} FaceDetectionStats;

#ifdef __cplusplus
}
#endif

#endif // FACE_DETECTION_TYPES_H 