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
#include <fcntl.h>
#include <termios.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "face_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
// #include "misc_util.h"        // 移除对misc_util.h的依赖
#include "hisignalling.h"
#include "sample_comm.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define FACE_FRM_WIDTH     640
#define FACE_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    2
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224
#define IMAGE_HEIGHT       224


/* CLIP宏定义 */
#ifndef CLIP
#define CLIP(x, min, max) ((x) < (min) ? (min) : ((x) > (max) ? (max) : (x)))
#endif


// Facenet全局模型句柄
static uintptr_t g_faceModel = 0;
int uartFd = 0;



// Facenet人脸检测主推理接口，类型安全，兼容真实推理与mock
HI_S32 FaceDetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[])
{
    int objNum = 0;
    int ret;
    if (srcYuv == NULL || resArr == NULL) {
        printf("FaceDetectCal: invalid parameters\n");
        return HI_FAILURE;
    }
    if (!g_faceModel) {
        printf("FaceDetectCal: model not initialized\n");
        return HI_FAILURE;
    }

    // 直接调用 Facenet 专用推理接口，类型安全
    ret = FaceNetCalImg((SAMPLE_SVP_NNIE_CFG_S*)g_faceModel, srcYuv, resArr, DETECT_OBJ_MAX, &objNum);
    if (ret < 0) {
        printf("FaceDetectCal: FaceNetCalImg failed, ret:%d\n", ret);
        return HI_FAILURE;
    }
    if (objNum > DETECT_OBJ_MAX) {
        printf("FaceDetectCal: objNum %d exceeds max %d, truncating\n", objNum, DETECT_OBJ_MAX);
        objNum = DETECT_OBJ_MAX;
    }
    printf("FaceDetectCal: detected %d faces\n", objNum);

    // ========== 后处理：最大人脸筛选与检测框绘制 ==========
    if (objNum > 0) {
        // 1. 找到最大人脸
        int biggestBoxIndex = 0;
        int biggestArea = 0;
        for (int i = 0; i < objNum; i++) {
            int w = resArr[i].box.xmax - resArr[i].box.xmin + 1;
            int h = resArr[i].box.ymax - resArr[i].box.ymin + 1;
            int area = w * h;
            if (area > biggestArea) {
                biggestArea = area;
                biggestBoxIndex = i;
            }
        }
        // 2. 绘制最大人脸为绿色，其余为红色
        RectBox objBoxs[DETECT_OBJ_MAX] = {0};
        RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};
        int num = 0;
        objBoxs[0] = resArr[biggestBoxIndex].box;
        // 假定有全局/外部 VIDEO_FRAME_INFO_S *dstFrm 可用，实际应由主流程传入
        // 这里只演示后处理逻辑，绘制接口需主流程配合
        // MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_GREEN, 8);
        for (int j = 0; (j < objNum) && (objNum > 1); j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = resArr[j].box;
            }
        }
        // if (num > 0) MppFrmDrawRects(dstFrm, remainingBoxs, num, RGB888_RED, 8);
        // 实际绘制需主流程传入dstFrm，建议在主流程调用本后处理逻辑
    }
    return objNum;
}



// Facenet模型加载
HI_S32 FaceDetectInit(void)
{
    HI_S32 ret = HI_SUCCESS;
    if (g_faceModel) {
        printf("FaceDetectInit: model already initialized\n");
        return HI_SUCCESS;
    }
    printf("FaceDetectInit: Loading FaceNet model from: %s\n", MODEL_FILE_FACENET);
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    ret = CnnCreate(&self, MODEL_FILE_FACENET);
    if (ret < 0 || self == NULL) {
        printf("FaceDetectInit: CnnCreate failed, ret:0x%x\n", ret);
        return HI_FAILURE;
    }
    g_faceModel = (uintptr_t)self;
    printf("FaceDetectInit: FaceNet model initialized successfully\n");
    return HI_SUCCESS;
}

// Facenet模型卸载
HI_S32 FaceDetectExit(void)
{
    if (!g_faceModel) {
        printf("FaceDetectExit: model not initialized\n");
        return HI_SUCCESS;
    }
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)g_faceModel);
    g_faceModel = 0;
    printf("FaceDetectExit: FaceNet model destroyed successfully\n");
    return HI_SUCCESS;
}

// 移除无用的g_faceModelLoaded相关代码（已全部切换为g_faceModel指针判断）


// (已废弃) 旧版g_faceModelLoaded相关代码已移除，全部用g_faceModel指针判断，见新版FaceDetectInit/FaceDetectExit实现。


// UART关闭函数
void UartClose(void)
{
    if (uartFd > 0) {
        close(uartFd);
        uartFd = 0;
        printf("UartClose: UART device closed\n");
    }
}

// UART发送消息函数
HI_S32 UartSendMessage(const char* message)
{
    if (message == NULL) {
        return HI_FAILURE;
    }
    if (uartFd > 0) {
        ssize_t written = write(uartFd, message, strlen(message));
        if (written > 0) {
            return HI_SUCCESS;
        } else {
            printf("UartSendMessage: write failed\n");
            return HI_FAILURE;
        }
    }
    printf("UART_SIM: %s", message);
    return HI_SUCCESS;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */