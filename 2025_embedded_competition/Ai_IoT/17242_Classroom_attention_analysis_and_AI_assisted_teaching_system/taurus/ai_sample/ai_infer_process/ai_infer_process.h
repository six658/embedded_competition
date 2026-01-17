/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef AI_INFER_PROCESS_H
#define AI_INFER_PROCESS_H

#include <stdint.h>
#include "sample_comm_nnie.h"
#include "face_detection_types.h"

#if __cplusplus
extern "C" {
#endif

#define HI_PER_BASE         100
#define HI_OVEN_BASE        2 // Even base

/*
 * YOLOv3人脸检测配置常量
 * YOLOv3 face detection configuration constants
 */
#define YOLO3_FACE_WIDTH          416
#define YOLO3_FACE_HEIGHT         416
#define YOLO3_FACE_CONF_THRESH    0.3f   // 统一置信度阈值
#define YOLO3_FACE_NMS_THRESH     0.4f   // NMS阈值
#define YOLO3_FACE_MAX_DETECTIONS 32     // 最大检测数量
#define YOLO3_FACE_SCALE_NUM      3      // YOLOv3检测尺度数量

/*
 * 通用检测对象最大数量
 * Maximum number of detected objects
 */
#define DETECT_OBJ_MAX            32

/*
 * 矩形框坐标定义
 * Definition of rectangular box coordinates
 */
typedef struct RectBox {
    int xmin;
    int xmax;
    int ymin;
    int ymax;
} RectBox;

/*
 * 识别的结果信息
 * Recognized number information
 */
typedef struct RecogNumInfo {
    uint32_t num; // Recognized numeric value, 0~9
    uint32_t score; // The credibility score of a number, the value range of which is defined by a specific model
} RecogNumInfo;

/*
 * 与插件有关的信息
 * Plug related information
 */
typedef struct AiPlugLib {
    int width;
    int height;
    uintptr_t model;
} AiPlugLib;

/*
 * 检测对象信息
 * Information of detected objects
 */
typedef struct DetectObjInfo {
    int cls; // The category of the object, an integer> 0
    RectBox box; // The rectangular area of the object (pixels)
    float score; // Object's credibility score
} DetectObjInfo;

/*
 * 销毁CNN模型
 * Destroy CNN model
 */
void CnnDestroy(SAMPLE_SVP_NNIE_CFG_S *self);

/*
 * 基于模型文件创建CNN模型
 * Create CNN model based mode file
 */
int CnnCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile);

/*
 * 对一帧图像进行推理
 * Calculate a frame of image
 */
int CnnCalImg(SAMPLE_SVP_NNIE_CFG_S* self,
    const IVE_IMAGE_S *img, RecogNumInfo resBuf[], int resSize, int* resLen);

/*
 * 函数：基于模型文件创建Yolov2模型
 * function : Creat Yolov2 model basad mode file
 */
int Yolo2Create(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile);

/*
 * 销毁Yolov2模型
 * Destroy Yolov2 model
 */
void Yolo2Destory(SAMPLE_SVP_NNIE_CFG_S *self);

/*
 * 对一帧yuv图片进行推理
 * Calculation yuv image
 */
int Yolo2CalImg(SAMPLE_SVP_NNIE_CFG_S* self,
    const IVE_IMAGE_S *img, DetectObjInfo resBuf[], int resSize, int* resLen);

/*
 * 创建YOLOv3人脸检测模型
 * Create YOLOv3 face detection model
 */
int Yolo3FaceCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile);

/*
 * 销毁YOLOv3人脸检测模型
 * Destroy YOLOv3 face detection model
 */
void Yolo3FaceDestory(SAMPLE_SVP_NNIE_CFG_S *self);

/*
 * YOLOv3人脸检测推理
 * YOLOv3 face detection inference
 */
int Yolo3FaceCalImg(SAMPLE_SVP_NNIE_CFG_S* self,
    const IVE_IMAGE_S *img, DetectObjInfo resBuf[], int resSize, int* resLen);

/*
 * 创建改进版YOLOv3人脸检测模型（基于官方实现）
 * Create improved YOLOv3 face detection model (based on official implementation)
 */
int ImprovedYolo3FaceCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char* modelFile);

/*
 * 销毁改进版YOLOv3人脸检测模型
 * Destroy improved YOLOv3 face detection model
 */
void ImprovedYolo3FaceDestory(SAMPLE_SVP_NNIE_CFG_S *self);

/*
 * 改进版YOLOv3人脸检测推理（直接返回FaceBox结果）
 * Improved YOLOv3 face detection inference (directly returns FaceBox results)
 */
HI_S32 ImprovedYolo3FaceCalImg(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    IVE_IMAGE_S *pstSrc, FaceBox* faceBoxes, HI_U32* faceNum, HI_U32 imgWidth, HI_U32 imgHeight);

/*
 * YOLOv3专用结果处理函数
 * YOLOv3 dedicated result processing function
 */
HI_S32 Yolo3FaceGetResult(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam);

/*
 * YOLOv3多尺度结果合并函数
 * YOLOv3 multi-scale result fusion function
 */
void Yolo3FaceFetchResultsMultiScale(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftwareParam,
    DetectObjInfo resBuf[], int resSize, int* resLen);

#ifdef __cplusplus
}
#endif
#endif
