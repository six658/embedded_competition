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

/*
 * 该文件提供了基于yolov2的手部检测以及基于resnet18的手势识别，属于两个wk串行推理。
 * 该文件提供了手部检测和手势识别的模型加载、模型卸载、模型推理以及AI flag业务处理的API接口。
 * 若一帧图像中出现多个手，我们通过算法将最大手作为目标手送分类网进行推理，
 * 并将目标手标记为绿色，其他手标记为红色。
 *
 * This file provides gesture detection based on yolov2 and gesture recognition based on resnet18,
 * which belongs to two wk serial inferences. This file provides API interfaces for model loading,
 * model unloading, model reasoning, and AI flag business processing for gesture detection
 * and gesture recognition. If there are multiple gestures in one frame of image,
 * we use the algorithm to use the largest gesture as the target gesture for inference,
 * and mark the target gesture as green and the other gestures as red.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "yolov2_falldown_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define FALLDOWN_FRM_WIDTH     640
#define FALLDOWN_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    8    // Draw the width of the line
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224
#define MODEL_FILE_GESTURE    "/userdata/models/falldown_detect/gesture_classify_inst.wk"  // darknet framework wk model

static int biggestBoxIndex;
static IVE_IMAGE_S img;
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
static RectBox boxs[DETECT_OBJ_MAX] = {0};
static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};
static RectBox cnnBoxs[DETECT_OBJ_MAX] = {0}; // Store the results of the classification network
static RecogNumInfo numInfo[RET_NUM_MAX] = {0};
static IVE_IMAGE_S imgIn;
static IVE_IMAGE_S imgDst;
static VIDEO_FRAME_INFO_S frmIn;
static VIDEO_FRAME_INFO_S frmDst;
int uartFd = 0;

/*
 * 加载人体检测和姿势分类模型
 * Load human body and gesture detect and classify model
 */
HI_S32 Yolo2FalldownDetectResnetClassifyLoad(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;

    ret = CnnCreate(&self, MODEL_FILE_GESTURE);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    FalldownDetectInit(); // Initialize the falldown detection model
    SAMPLE_PRT("Load falldown detect clasify model success\n");
    /*
     * Uart串口初始化
     * Uart open init
     */
    uartFd = UartOpenInit();
    if (uartFd < 0) {
        printf("uart1 open failed\r\n");
    } else {
        printf("uart1 open successed\r\n");
    }
    return ret;
}

/*
 * 卸载人体检测和姿势分类模型
 * Unload gesture detect and classify model
 */
HI_S32 Yolo2FalldownDetectResnetClassifyUnload(uintptr_t model)
{
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    FalldownDetectExit(); // Uninitialize the gesture detection model
    close(uartFd);
    SAMPLE_PRT("Unload falldown detect clasify model success\n");

    return 0;
}

/*
 * 获得最大的人
 * Get the maximum gesture
 */
static HI_S32 GetBiggestGestureIndex(RectBox boxs[], int detectNum)
{
    HI_S32 gestureIndex = 0;
    HI_S32 biggestBoxIndex = gestureIndex;
    HI_S32 biggestBoxWidth = boxs[gestureIndex].xmax - boxs[gestureIndex].xmin + 1;
    HI_S32 biggestBoxHeight = boxs[gestureIndex].ymax - boxs[gestureIndex].ymin + 1;
    HI_S32 biggestBoxArea = biggestBoxWidth * biggestBoxHeight;

    for (gestureIndex = 1; gestureIndex < detectNum; gestureIndex++) {
        HI_S32 boxWidth = boxs[gestureIndex].xmax - boxs[gestureIndex].xmin + 1;
        HI_S32 boxHeight = boxs[gestureIndex].ymax - boxs[gestureIndex].ymin + 1;
        HI_S32 boxArea = boxWidth * boxHeight;
        if (biggestBoxArea < boxArea) {
            biggestBoxArea = boxArea;
            biggestBoxIndex = gestureIndex;
        }
        biggestBoxWidth = boxs[biggestBoxIndex].xmax - boxs[biggestBoxIndex].xmin + 1;
        biggestBoxHeight = boxs[biggestBoxIndex].ymax - boxs[biggestBoxIndex].ymin + 1;
    }

    if ((biggestBoxWidth == 1) || (biggestBoxHeight == 1) || (detectNum == 0)) {
        biggestBoxIndex = -1;
    }

    return biggestBoxIndex;
}

/*
 * 姿态识别信息
 * Gesture gesture recognition info
 */
// static void FalldownDetectFlag(const RecogNumInfo resBuf)
// {
//     HI_CHAR *gestureName = NULL;
//     switch (resBuf.num) {
//         case 0u:
//             gestureName = "gesture bending";
//             UartSendRead(uartFd, BendingGesture); // 弯腰姿势
//             SAMPLE_PRT("----gesture name----:%s\n", gestureName);
//             break;
//         case 1u:
//             gestureName = "gesture up";
//             UartSendRead(uartFd, UpGesture); // 站立姿势
//             SAMPLE_PRT("----gesture name----:%s\n", gestureName);
//             break;
//         case 2u:
//             gestureName = "gesture down";
//             UartSendRead(uartFd, DownGesture); // 躺倒姿势
//             SAMPLE_PRT("----gesture name----:%s\n", gestureName);
//             break;
//         default:
//             gestureName = "gesture others";
//             UartSendRead(uartFd, InvalidGesture); // 无效值
//             SAMPLE_PRT("----gesture name----:%s\n", gestureName);
//             break;
//     }
//     SAMPLE_PRT("body gesture success\n");
// }
static void FalldownDetectFlag(const RecogNumInfo resBuf)
{
    HI_CHAR *gestureName = NULL;
    float aspectRatio = (float)(objBoxs[0].ymax - objBoxs[0].ymin) / (objBoxs[0].xmax - objBoxs[0].xmin);

    if (resBuf.num == 0 && aspectRatio >= 0.0 && aspectRatio <= 4.0) {
        gestureName = "gesture bending";
        UartSendRead(uartFd, BendingGesture);
        SAMPLE_PRT("----gesture name----:%s\n", gestureName);
    } else if (resBuf.num == 1 && aspectRatio > 2.0 ) {
        gestureName = "gesture up";
        UartSendRead(uartFd, UpGesture);
        SAMPLE_PRT("----gesture name----:%s\n", gestureName);
    } else if (resBuf.num == 2 && aspectRatio < 2.25) {
        gestureName = "gesture down";
        UartSendRead(uartFd, DownGesture);
        SAMPLE_PRT("----gesture name----:%s\n", gestureName);
    } else {
        gestureName = "gesture others";
        UartSendRead(uartFd, InvalidGesture);
        SAMPLE_PRT("----gesture name----:%s\n", gestureName);
    }

    SAMPLE_PRT("body gesture success\n");
}


/*
 * 人体检测和姿势分类推理
 * Gesture detect and classify calculation
 */
HI_S32 Yolo2FalldownDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;

    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "body detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

    objNum = FalldownDetectCal(&img, objs); // Send IMG to the detection net for reasoning
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, FALLDOWN_FRM_WIDTH, FALLDOWN_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        SAMPLE_PRT("yolo2_out: {%d, %d, %d, %d}\n", box->xmin, box->ymin, box->xmax, box->ymax);
        boxs[i] = *box;
    }
    biggestBoxIndex = GetBiggestGestureIndex(boxs, objNum);
    SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    if (biggestBoxIndex >= 0) {
        objBoxs[0] = boxs[biggestBoxIndex];
        MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_GREEN, DRAW_RETC_THICK); // Target gesture objnum is equal to 1

        for (int j = 0; (j < objNum) && (objNum > 1); j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = boxs[j];
                /*
                 * 其他手objnum等于objnum -1
                 * Others gesture objnum is equal to objnum -1
                 */
                MppFrmDrawRects(dstFrm, remainingBoxs, objNum - 1, RGB888_RED, DRAW_RETC_THICK);
            }
        }

        /*
         * 裁剪出来的图像通过预处理送分类网进行推理
         * The cropped image is preprocessed and sent to the classification network for inference
         */
        ret = ImgYuvCrop(&img, &imgIn, &cnnBoxs[biggestBoxIndex]);
        SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "ImgYuvCrop FAIL, ret=%#x\n", ret);

        if ((imgIn.u32Width >= WIDTH_LIMIT) && (imgIn.u32Height >= HEIGHT_LIMIT)) {
            COMPRESS_MODE_E enCompressMode = srcFrm->stVFrame.enCompressMode;
            ret = OrigImgToFrm(&imgIn, &frmIn);
            frmIn.stVFrame.enCompressMode = enCompressMode;
            SAMPLE_PRT("crop u32Width = %d, img.u32Height = %d\n", imgIn.u32Width, imgIn.u32Height);
            ret = MppFrmResize(&frmIn, &frmDst, IMAGE_WIDTH, IMAGE_HEIGHT);
            ret = FrmToOrigImg(&frmDst, &imgDst);
            ret = CnnCalImg(self,  &imgDst, numInfo, sizeof(numInfo) / sizeof((numInfo)[0]), &resLen);
            SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "CnnCalImg FAIL, ret=%#x\n", ret);
            HI_ASSERT(resLen <= sizeof(numInfo) / sizeof(numInfo[0]));
            FalldownDetectFlag(numInfo[0]);
            MppFrmDestroy(&frmDst);
        }
        IveImgDestroy(&imgIn);
    }

    return ret;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
