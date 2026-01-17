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
 * This file provides hand detection based on yolov2 and gesture recognition based on resnet18,
 * which belongs to two wk serial inferences. This file provides API interfaces for model loading,
 * model unloading, model reasoning, and AI flag business processing for hand detection
 * and gesture recognition. If there are multiple hands in one frame of image,
 * we use the algorithm to use the largest hand as the target hand for inference,
 * and mark the target hand as green and the other hands as red.
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <unistd.h> // For write()

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "yolov2_hand_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */



// 类别宏定义
#define CLASS_HELMET             0
#define CLASS_PERSON             1
#define CLASS_REFLECTIVE_CLOTHES 2
#define CLASS_OTHER_CLOTHES      3

// 状态宏定义
#define STATUS_HELMET             0x1
#define STATUS_PERSON             0x2
#define STATUS_REFLECTIVE_CLOTHES 0x3
#define STATUS_OTHER_CLOTHES      0x4

static HI_S32 SendHelmetStatus(int fd, HI_U8 status)
{
    HI_U8 sendBuf[4]; // AA 55 data FF, 4 bytes total
    sendBuf[0] = 0xAA; // Header 1
    sendBuf[1] = 0x55; // Header 2
    sendBuf[2] = status; // Data payload (1 byte)
    sendBuf[3] = 0xFF; // Tail



    // 发送数据
    ssize_t bytesWritten = write(fd, sendBuf, sizeof(sendBuf));
    if (bytesWritten != sizeof(sendBuf)) {
        SAMPLE_PRT("Uart send failed! Expected: %zu, Actual: %zd\n", sizeof(sendBuf), bytesWritten);
        return HI_FAILURE;
    }
    SAMPLE_PRT("Uart send success! Sent %zd bytes\n", bytesWritten);
    return HI_SUCCESS;
}

#define HAND_FRM_WIDTH     640
#define HAND_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    2    // Draw the width of the line
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224
#define MODEL_FILE_GESTURE    "/userdata/models/hand_classify/hand_gesture.wk" // darknet framework wk model  //支线1.1：这是在嵌入式设备的位置，不需要用到的模型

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

static void HandDetectFlag(const RecogNumInfo resBuf)
{
    HI_CHAR *gestureName = NULL;
    switch (resBuf.num) {
        case STATUS_HELMET:
            gestureName = "hat";
            SendHelmetStatus(uartFd, (HI_U8)resBuf.num);
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case STATUS_PERSON:
            gestureName = "person";
            SendHelmetStatus(uartFd, (HI_U8)resBuf.num);
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case STATUS_REFLECTIVE_CLOTHES:
            gestureName = "reflective_clothes";
            SendHelmetStatus(uartFd, (HI_U8)resBuf.num);
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case STATUS_OTHER_CLOTHES:
            gestureName = "other_clothes";
            SendHelmetStatus(uartFd, (HI_U8)resBuf.num);
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        default:
            gestureName = "unknown";
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
    }
    SAMPLE_PRT("hat gesture success\n");
}
/*
 * 加载手部检测和手势分类模型
 * Load hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyLoad(uintptr_t* model)//主函数9
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;
    *model = 1;
    // ret = CnnCreate(&self, MODEL_FILE_GESTURE);  //不需要加载
    // *model = ret < 0 ? 0 : (uintptr_t)self;
    HandDetectInit(); // Initialize the hand detection model  //支线1.3---重点---这才是加载yolov5模型的入口
    SAMPLE_PRT("Load hand detect claasify model success\n");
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
    
    printf("uart1 open two successed\r\n");
    return ret;
}

/*
 * 卸载手部检测和手势分类模型
 * Unload hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyUnload(uintptr_t model)
{
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    HandDetectExit(); // Uninitialize the hand detection model
    close(uartFd);
    SAMPLE_PRT("Unload hand detect claasify model success\n");

    return 0;
}

/*
 * 获得最大的手
 * Get the maximum hand
 */
