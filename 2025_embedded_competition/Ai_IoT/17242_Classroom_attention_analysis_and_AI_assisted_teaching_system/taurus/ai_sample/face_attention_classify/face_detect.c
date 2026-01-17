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
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <math.h>

#include "face_attention_classify.h"
#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "base_interface.h"
#include "vgs_img.h"
#include "osd_img.h"
#include "ai_infer_process.h"



/*
 * 初始化改进版YOLO3人脸检测模型（基于官方YOLOv3实现）
 * Initialize improved YOLO3 face detection model (based on official YOLOv3 implementation)
 */
HI_S32 FaceDetectInit(uintptr_t* model, const char* modelFile)
{
    SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg = NULL;
    HI_S32 ret;

    if (model == NULL || modelFile == NULL) {
        SAMPLE_PRT("Error: Input parameters cannot be NULL\n");
        return HI_FAILURE;
    }

    SAMPLE_PRT("Improved YOLOv3 Face detect init start, model file: %s\n", modelFile);

    // 使用改进版YOLOv3人脸检测模型创建（基于官方实现）
    ret = ImprovedYolo3FaceCreate((SAMPLE_SVP_NNIE_CFG_S**)&pstNnieCfg, modelFile);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: ImprovedYolo3FaceCreate failed, ret=%#x\n", ret);
        return ret;
    }

    *model = (uintptr_t)pstNnieCfg;
    SAMPLE_PRT("Improved YOLOv3 Face detect init success\n");

    return HI_SUCCESS;
}

/*
 * 去初始化改进版YOLOv3人脸检测模型
 * Deinitialize improved YOLOv3 face detection model
 */
HI_S32 FaceDetectDeinit(uintptr_t model)
{
    SAMPLE_SVP_NNIE_CFG_S *pstNnieCfg = (SAMPLE_SVP_NNIE_CFG_S*)model;

    if (pstNnieCfg == NULL) {
        SAMPLE_PRT("Error: Model is NULL\n");
        return HI_FAILURE;
    }

    SAMPLE_PRT("Improved YOLOv3 Face detect deinit start\n");

    // 销毁改进版YOLOv3模型
    ImprovedYolo3FaceDestory(pstNnieCfg);

    SAMPLE_PRT("Improved YOLOv3 Face detect deinit success\n");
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
 * 转换DetectObjInfo到FaceBox格式，包含坐标缩放和合理性验证，按置信度排序
 * Convert DetectObjInfo to FaceBox format with coordinate scaling and validity check, sorted by confidence
 */
static void ConvertDetectObjToFaceBox(const DetectObjInfo* detectObjs, HI_U32 detectNum,
                                    FaceBox* faceBoxes, HI_U32* faceNum,
                                    HI_U32 imgWidth, HI_U32 imgHeight)
{
    HI_U32 validCount = 0;
    FaceBox tempFaceBoxes[DETECT_OBJ_MAX]; // 临时存储
    
    // 计算缩放因子：从模型输入尺寸到原始图像尺寸
    float scaleX = (float)imgWidth / (float)YOLO3_FACE_WIDTH;
    float scaleY = (float)imgHeight / (float)YOLO3_FACE_HEIGHT;
    
    for (HI_U32 i = 0; i < detectNum && validCount < DETECT_OBJ_MAX && validCount < 5; i++) {
        // 只处理人脸类别（假设cls=1表示人脸），限制最多处理5个候选
        // 使用更低的置信度阈值以提高检测敏感度
        if (detectObjs[i].cls == 1 && detectObjs[i].score >= 0.15f) {  // 直接使用0.15f而非YOLO3_FACE_CONF_THRESH
            const RectBox* box = &detectObjs[i].box;
            
            // 检查模型输出坐标的基本有效性
            HI_S32 boxWidth = box->xmax - box->xmin;
            HI_S32 boxHeight = box->ymax - box->ymin;
            
            // 严格的坐标验证：确保在模型输入范围内且有合理的尺寸
            if (box->xmin >= 0 && box->ymin >= 0 && 
                box->xmax > box->xmin && box->ymax > box->ymin &&
                box->xmax <= YOLO3_FACE_WIDTH && box->ymax <= YOLO3_FACE_HEIGHT &&
                boxWidth >= 10 && boxHeight >= 10 &&  // 最小尺寸检查
                boxWidth <= 300 && boxHeight <= 300 && // 最大尺寸检查  
                (float)boxWidth / (float)boxHeight >= 0.3f && 
                (float)boxWidth / (float)boxHeight <= 3.0f) {  // 宽高比检查
                
                // 将坐标从模型输入尺寸缩放到原始图像尺寸
                HI_U32 scaledX = (HI_U32)(box->xmin * scaleX);
                HI_U32 scaledY = (HI_U32)(box->ymin * scaleY);
                HI_U32 scaledWidth = (HI_U32)((box->xmax - box->xmin) * scaleX);
                HI_U32 scaledHeight = (HI_U32)((box->ymax - box->ymin) * scaleY);
                
                // 边界检查：确保缩放后的坐标在原始图像范围内
                if (scaledX + scaledWidth > imgWidth) {
                    scaledWidth = imgWidth - scaledX;
                }
                if (scaledY + scaledHeight > imgHeight) {
                    scaledHeight = imgHeight - scaledY;
                }
                
                // 人脸框合理性检查
                float aspectRatio = (float)scaledWidth / (float)scaledHeight;
                HI_U32 minSize = 20; // 降低最小人脸尺寸要求
                HI_U32 maxSize = 400; // 放宽最大人脸尺寸  
                HI_U32 borderMargin = 5; // 减少边界余量
                HI_U32 minArea = 500; // 降低最小面积要求
                HI_U32 maxArea = imgWidth * imgHeight / 4; // 放宽最大面积到图像1/4
                
                // 放宽验证人脸框合理性
                if (scaledWidth >= minSize && scaledHeight >= minSize &&         // 最小尺寸
                    scaledWidth <= maxSize && scaledHeight <= maxSize &&         // 最大尺寸
                    aspectRatio >= 0.5f && aspectRatio <= 2.0f &&               // 放宽宽高比(0.5-2.0)
                    scaledX >= borderMargin && scaledY >= borderMargin &&        // 避免贴左上边界
                    scaledX + scaledWidth <= imgWidth - borderMargin &&          // 避免贴右边界
                    scaledY + scaledHeight <= imgHeight - borderMargin &&        // 避免贴下边界
                    scaledWidth * scaledHeight >= minArea &&                     // 最小面积要求
                    scaledWidth * scaledHeight <= maxArea) {                     // 移除位置合理性检查，简化条件
                    
                    tempFaceBoxes[validCount].x = scaledX;
                    tempFaceBoxes[validCount].y = scaledY;
                    tempFaceBoxes[validCount].width = scaledWidth;
                    tempFaceBoxes[validCount].height = scaledHeight;
                    tempFaceBoxes[validCount].confidence = (HI_U32)(detectObjs[i].score * 100);
                    
                    validCount++;
                }
            }
        }
    }
    
    // 按置信度从高到低排序（冒泡排序）
    for (HI_U32 i = 0; i < validCount - 1; i++) {
        for (HI_U32 j = 0; j < validCount - 1 - i; j++) {
            if (tempFaceBoxes[j].confidence < tempFaceBoxes[j + 1].confidence) {
                FaceBox temp = tempFaceBoxes[j];
                tempFaceBoxes[j] = tempFaceBoxes[j + 1];
                tempFaceBoxes[j + 1] = temp;
            }
        }
    }
    
    // 复制排序后的结果
    for (HI_U32 i = 0; i < validCount; i++) {
        faceBoxes[i] = tempFaceBoxes[i];
    }
    
    *faceNum = validCount;
}

/*
 * 改进版YOLOv3人脸检测推理（使用官方后处理算法）
 * Improved YOLOv3 face detection inference (using official post-processing algorithm)
 */
HI_S32 FaceDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S* srcFrm, 
    VIDEO_FRAME_INFO_S* dstFrm, FaceBox* faceBoxes, HI_U32* faceNum)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    IVE_IMAGE_S img;
    VIDEO_FRAME_INFO_S resizeFrm;
    HI_S32 ret;
    HI_BOOL bResizeFrmValid = HI_FALSE;  // 标记resizeFrm是否有效

    if (self == NULL || srcFrm == NULL || faceBoxes == NULL || faceNum == NULL) {
        SAMPLE_PRT("Error: Input parameters cannot be NULL\n");
        return HI_FAILURE;
    }

    *faceNum = 0; // 初始化检测到的人脸数量为0

    // 检查信号状态，如果收到退出信号立即返回
    extern HI_BOOL g_bSignalReceived;
    if (g_bSignalReceived == HI_TRUE) {
        SAMPLE_PRT("Signal received, aborting face detection\n");
        return HI_FAILURE;
    }

    SAMPLE_PRT("Starting improved YOLOv3 face detection with official post-processing\n");

    // 将帧大小调整为YOLOv3输入尺寸
    ret = MppFrmResize(srcFrm, &resizeFrm, YOLO3_FACE_WIDTH, YOLO3_FACE_HEIGHT);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: MppFrmResize failed, ret=%#x\n", ret);
        return ret;
    }
    bResizeFrmValid = HI_TRUE;  // 标记resizeFrm已分配

    // 将帧转换为IVE图像
    ret = FrmToOrigImg(&resizeFrm, &img);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: FrmToOrigImg failed, ret=%#x\n", ret);
        goto CLEANUP_AND_EXIT;
    }

    // 执行YOLOv3推理前再次检查信号状态
    if (g_bSignalReceived == HI_TRUE) {
        SAMPLE_PRT("Signal received during processing, aborting\n");
        ret = HI_FAILURE;
        goto CLEANUP_AND_EXIT;
    }

    // 执行改进版YOLOv3推理（使用官方后处理）
    ret = ImprovedYolo3FaceCalImg(self, &img, faceBoxes, DETECT_OBJ_MAX, faceNum, 
                                 srcFrm->stVFrame.u32Width, srcFrm->stVFrame.u32Height);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error: ImprovedYolo3FaceCalImg failed, ret=%#x\n", ret);
        goto CLEANUP_AND_EXIT;
    }
    
    SAMPLE_PRT("Success: Improved YOLOv3 face detection detected %u faces\n", *faceNum);
    
    // 立即释放resizeFrm内存
    if (bResizeFrmValid) {
        MppFrmDestroy(&resizeFrm);
        bResizeFrmValid = HI_FALSE;
    }

    // 如果需要显示检测结果，在dstFrm上绘制边界框
    if (dstFrm != NULL && *faceNum > 0) {
        RectBox rectBoxes[DETECT_OBJ_MAX];
        ConvertFaceBoxToRectBox(faceBoxes, *faceNum, rectBoxes);
        
        // 绘制前两个置信度最高的人脸框
        HI_U32 boxesToDraw = (*faceNum > 2) ? 2 : *faceNum;  // 最多绘制2个框
        
        for (HI_U32 i = 0; i < boxesToDraw; i++) {
            HI_U32 color;
            if (i == 0) {
                color = RGB888_GREEN;  // 置信度最高的框用绿色
                SAMPLE_PRT("Drawing highest confidence face box (%.1f%%) at (%u,%u) size=%ux%u\n",
                          faceBoxes[i].confidence / 10.0f, faceBoxes[i].x, faceBoxes[i].y,
                          faceBoxes[i].width, faceBoxes[i].height);
            } else {
                color = RGB888_BLUE;   // 第二高置信度的框用蓝色
                SAMPLE_PRT("Drawing second highest confidence face box (%.1f%%) at (%u,%u) size=%ux%u\n",
                          faceBoxes[i].confidence / 10.0f, faceBoxes[i].x, faceBoxes[i].y,
                          faceBoxes[i].width, faceBoxes[i].height);
            }
            
            HI_S32 drawRet = MppFrmDrawRects(dstFrm, &rectBoxes[i], 1, color, DRAW_RETC_THICK);
            if (drawRet != HI_SUCCESS) {
                SAMPLE_PRT("ERROR: Failed to draw face box %u, ret=%#x\n", i, drawRet);
            }
        }
    }

    return HI_SUCCESS;

CLEANUP_AND_EXIT:
    // 统一的错误处理和资源清理
    if (bResizeFrmValid) {
        MppFrmDestroy(&resizeFrm);
        SAMPLE_PRT("Cleaned up resizeFrm in error path\n");
    }
    return ret;
} 