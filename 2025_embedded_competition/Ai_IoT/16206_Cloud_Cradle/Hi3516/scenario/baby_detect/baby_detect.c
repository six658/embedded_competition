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
#include "yolov2_baby_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"
#include "histreaming_client_server.h"
#include "audio_test.h"
#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* End of #ifdef __cplusplus */

#define FRM_WIDTH 640
#define FRM_HEIGHT 384
#define DETECT_OBJ_MAX 32
#define RET_NUM_MAX 4
#define DRAW_RETC_THICK 2 // Draw the width of the line
#define WIDTH_LIMIT 32
#define HEIGHT_LIMIT 32
#define IMAGE_WIDTH 224 // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT 224
#define MODEL_FILE_GESTURE "/userdata/models/human_classify_inst.wk" // darknet framework wk model
    int dataframeIndex = 0;
    int senarioCount[4] = {0, 0, 0, 0}; // Array to store the number of frames for each scenario
    static int biggestBoxIndex;
    static IVE_IMAGE_S img;
    static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
    static RectBox boxs[DETECT_OBJ_MAX] = {0};
    // static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
    // static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};
    static RectBox cnnBoxs[DETECT_OBJ_MAX] = {0}; // Store the results of the classification network
    static RecogNumInfo numInfo[RET_NUM_MAX] = {0};
    static IVE_IMAGE_S imgIn;
    static IVE_IMAGE_S imgDst;
    static VIDEO_FRAME_INFO_S frmIn;
    static VIDEO_FRAME_INFO_S frmDst;
    int uartFd = 0;

    HI_S32 Yolo2ResnetClassifyLoad(uintptr_t *model)
    {
        SAMPLE_SVP_NNIE_CFG_S *self = NULL;
        HI_S32 ret;

        ret = CnnCreate(&self, MODEL_FILE_GESTURE);
        *model = ret < 0 ? 0 : (uintptr_t)self;
        PeopleDetectInit();
        SAMPLE_PRT("Load classify model success\n");
        /*
         * Uart串口初始化
         * Uart open init
         */
        uartFd = UartOpenInit();
        if (uartFd < 0)
        {
            printf("uart1 open failed\r\n");
        }
        else
        {
            printf("uart1 open successed\r\n");
        }
        return ret;
    }

    HI_S32 Yolo2ResnetClassifyUnload(uintptr_t model)
    {
        CnnDestroy((SAMPLE_SVP_NNIE_CFG_S *)model);
        PeopleDetectExit();
        close(uartFd);
        SAMPLE_PRT("Unload detect claasify model success\n");

        return 0;
    }

    HI_S32 Yolo2ResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
    {
        SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S *)model;
        HI_S32 resLen = 0;
        int objNum;
        int ret;
        int num = 0;

        ret = FrmToOrigImg((VIDEO_FRAME_INFO_S *)srcFrm, &img);
        SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

        objNum = PeopleDetectCal(&img, objs); // Send IMG to the detection net for reasoning
        int cnt = 0;
        for (int i = 0; i < objNum; i++)
        {
            if (objs[i].score > 0.5)
            {
                cnnBoxs[cnt] = objs[i].box;
                RectBox *box = &objs[i].box;
                RectBoxTran(box, FRM_WIDTH, FRM_HEIGHT,
                            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);

                boxs[cnt] = *box;
                cnt++;
            }
        }
        objNum = cnt; // Update the number of objects after filtering by score

        /*
         * 当检测到对象时，在DSTFRM中绘制一个矩形
         * When an object is detected, a rectangle is drawn in the DSTFRM
         */
        int hasAdult = 0;
        int hasBaby = 0;
        if (objNum > 0)
        {

            /*
             * 裁剪出来的图像通过预处理送分类网进行推理
             * The cropped image is preprocessed and sent to the classification network for inference
             */
            for (int i = 0; i < objNum; i++)
            {
                ret = ImgYuvCrop(&img, &imgIn, &cnnBoxs[i]);
                SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "ImgYuvCrop FAIL, ret=%#x\n", ret);

                if ((imgIn.u32Width >= WIDTH_LIMIT) && (imgIn.u32Height >= HEIGHT_LIMIT))
                {
                    COMPRESS_MODE_E enCompressMode = srcFrm->stVFrame.enCompressMode;
                    ret = OrigImgToFrm(&imgIn, &frmIn);
                    frmIn.stVFrame.enCompressMode = enCompressMode;
                    ret = MppFrmResize(&frmIn, &frmDst, IMAGE_WIDTH, IMAGE_HEIGHT);
                    ret = FrmToOrigImg(&frmDst, &imgDst);
                    ret = CnnCalImg(self, &imgDst, numInfo, sizeof(numInfo) / sizeof((numInfo)[0]), &resLen);
                    SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "CnnCalImg FAIL, ret=%#x\n", ret);
                    HI_ASSERT(resLen <= sizeof(numInfo) / sizeof(numInfo[0]));
                    switch (numInfo[0].num)
                    {
                    case 0:
                        MppFrmDrawRects(dstFrm, &boxs[i], 1, RGB888_GREEN, DRAW_RETC_THICK);
                        hasAdult = 1;
                        break;
                    case 1:
                        MppFrmDrawRects(dstFrm, &boxs[i], 1, RGB888_RED, DRAW_RETC_THICK);
                        hasBaby = 1;
                        break;
                    default:
                        break;
                    }
                    SAMPLE_PRT("yolo2_out: {%d, %d, %d, %d}\n,cls:%d(%d)", boxs[i].xmin, boxs[i].ymin, boxs[i].xmax, boxs[i].ymax, numInfo[0].num, numInfo[0].score);
                    // SAMPLE_PRT("score:%d, num:%d\n", numInfo[0].score, numInfo[0].num);
                    MppFrmDestroy(&frmDst);
                }
            }

            IveImgDestroy(&imgIn);
        }
        if (hasAdult && hasBaby)
        {
            senarioCount[0]++;
        }
        else if (hasAdult && !hasBaby)
        {
            senarioCount[1]++;
        }
        else if (!hasAdult && hasBaby)
        {
            senarioCount[2]++;
        }
        else
        {
            senarioCount[3]++;
        }
        dataframeIndex++;
        if (dataframeIndex >= 80)
        {
            dataframeIndex = 0;
            int maxCount = 0;
            int maxIndex = 0;
            int sum = 0;
            for (int i = 0; i < 3; i++)
            {
                if (senarioCount[i] > maxCount)
                {
                    sum += senarioCount[i];
                    maxCount = senarioCount[i];
                    maxIndex = i;
                }
                senarioCount[i] = 0;
            }
            if (sum <= 20)
            {
                maxIndex = 3;
                maxCount = senarioCount[3];
            }
            sum = 0;
            senarioCount[3] = 0;
            static int alertCnt = 0;
            static int preIdx = 0;
            static currentIdx = 0;
            if (maxIndex == preIdx)
            {
                currentIdx = maxIndex;
            }
            else
            {

                preIdx = maxIndex;
            }
            if (currentIdx == 2)
            {
                alertCnt++;
                if (alertCnt == 5)
                {
                    alertCnt = 0;
                    play_sound(alert);
                }
            }
            switch (maxIndex)
            {
            case 0:
                SAMPLE_PRT("Most detected scenario: Adult and Baby, count: %d\n", maxCount);
                append_send_buff("adults:1,children:1");
                break;
            case 1:
                SAMPLE_PRT("Most detected scenario: Only Adult, count: %d\n", maxCount);
                append_send_buff("adults:1,children:0");
                break;
            case 2:
                SAMPLE_PRT("Most detected scenario: Only Baby, count: %d\n", maxCount);
                append_send_buff("adults:0,children:1");
                break;
            case 3:
                SAMPLE_PRT("Most detected scenario: Neither Adult nor Baby, count: %d\n", maxCount);
                append_send_buff("adults:0,children:0");
                break;
            default:
                SAMPLE_PRT("No valid scenario detected.\n");
            }
        }
        return ret;
    }

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