static HI_S32 GetBiggestHandIndex(RectBox boxs[], int detectNum)
{
    HI_S32 handIndex = 0;
    HI_S32 biggestBoxIndex = handIndex;
    HI_S32 biggestBoxWidth = boxs[handIndex].xmax - boxs[handIndex].xmin + 1;
    HI_S32 biggestBoxHeight = boxs[handIndex].ymax - boxs[handIndex].ymin + 1;
    HI_S32 biggestBoxArea = biggestBoxWidth * biggestBoxHeight;

    for (handIndex = 1; handIndex < detectNum; handIndex++) {
        HI_S32 boxWidth = boxs[handIndex].xmax - boxs[handIndex].xmin + 1;
        HI_S32 boxHeight = boxs[handIndex].ymax - boxs[handIndex].ymin + 1;
        HI_S32 boxArea = boxWidth * boxHeight;
        if (biggestBoxArea < boxArea) {
            biggestBoxArea = boxArea;
            biggestBoxIndex = handIndex;
        }
        biggestBoxWidth = boxs[biggestBoxIndex].xmax - boxs[biggestBoxIndex].xmin + 1;
        biggestBoxHeight = boxs[biggestBoxIndex].ymax - boxs[biggestBoxIndex].ymin + 1;
    }

    if ((biggestBoxWidth == 1) || (biggestBoxHeight == 1) || (detectNum == 0)) {
        biggestBoxIndex = -1;
    }

    return biggestBoxIndex;
}

char classnamee[4][20] = {
    {"hat"},
    {"person"},
    {"reflective_clothes"},
    {"other_clothes"},

};
/*
 * 手部检测和手势分类推理
 * Hand detect and classify calculation
 */

HI_S32 Yolo2HandDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)//2 //cnnmodel，rezeimg，img
{   
    // 四类检测标志，用于记录当前帧检测到的所有类别
    HI_BOOL detected[4] = {HI_FALSE, HI_FALSE, HI_FALSE, HI_FALSE};
    // 记录上一帧检测到的状态，用于比较变化
    static HI_BOOL lastDetected[4] = {HI_FALSE, HI_FALSE, HI_FALSE, HI_FALSE};
    // 记录上一帧发送的状态，用于互锁机制
    static HI_U8 lastSentStatus = 0;
    int objNum;
    int ret;
    int num = 0;

    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", ret);
    objNum = HandDetectCal(&img, objs); // Send IMG to the detection net for reasoning
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        if (objs[i].cls >= 0 && objs[i].cls <= 3) {
            detected[objs[i].cls] = HI_TRUE;
        }
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        SAMPLE_PRT("yolo5_out: {%d, %d, %d, %d} cls:%s, score:%f \n", box->xmin, box->ymin, box->xmax, box->ymax, classnamee[objs[i].cls], objs[i].score);
        boxs[i] = *box;
    }
    
    // 遍历所有检测到的类别，分别发送
    for (int i = 0; i < 4; i++) {
        if (detected[i]) {
            RecogNumInfo statusInfo = {0};
            switch (i) {
                case CLASS_HELMET:
                    statusInfo.num = STATUS_HELMET;
                    break;
                case CLASS_PERSON:
                    statusInfo.num = STATUS_PERSON;
                    break;
                case CLASS_REFLECTIVE_CLOTHES:
                    statusInfo.num = STATUS_REFLECTIVE_CLOTHES;
                    break;
                case CLASS_OTHER_CLOTHES:
                    statusInfo.num = STATUS_OTHER_CLOTHES;
                    break;
            }
            HandDetectFlag(statusInfo);
        }
    }
    
    // 更新检测状态记录
    for (int i = 0; i < 4; i++) {
        lastDetected[i] = detected[i];
    }

    /*
     * 当检测到对象时，在DSTFRM中绘制矩形（按类别分配颜色）
     * When an object is detected, draw rectangles in DSTFRM (color by class)
     */
    if (objNum > 0) {
        for (int j = 0; j < objNum; j++) {
            uint32_t color;
            switch (objs[j].cls) {
                case CLASS_HELMET:
                    color = RGB888_RED;
                    break;
                case CLASS_PERSON:
                    color = RGB888_GREEN;
                    break;
                case CLASS_REFLECTIVE_CLOTHES:
                    color = RGB888_YELLOW;
                    break;
                case CLASS_OTHER_CLOTHES:
                    color = RGB888_BLUE;
                    break;
                default:
                    color = RGB888_WHITE;
                    break;
            }
            MppFrmDrawRects(dstFrm, &boxs[j], 1, color, 8);
        }
        SAMPLE_PRT("Detected %d objects\n", objNum);
    }
    
    // free(objs); // objs is a global static variable, no need to free
    return 1;
}
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
