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

#ifndef FACE_ATTENTION_CLASSIFY_H
#define FACE_ATTENTION_CLASSIFY_H

#include "hi_comm_svp.h"
#include "sample_comm_nnie.h"
#include "ai_infer_process.h"
#include "face_detection_types.h"

#if __cplusplus
extern "C" {
#endif

#define DETECT_OBJ_MAX    32
#define RET_NUM_MAX      8
#define SCORE_MAX        4096 
#define FRM_WIDTH        224   // ResNet18 input width
#define FRM_HEIGHT       224   // ResNet18 input height  
#define NORM_BUF_SIZE    256   // normal buf size
#define RGB888_RED       ((uint32_t)0xFF0000)  // 红色
#define RGB888_GREEN     ((uint32_t)0x00FF00)  // 绿色  
#define RGB888_BLUE      ((uint32_t)0x0000FF)  // 蓝色
#define RGB888_YELLOW    ((uint32_t)0xFFFF00)  // 黄色
#define RGB888_CYAN      ((uint32_t)0x00FFFF)  // 青色
#define RGB888_MAGENTA   ((uint32_t)0xFF00FF)  // 洋红色
#define DRAW_RETC_THICK  2                     // 绘制线条的粗细
#define MODEL_FILE_PATH  "/userdata/models/resnet18_cbam.wk"
#define YOLOV3_MODEL_PATH "/userdata/models/yolov3_face.wk"  // YOLOv3人脸检测模型路径

/* FaceBox 已在 face_detection_types.h 中定义 */

/*
 * 人脸注意力分类结果信息
 * Face attention classification result information
 */
typedef struct {
    uint32_t emotion_class;    // 情感分类: 0-neutral, 1-happiness, 2-sadness, 3-surprise, 4-fear, 5-disgust, 6-anger
    uint32_t attention_score;  // 注意力分数 0-100
    uint32_t confidence;       // 置信度分数 0-100
} FaceAttentionInfo;

/*
 * 初始化YOLOv3人脸检测模型
 * Initialize YOLOv3 face detection model
 */
HI_S32 FaceDetectInit(uintptr_t* model, const char* modelFile);

/*
 * 去初始化YOLOv3人脸检测模型
 * Deinitialize YOLOv3 face detection model
 */
HI_S32 FaceDetectDeinit(uintptr_t model);

/*
 * YOLOv3人脸检测推理
 * YOLOv3 face detection inference
 */
HI_S32 FaceDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S* srcFrm, 
    VIDEO_FRAME_INFO_S* dstFrm, FaceBox* faceBoxes, HI_U32* faceNum);

/*
 * 初始化ResNet18 CBAM人脸注意力分类模型
 * Initialize ResNet18 CBAM face attention classification model
 */
HI_S32 FaceAttentionClassifyInit(uintptr_t* model, const char* modelFile);

/*
 * 去初始化ResNet18 CBAM人脸注意力分类模型
 * Deinitialize ResNet18 CBAM face attention classification model
 */
HI_S32 FaceAttentionClassifyDeinit(uintptr_t model);

/*
 * ResNet18 CBAM人脸注意力分类推理
 * ResNet18 CBAM face attention classification inference
 */
HI_S32 FaceAttentionClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, 
    VIDEO_FRAME_INFO_S *resFrm, FaceAttentionInfo *result);

/*
 * 从推理结果中提取人脸注意力信息
 * Extract face attention information from inference result
 */
HI_S32 FaceAttentionExtractResult(const HI_FLOAT *output, HI_U32 outputSize, 
    FaceAttentionInfo *result);

/*
 * 预处理人脸图像用于ResNet18 CBAM推理
 * Preprocess face image for ResNet18 CBAM inference
 */
HI_S32 FaceAttentionPreprocess(const IVE_IMAGE_S *srcImg, IVE_IMAGE_S *dstImg);

// 对外暴露情感类别标签数组，供其它模块打印显示
extern const char* g_emotionLabels[];

#ifdef __cplusplus
}
#endif
#endif 