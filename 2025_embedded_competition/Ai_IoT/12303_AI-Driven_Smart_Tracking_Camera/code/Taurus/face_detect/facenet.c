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

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"    // 包含FaceNet函数声明
#include "face_detect.h"         // 包含本模块的函数声明
#include "vgs_img.h"
#include "ive_img.h"
// #include "misc_util.h"        // 移除对misc_util.h的依赖
#include "hisignalling.h"
#include "sample_comm.h"
#include <termios.h>
#include <unistd.h>
#include <fcntl.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

/* 将CLIP宏定义移到文件开头 */
#ifndef CLIP
#define CLIP(x, min, max) ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))
#endif

#define FACE_FRM_WIDTH     640
#define FACE_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define DRAW_RETC_THICK    2


/* 人脸检测相关静态变量 */
static int biggestBoxIndex;
static IVE_IMAGE_S img;
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
static RectBox boxs[DETECT_OBJ_MAX] = {0};
static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};
static RectBox cnnBoxs[DETECT_OBJ_MAX] = {0};

/* UART通信句柄 - 改为extern声明，避免重复定义 */
extern int uartFd;  // 声明而不是定义

static void FaceDetectRectBoxTran(RectBox *pstBox, HI_U32 u32SrcWidth, HI_U32 u32SrcHeight, 
                                 HI_U32 u32DstWidth, HI_U32 u32DstHeight);

// ...已删除重复的GetBiggestFaceIndex定义...

static HI_S32 CopyVideoFrame(VIDEO_FRAME_INFO_S *pstSrc, VIDEO_FRAME_INFO_S *pstDst)
{
    if (pstSrc == NULL || pstDst == NULL) {
        printf("CopyVideoFrame: invalid parameters\n");
        return HI_FAILURE;
    }
    if (pstSrc->stVFrame.u32Width == 0 || pstSrc->stVFrame.u32Height == 0) {
        printf("CopyVideoFrame: invalid source frame size\n");
        return HI_FAILURE;
    }
    memcpy(&pstDst->stVFrame, &pstSrc->stVFrame, sizeof(VIDEO_FRAME_S));
    pstDst->u32PoolId = pstSrc->u32PoolId;
    return HI_SUCCESS;
}

// ...已删除重复的CopyVideoFrame定义...

// ...已删除重复的FrmToOrigImg定义...

/*
 * FaceNet专用的坐标转换函数 - 修正函数名保持一致
 */
static void FaceDetectRectBoxTran(RectBox *pstBox, HI_U32 u32SrcWidth, HI_U32 u32SrcHeight, 
                                 HI_U32 u32DstWidth, HI_U32 u32DstHeight)
{
    if (pstBox == NULL || u32SrcWidth == 0 || u32SrcHeight == 0 || 
        u32DstWidth == 0 || u32DstHeight == 0) {
        printf("FaceDetectRectBoxTran: invalid parameters\n");
        return;
    }

    /* 保存原始坐标用于调试 */
    int orig_xmin = pstBox->xmin, orig_ymin = pstBox->ymin;
    int orig_xmax = pstBox->xmax, orig_ymax = pstBox->ymax;

    /* 坐标比例转换 - 使用浮点数避免精度损失 */
    float scale_x = (float)u32DstWidth / (float)u32SrcWidth;
    float scale_y = (float)u32DstHeight / (float)u32SrcHeight;
    
    pstBox->xmin = (int)(pstBox->xmin * scale_x);
    pstBox->xmax = (int)(pstBox->xmax * scale_x);
    pstBox->ymin = (int)(pstBox->ymin * scale_y);
    pstBox->ymax = (int)(pstBox->ymax * scale_y);

    /* 边界检查和修正 - 确保检测框有效 */
    pstBox->xmin = CLIP(pstBox->xmin, 0, (int)u32DstWidth - 1);
    pstBox->ymin = CLIP(pstBox->ymin, 0, (int)u32DstHeight - 1);
    pstBox->xmax = CLIP(pstBox->xmax, pstBox->xmin + 1, (int)u32DstWidth - 1);
    pstBox->ymax = CLIP(pstBox->ymax, pstBox->ymin + 1, (int)u32DstHeight - 1);

    /* 确保检测框最小尺寸 */
    if (pstBox->xmax - pstBox->xmin < 2) {
        pstBox->xmax = pstBox->xmin + 2;
        if (pstBox->xmax >= (int)u32DstWidth) {
            pstBox->xmax = u32DstWidth - 1;
            pstBox->xmin = pstBox->xmax - 2;
        }
    }
    if (pstBox->ymax - pstBox->ymin < 2) {
        pstBox->ymax = pstBox->ymin + 2;
        if (pstBox->ymax >= (int)u32DstHeight) {
            pstBox->ymax = u32DstHeight - 1;
            pstBox->ymin = pstBox->ymax - 2;
        }
    }

    printf("FaceDetectRectBoxTran: (%d,%d,%d,%d) -> (%d,%d,%d,%d) scale(%.2f,%.2f)\n",
           orig_xmin, orig_ymin, orig_xmax, orig_ymax,
           pstBox->xmin, pstBox->ymin, pstBox->xmax, pstBox->ymax,
           scale_x, scale_y);
}

// ...已删除本地MppFrmDrawRects实现，直接调用外部接口...

static HI_S32 GetBiggestFaceIndex(RectBox boxs[], int detectNum)
{
    HI_S32 faceIndex = 0;
    HI_S32 biggestBoxIndex = faceIndex;
    HI_S32 biggestBoxWidth;
    HI_S32 biggestBoxHeight;
    HI_S32 biggestBoxArea;
    HI_S32 boxWidth;
    HI_S32 boxHeight;
    HI_S32 boxArea;
    
    if (detectNum <= 0 || boxs == NULL) {
        return -1;
    }
    
    biggestBoxWidth = boxs[faceIndex].xmax - boxs[faceIndex].xmin + 1;
    biggestBoxHeight = boxs[faceIndex].ymax - boxs[faceIndex].ymin + 1;
    biggestBoxArea = biggestBoxWidth * biggestBoxHeight;
    
    for (faceIndex = 1; faceIndex < detectNum; faceIndex++) {
        boxWidth = boxs[faceIndex].xmax - boxs[faceIndex].xmin + 1;
        boxHeight = boxs[faceIndex].ymax - boxs[faceIndex].ymin + 1;
        boxArea = boxWidth * boxHeight;
        if (biggestBoxArea < boxArea) {
            biggestBoxArea = boxArea;
            biggestBoxIndex = faceIndex;
        }
    }
    
    /* 重新计算最大人脸的尺寸 */
    biggestBoxWidth = boxs[biggestBoxIndex].xmax - boxs[biggestBoxIndex].xmin + 1;
    biggestBoxHeight = boxs[biggestBoxIndex].ymax - boxs[biggestBoxIndex].ymin + 1;
    
    /* 检查人脸尺寸是否合理 */
    if ((biggestBoxWidth <= 1) || (biggestBoxHeight <= 1)) {
        printf("GetBiggestFaceIndex: invalid face size %dx%d\n", 
               biggestBoxWidth, biggestBoxHeight);
        biggestBoxIndex = -1;
    }
    
    return biggestBoxIndex;
}

/*
 * 加载FaceNet人脸检测模型 - 统一接口
 */
HI_S32 FaceNetLoad(uintptr_t* model)
{
    HI_S32 ret = HI_SUCCESS;
    
    if (model == NULL) {
        printf("FaceNetLoad: model pointer is NULL\n");
        return HI_FAILURE;
    }
    
    printf("FaceNetLoad: Loading FaceNet model from: %s\n", MODEL_FILE_FACENET);
    
    /* 初始化人脸检测算法 */
    ret = FaceDetectInit();
    if (ret != HI_SUCCESS) {
        printf("FaceNetLoad: FaceDetectInit failed, ret:0x%x\n", ret);
        return ret;
    }
    
    /* 初始化UART通信 - 由face_detect.c中的UartOpenInit处理 */
    ret = (HI_S32)UartOpenInit();
    if (ret != HI_SUCCESS) {
        printf("UART open failed, continuing without UART\n");
    } else {
        printf("UART open success\n");
    }
    
    *model = 1; // 设置模型句柄
    printf("FaceNet model loaded successfully\n");
    return HI_SUCCESS;
}

