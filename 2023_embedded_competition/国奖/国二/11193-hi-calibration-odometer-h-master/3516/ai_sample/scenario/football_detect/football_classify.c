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



#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "yolov2_football_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"

#include <sys/time.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define FOOTBALL_FRM_WIDTH     640
#define FOOTBALL_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    8    // 2  Draw the width of the line
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224
#define MODEL_FILE_GESTURE    "/userdata/models/hand_classify/hand_gesture.wk" // darknet framework wk model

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
// int uartFd = 0;

/*
 * 加载信标检测模型
 * Load football detect and classify model
 */
HI_S32 Yolo2FootBallDetectResnetClassifyLoad(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;

    ret = CnnCreate(&self, MODEL_FILE_GESTURE);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    FootBallDetectInit(); // Initialize the FootBall detection model
    SAMPLE_PRT("Load FootBall detect claasify model success\n");

    return ret;
}

/*
 * 卸载信标检测模型
 * Unload FootBall detect and classify model
 */
HI_S32 Yolo2FootBallDetectResnetClassifyUnload(uintptr_t model)
{
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    FootBallDetectExit(); // Uninitialize the FootBall detection model
    //close(uartFd);
    SAMPLE_PRT("Unload FootBall detect claasify model success\n");

    return 0;
}

/*
 * 获得最大的信标
 * Get the maximum FootBall
 */
static HI_S32 GetBiggestFootBallIndex(RectBox boxs[], int detectNum)
{
    HI_S32 footballIndex = 0;
    HI_S32 biggestBoxIndex = footballIndex;
    HI_S32 biggestBoxWidth = boxs[footballIndex].xmax - boxs[footballIndex].xmin + 1;
    HI_S32 biggestBoxHeight = boxs[footballIndex].ymax - boxs[footballIndex].ymin + 1;
    HI_S32 biggestBoxArea = biggestBoxWidth * biggestBoxHeight;

    for (footballIndex = 1; footballIndex < detectNum; footballIndex++) {
        HI_S32 boxWidth = boxs[footballIndex].xmax - boxs[footballIndex].xmin + 1;
        HI_S32 boxHeight = boxs[footballIndex].ymax - boxs[footballIndex].ymin + 1;
        HI_S32 boxArea = boxWidth * boxHeight;
        if (biggestBoxArea < boxArea) {
            biggestBoxArea = boxArea;
            biggestBoxIndex = footballIndex;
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
 * 信标检测推理
 * football detect and classify calculation
 */
HI_S32 Yolo2FootBallDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm,
                                        int *box_num,int *x_min,int *y_min,int *x_max,int *y_max)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;

    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "football detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

    objNum = FootBallDetectCal(&img, objs); // Send IMG to the detection net for reasoning
    int j = 0;          //代表了信标数量，信标搜索完，一次性赋值给*box_num
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, FOOTBALL_FRM_WIDTH, FOOTBALL_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        // if (*box_num == 0)  SAMPLE_PRT("yolo2_out: {%d, %d, %d, %d}\n", box->xmin, box->ymin, box->xmax, box->ymax);     //不打印了
        boxs[i] = *box;
    }

    biggestBoxIndex = GetBiggestFootBallIndex(boxs, objNum);
    //SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    if (biggestBoxIndex >= 0) {
        objBoxs[0] = boxs[biggestBoxIndex];
        //当前没有进行双目测距任务，可以进行信标搜索
        if (*box_num == 0)
        {
            if (objs[biggestBoxIndex].cls == 0 || objs[biggestBoxIndex].cls == 1)        //如果识别物id为预设信标的id，把方框信息送到双目程序那边去
            {
                x_min[j] = boxs[biggestBoxIndex].xmin;
                y_min[j] = (int)(1440./1080.*boxs[biggestBoxIndex].ymin);
                x_max[j] = boxs[biggestBoxIndex].xmax;
                y_max[j] = (int)(1440./1080.*boxs[biggestBoxIndex].ymax);
                j ++;

            }  
        }
        *box_num = j;  
        MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_RED, DRAW_RETC_THICK); // Target football objnum is equal to 1

        for (int j = 0; (j < objNum) && (objNum > 1); j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = boxs[j];
                /*
                 * 其他信标objnum等于objnum -1
                 * Others football objnum is equal to objnum -1
                 */
                MppFrmDrawRects(dstFrm, remainingBoxs, objNum - 1,RGB888_GREEN, DRAW_RETC_THICK);
            }
        }


    }

    return ret;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
