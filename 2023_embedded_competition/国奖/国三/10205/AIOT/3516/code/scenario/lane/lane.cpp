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
 * 该cpp文件基于OpenCV实现了网球检测功能。为了保证FPS的帧数，
 * 我们设计的原则是IVE（Intelligent Video Engine）+AI CPU结合使用，即IVE不支持的算子
 * 通过AI CPU进行计算，否则走IVE硬件加速模块进行处理。并将检测的结果通过VGS标记出来。
 *
 * The cpp file implements the tennis ball detection function based on OpenCV.
 * In order to ensure the number of FPS frames,
 * The principle of our design is the combination of IVE (Intelligent Video Engine) + AI CPU,
 * that is, operators not supported by IVE are calculated by AI CPU, otherwise,
 * the IVE hardware acceleration module is used for processing.
 * And the detection results are marked by VGS.
 */

#include <iostream>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/opencv.hpp>
#include "lane.h"

#include "ai_infer_process.h"
#include "ive_img.h"

#include "sample_comm_nnie.h"
#include "sample_comm_ive.h"
#include "sample_media_ai.h"
#include "vgs_img.h"
#include "misc_util.h"
extern "C" {
    #include "hisignalling.h" // 包含C语言头文件
}
#include<fstream>
#include<cstdio>
#include<algorithm>
#include<cstdlib>
#include<vector>
#include<list>
#include<cstring>

#include <dirent.h>

#include <string>
#include <ctime>
#include "include/Img.hpp"
#include "include/Kernel.h"
#include "include/Edge.h"
#include "include/Hough.h"
#include "include/SaveResult.h"

#define MODEL_FILE    "/userdata/car_inst.wk" // darknet framework wk model
#define HAND_FRM_WIDTH     640
#define HAND_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    2    // Draw the width of the line
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224

using namespace std;
using namespace cv;

static IVE_SRC_IMAGE_S pstSrc;
static IVE_DST_IMAGE_S pstDst;
static IVE_CSC_CTRL_S stCscCtrl;
static uintptr_t g_carModel = 0;
static RecogNumInfo numInfo[RET_NUM_MAX] = {0};
static RectBox cnnBoxs[DETECT_OBJ_MAX] = {0};
static RectBox boxs[DETECT_OBJ_MAX] = {0};
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
static IVE_IMAGE_S img;
int uartFd = 0;

static HI_VOID IveImageParamCfg(IVE_SRC_IMAGE_S *pstSrc, IVE_DST_IMAGE_S *pstDst,
    VIDEO_FRAME_INFO_S *srcFrame)
{
    pstSrc->enType = IVE_IMAGE_TYPE_YUV420SP;
    pstSrc->au64VirAddr[0] = srcFrame->stVFrame.u64VirAddr[0];
    pstSrc->au64VirAddr[1] = srcFrame->stVFrame.u64VirAddr[1];
    pstSrc->au64VirAddr[2] = srcFrame->stVFrame.u64VirAddr[2]; // 2: Image data virtual address

    pstSrc->au64PhyAddr[0] = srcFrame->stVFrame.u64PhyAddr[0];
    pstSrc->au64PhyAddr[1] = srcFrame->stVFrame.u64PhyAddr[1];
    pstSrc->au64PhyAddr[2] = srcFrame->stVFrame.u64PhyAddr[2]; // 2: Image data physical address

    pstSrc->au32Stride[0] = srcFrame->stVFrame.u32Stride[0];
    pstSrc->au32Stride[1] = srcFrame->stVFrame.u32Stride[1];
    pstSrc->au32Stride[2] = srcFrame->stVFrame.u32Stride[2]; // 2: Image data span

    pstSrc->u32Width = srcFrame->stVFrame.u32Width;
    pstSrc->u32Height = srcFrame->stVFrame.u32Height;

    pstDst->enType = IVE_IMAGE_TYPE_U8C3_PACKAGE;
    pstDst->u32Width = pstSrc->u32Width;
    pstDst->u32Height = pstSrc->u32Height;
    pstDst->au32Stride[0] = pstSrc->au32Stride[0];
    pstDst->au32Stride[1] = 0;
    pstDst->au32Stride[2] = 0; // 2: Image data span
}

static HI_S32 yuvFrame2rgb(VIDEO_FRAME_INFO_S *srcFrame, IPC_IMAGE1 *dstImage)
{
    IVE_HANDLE hIveHandle;
    HI_S32 s32Ret = 0;
    stCscCtrl.enMode = IVE_CSC_MODE_PIC_BT709_YUV2RGB; // IVE_CSC_MODE_VIDEO_BT601_YUV2RGB
    IveImageParamCfg(&pstSrc, &pstDst, srcFrame);

    s32Ret = HI_MPI_SYS_MmzAlloc_Cached(&pstDst.au64PhyAddr[0], (void **)&pstDst.au64VirAddr[0],
        "User", HI_NULL, pstDst.u32Height*pstDst.au32Stride[0] * 3); // 3: multiple
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst.au64PhyAddr[0], (void *)pstDst.au64VirAddr[0]);
        SAMPLE_PRT("HI_MPI_SYS_MmzFree err\n");
        return s32Ret;
    }

    s32Ret = HI_MPI_SYS_MmzFlushCache(pstDst.au64PhyAddr[0], (void *)pstDst.au64VirAddr[0],
        pstDst.u32Height*pstDst.au32Stride[0] * 3); // 3: multiple
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst.au64PhyAddr[0], (void *)pstDst.au64VirAddr[0]);
        return s32Ret;
    }
    // 3: multiple
    memset_s((void *)pstDst.au64VirAddr[0], pstDst.u32Height*pstDst.au32Stride[0] * 3,
        0, pstDst.u32Height*pstDst.au32Stride[0] * 3); // 3: multiple
    HI_BOOL bInstant = HI_TRUE;

    s32Ret = HI_MPI_IVE_CSC(&hIveHandle, &pstSrc, &pstDst, &stCscCtrl, bInstant);
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst.au64PhyAddr[0], (void *)pstDst.au64VirAddr[0]);
        return s32Ret;
    }

    if (HI_TRUE == bInstant) {
        HI_BOOL bFinish = HI_TRUE;
        HI_BOOL bBlock = HI_TRUE;
        s32Ret = HI_MPI_IVE_Query(hIveHandle, &bFinish, bBlock);
        while (HI_ERR_IVE_QUERY_TIMEOUT == s32Ret) {
            usleep(100); // 100: usleep time
            s32Ret = HI_MPI_IVE_Query(hIveHandle, &bFinish, bBlock);
        }
    }
    dstImage->u64PhyAddr = pstDst.au64PhyAddr[0];
    dstImage->u64VirAddr = pstDst.au64VirAddr[0];
    dstImage->u32Width = pstDst.u32Width;
    dstImage->u32Height = pstDst.u32Height;

    return HI_SUCCESS;
}

static HI_S32 frame2Mat(VIDEO_FRAME_INFO_S *srcFrame, Mat &dstMat)
{
    HI_U32 w = srcFrame->stVFrame.u32Width;
    HI_U32 h = srcFrame->stVFrame.u32Height;
    int bufLen = w * h * 3;
    HI_U8 *srcRGB = NULL;
    IPC_IMAGE1 dstImage;
    if (yuvFrame2rgb(srcFrame, &dstImage) != HI_SUCCESS) {
        SAMPLE_PRT("yuvFrame2rgb err\n");
        return HI_FAILURE;
    }
    srcRGB = (HI_U8 *)dstImage.u64VirAddr;
    dstMat.create(h, w, CV_8UC3);
    memcpy_s(dstMat.data, bufLen * sizeof(HI_U8), srcRGB, bufLen * sizeof(HI_U8));
    HI_MPI_SYS_MmzFree(dstImage.u64PhyAddr, (void *)&(dstImage.u64VirAddr));
    return HI_SUCCESS;
}

 HI_S32 Yolo2FdLoad(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;

    ret = Yolo2Create(&self, MODEL_FILE);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("Yolo2FdLoad ret:%d\n", ret);

    return ret;
}
HI_S32 vocinit()
{
    return Yolo2FdLoad(&g_carModel);
}

HI_S32 lane_detect::LaneDetectLoad(uintptr_t* model)
{
    HI_S32 ret = 1;
    *model = 1;
    vocinit();
    //串口初始化
    uartFd1 = UartOpenInit();
    if (uartFd1 < 0) {
    SAMPLE_PRT("uart1 open failed\r\n");
    } else {
    SAMPLE_PRT("uart1 open successed\r\n");
    }
    SAMPLE_PRT("Load success\n");

    return ret;
}

HI_S32 Yolo2FdUnload(uintptr_t model)
{
    Yolo2Destory((SAMPLE_SVP_NNIE_CFG_S*)model);
    return 0;
}
HI_S32 VOCDetectExit()
{
    return Yolo2FdUnload(g_carModel);
}


HI_S32 lane_detect::LaneDetectUnload(uintptr_t model)
{
    VOCDetectExit();
    SAMPLE_PRT("Unload voc detect claasify model success\n");
    return HI_SUCCESS;
}

static inline int IntToOven(int x)
{
    if (x % HI_OVEN_BASE == 0) {
        return x;
    } else {
        return x + 1;
    }
}


static HI_S32 v2Detect(uintptr_t model, IVE_IMAGE_S *srcYuv, DetectObjInfo boxs[])
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    int objNum;
    int ret = Yolo2CalImg(self, srcYuv, boxs, DETECT_OBJ_MAX, &objNum);
    if (ret < 0) {
        SAMPLE_PRT(" Yolo2CalImg FAIL, for cal FAIL, ret:%d\n", ret);
        return ret;
    }

    return objNum;
}

HI_S32 v2DetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[])
{
    int ret = v2Detect(g_carModel, srcYuv, resArr);
    //SAMPLE_PRT("输入图片高:%d宽：%d\n", srcYuv->u32Height,srcYuv->u32Width);
    return ret;
}


/*
 * 
 * detect calculation
 */
HI_S32 lane_detect::LaneDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm1, VIDEO_FRAME_INFO_S *srcFrm2,VIDEO_FRAME_INFO_S *dstFrm)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    int objNum;
    int ret;
    int num = 0;

    int j = 0;
    
    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm2, &img);
    objNum = v2DetectCal(&img, objs);
    SAMPLE_PRT("objnum:%d\n", objNum);
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        boxs[i] = *box;
    }

    if (objNum > 0){
        MppFrmDrawRects(dstFrm, boxs, objNum, RGB888_GREEN, DRAW_RETC_THICK);

    }


    //车道线检测
    VGS_DRAW_LINE_S drlines[100];

    cv::Mat image;
    cv::Mat gray_image;
    frame2Mat(srcFrm1, image);
    if (image.size == 0) {
        SAMPLE_PRT("image is null\n");
        return HI_FAILURE;
    }


    //cv::Mat img_mat = cv::imread("./20.jpg", cv::IMREAD_GRAYSCALE); 测试本地图片

    cv::cvtColor(image, gray_image, cv::COLOR_BGR2GRAY);
    Img<uchar> src(gray_image);
    Img<uchar> dst(src.rows, src.cols);
    Img<uchar> dst_close(src.rows, src.cols);
    Img<double> theta(src.rows, src.cols);

    GaussianKernel filter(3, 1);
    filter.convolve(src, dst, true);

    Canny(dst, 0.97);

    RoiMask(dst);

    vector<pair<int, int>> lanes_param;
    HoughTransform(dst, lanes_param, 100);

    vector<vector<int>> lanes;
    GetLanes(dst, lanes_param, lanes);
    //end_time = clock();
    cv::Point2d last_point(-2, -2);
    cv::Point2d current_point;
    int k = 0;
    for (auto &lane : lanes)
    {
        if (k >= 4)
            break;
        k++;
        last_point.y = -2;
        last_point.x = -2;
        for (int j = 0; j < 56; ++j)
        {
            if (lane[j] < 0)
                continue;
            if (last_point.y < 0)
            {
                last_point.y = h_samples[j];
                last_point.x = lane[j];
                continue;
            }
            current_point.y = h_samples[j];
            current_point.x = lane[j];
            //cv::line(src_mat, last_point, current_point, cv::Scalar(0, 255, 0), 2);
            
            drlines[0].stStartPoint.s32X = IntToOven(1.5*last_point.x);
            drlines[0].stStartPoint.s32Y = IntToOven(1.5*last_point.y);
            drlines[0].stEndPoint.s32X = IntToOven(1.5*current_point.x);
            drlines[0].stEndPoint.s32Y = IntToOven(1.5*current_point.y);
            drlines[0].u32Color = RGB888_RED;
            drlines[0].u32Thick = 4;
            VgsDrawLines(dstFrm, drlines, 1);
            
            last_point.x = current_point.x;
            last_point.y = current_point.y;
        }
    }
    
    //目标检测
    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm2, &img);
    objNum = v2DetectCal(&img, objs);
    SAMPLE_PRT("objnum:%d\n", objNum);
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        boxs[i] = *box;

        len_x = boxs[i].xmax - boxs[i].xmin;
        len_y = boxs[i].ymax - boxs[i].ymin;
        //判断车距，框大于阈值
        if (objs[i].cls == 1)
        {
            SAMPLE_PRT("boxs:x:%d,y:%d\n",boxs[i].xmax - boxs[i].xmin,boxs[i].ymax - boxs[i].ymin);
            if (len_x > WARN_X && len_y > WARN_Y)
            {
                SAMPLE_PRT("car is so close\n################\n################\n################\n################\n");
                UartSendRead(uartFd1, Carclose);
            }
        }

        //前车变道，坐标移除或移入车道线内
        if(objs[i].cls ==1 && len_x > DECT_X && len_y > DECT_Y)
        {
            for (int i = 0; i < lanes.size(); ++i )
            {
                cv::Point2d P; 
                cv::Point2d Q;

                P.x = cvRound(lanexs[i].front());
                P.y = cvRound(laneys[i].front());
                Q.x = cvRound(lanexs[i].back());
                Q.y = cvRound(laneys[i].back());

                double lx = boxs[i].xmin;
                double ly = boxs[i].ymax;
                double rx = boxs[i].xmax;
                double ry = boxs[i].ymax;

                double k,b;
                if (Q.x == P.x) {
                    // 线段与y轴平行，斜率不存在
                    k = 0;
                    b = P.y;
                } else {
                    k = (Q.y - P.y) / (Q.x - P.x);
                    b = P.y - k * P.x;
                }
                double y1 = ly - (k * lx + b);
                double y2 = ry - (k * rx + b);


                if (y1*y2 > 0) {
                    printf("safe.");
                } else if (y1*y2 < 0) {
                    printf("前方车辆压线行驶.\n################\n################\n################\n################\n");
                    UartSendRead(uartFd1, Carchangelanes);
                }
            }
        }

        //行人闯入，坐标侵入车道线内
        if (objs[i].cls == 3)
        {
            cv::Point2d P; 
            cv::Point2d Q;

            P.x = cvRound(lanexs[i].front());
            P.y = cvRound(laneys[i].front());
            Q.x = cvRound(lanexs[i].back());
            Q.y = cvRound(laneys[i].back());

            double cx = (boxs[i].xmin + boxs[i].xmax) / 2;
            double cy = (boxs[i].ymin + boxs[i].ymax) / 2;

            double k,b;
            if (Q.x == P.x) {
                // 线段与y轴平行，斜率不存在
                k = 0;
                b = P.y;
            } else {
                k = (Q.y - P.y) / (Q.x - P.x);
                b = P.y - k * P.x;
            }
            double y = k * cx + b;

            if (y <= cy) {
                printf("person coming.\n################\n################\n################\n################\n");
                UartSendRead(uartFd1, Personincursion);
            } else if (y > cy) {
                printf("safe\n");
            }


        }
    }

     if (objNum > 0){

        MppFrmDrawRects(dstFrm, boxs, objNum, RGB888_GREEN, DRAW_RETC_THICK);

    }

    return ret;
}