/*
 * 卸载FaceNet人脸检测模型 - 统一接口
 */
HI_S32 FaceNetUnload(uintptr_t model)
{
    /* 关闭人脸检测算法 */
    FaceDetectExit();
    
    /* 关闭UART通信 - 调用face_detect.c中的关闭函数 */
    UartClose();
    
    printf("FaceNet model unloaded successfully\n");
    return HI_SUCCESS;
}

/*
 * FaceNet人脸检测计算 - 统一接口，保持视频通路完整性
 */
HI_S32 FaceNetCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    if (!srcFrm || !dstFrm) {
        printf("FaceNetCal: srcFrm or dstFrm is NULL\n");
        return HI_FAILURE;
    }
    if (CopyVideoFrame(srcFrm, dstFrm) != HI_SUCCESS) {
        printf("Copy video frame failed\n");
        return HI_FAILURE;
    }
    if (srcFrm->stVFrame.u32Width == 0 || srcFrm->stVFrame.u32Height == 0) {
        printf("FaceNetCal: invalid frame size %ux%u\n", srcFrm->stVFrame.u32Width, srcFrm->stVFrame.u32Height);
        return HI_SUCCESS;
    }
    if (FrmToOrigImg(srcFrm, &img) != 0) {
        printf("Convert frame to image failed\n");
        return HI_SUCCESS;
    }
    int objNum = FaceDetectCal(&img, objs);
    if (objNum <= 0) {
        printf("No face detected, video pass through\n");
        return HI_SUCCESS;
    }
    printf("Face detection success: %d faces detected\n", objNum);
    int validNum = 0;
    for (int i = 0; i < objNum && i < DETECT_OBJ_MAX; ++i) {
        RectBox *box = &objs[i].box;
        FaceDetectRectBoxTran(box, FACE_FRM_WIDTH, FACE_FRM_HEIGHT, dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        if (box->xmin >= 0 && box->ymin >= 0 && box->xmax > box->xmin && box->ymax > box->ymin &&
            box->xmax < (int)dstFrm->stVFrame.u32Width && box->ymax < (int)dstFrm->stVFrame.u32Height) {
            printf("Face[%d]: {%d,%d,%d,%d} score:%.3f\n", i, box->xmin, box->ymin, box->xmax, box->ymax, objs[i].score);
            boxs[validNum++] = *box;
        }
    }
    if (validNum == 0) return HI_SUCCESS;
    int biggestIdx = GetBiggestFaceIndex(boxs, validNum);
    printf("Biggest face index:%d, total faces:%d\n", biggestIdx, validNum);
    if (biggestIdx >= 0) {
        objBoxs[0] = boxs[biggestIdx];
        MppFrmDrawRects(dstFrm, objBoxs, 1, 0x00FF00, DRAW_RETC_THICK);
        int otherNum = 0;
        for (int i = 0; i < validNum; ++i) {
            if (i != biggestIdx) remainingBoxs[otherNum++] = boxs[i];
        }
        if (otherNum > 0)
            MppFrmDrawRects(dstFrm, remainingBoxs, otherNum, 0xFF0000, DRAW_RETC_THICK);
        char msg[128];
        snprintf(msg, sizeof(msg), "Face detected: count=%d, biggest=(%d,%d,%d,%d)\n",
                 validNum, objBoxs[0].xmin, objBoxs[0].ymin, objBoxs[0].xmax, objBoxs[0].ymax);
        UartSendMessage(msg);
    }
    return HI_SUCCESS;
}



/* 兼容性函数 - 保持与原接口的一致性 */
HI_S32 FaceNetDetectLoad(uintptr_t* model)
{
    return FaceNetLoad(model);
}

HI_S32 FaceNetDetectUnload(uintptr_t model)
{
    return FaceNetUnload(model);
}

HI_S32 FaceNetDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    return FaceNetCal(model, srcFrm, dstFrm);
}

/* 向后兼容的手势检测接口 */


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */