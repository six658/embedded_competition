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
#include <time.h>
#include <unistd.h>
#include <pthread.h>
#include <arpa/inet.h>
#include <mqueue.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "yolov5_pv_detect.h"
#include "yolov2_pv_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"
#include "pv_classify.h"
#include "udp_server.h"
#include "tcp_server.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define HAND_FRM_WIDTH     640
#define HAND_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    6    // Draw the width of the line
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224
#define MODEL_FILE_GESTURE    "/userdata/models/pv_yolov2.wk" // darknet framework wk model  //支线1.1：这是在嵌入式设备的位置，不需要用到的模型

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
int pvUartFd = 0;

mqd_t img_send_mqd;

const char g_classname_c[4][20] = {
    {"Unidentified"},
    {"PhysicalDamage"},
    {"ForeignObject"},
    {"HotSpot"},
};   //种类3个

    HI_U32 g_line_color[4] = {
        RGB888_GREEN,
        RGB888_RED,
        RGB888_YELLOW,
        RGB888_BLUE
    };

/**
 * @brief  生成带有当前时间戳的文件名
 * 
 * 该函数生成一个以时间戳命名的字符串，例如 "pv_result_20250602_153045.jpg"。
 * 主要用于保存图像或日志时生成唯一文件名。
 *
 * @param[out] buffer      保存生成的文件名字符串的缓冲区
 * @param[in]  bufferSize  缓冲区大小（建议 ≥ 64 字节）
 * @param[in]  prefix      文件名前缀（例如 "pv_result_"）
 * @param[in]  suffix      文件名后缀（例如 ".jpg"）
 *
 * @note 使用本函数前需要包含 <time.h>、<stdio.h> 和 <string.h>
 * 
 * @return 无（结果保存在 buffer 中）
 */

void GenerateTimestampFilename(char *buffer, size_t bufferSize, const char *prefix, const char *suffix)
{
    time_t now = time(NULL);
    struct tm *tm_info = localtime(&now);

    char timeStr[32] = {0};
    strftime(timeStr, sizeof(timeStr), "%Y%m%d_%H%M%S", tm_info);

    snprintf(buffer, bufferSize, "%s%s%s", prefix, timeStr, suffix);
}

/*
 * 获得最大
 * Get the maximum objective
 */
static HI_S32 GetBiggestObjectiveIndex(RectBox boxs[], int detectNum)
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

/*
 * 识别信息
 */
static void PvDetectFlag(const RecogNumInfo resBuf, VIDEO_FRAME_INFO_S *dstFrame)
{
    HI_CHAR *gestureName = NULL;
    switch (resBuf.num) {
        case 0u:
            gestureName = "PhysicalDamage";
            UartSendRead(pvUartFd, FistGesture); // 物理损坏
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "ForeignObject";
            UartSendRead(pvUartFd, ForefingerGesture); // 异物覆盖
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 2u:
            gestureName = "HotSpot";
            UartSendRead(pvUartFd, OkGesture); // 热斑
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        default:
            gestureName = "gesture others";
            UartSendRead(pvUartFd, InvalidGesture); // 无效值
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
    }
    SAMPLE_PRT("pv gesture success\n");
}

/*
 * Yolov2加载检测和分类模型
 * Load detect and classify model
 */
HI_S32 Yolo2PvDetectResnetClassifyLoad(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;
    *model = 1;

    Yolov2PvDetectInit(); // Initialize the hand detection model
    SAMPLE_PRT("Load hand detect claasify model success\n");
    /*
     * Uart串口初始化
     * Uart open init
     */
    pvUartFd = UartOpenInit();
    if (pvUartFd < 0) {
        printf("uart1 open failed\r\n");
    } else {
        printf("uart1 open successed\r\n");
    }
    return ret;
}

/*
 * Yolo2卸载检测和分类模型
 * Unload detect and classify model
 */
HI_S32 Yolo2PvDetectResnetClassifyUnload(uintptr_t model)
{
    Yolov2PvDetectExit(); // Uninitialize the hand detection model
    close(pvUartFd);
    SAMPLE_PRT("Unload hand detect claasify model success\n");

    return 0;
}

/*
 * VIDEO_FRAME_INFO_S格式转换成IVE_IMAGE_S格式
 * 复制数据指针，不复制数据
 *
 * Video frame to IVE image.
 * Copy the data pointer, do not copy the data.
 */
static int PvClassifyFrmToOrigImg(const VIDEO_FRAME_INFO_S* frm, IVE_IMAGE_S *img)
{
    static const int chnNum = 2; // Currently only supports YUV420/422, so only the addresses of 2 channels are copied
    PIXEL_FORMAT_E pixelFormat = frm->stVFrame.enPixelFormat;

    if (memset_s(img, sizeof(*img), 0, sizeof(*img)) != EOK) {
        HI_ASSERT(0);
    }

    img->u32Width = frm->stVFrame.u32Width;
    img->u32Height = frm->stVFrame.u32Height;

    if (pixelFormat == PIXEL_FORMAT_YVU_SEMIPLANAR_420) {
        img->enType = IVE_IMAGE_TYPE_YUV420SP;
    } else if (pixelFormat == PIXEL_FORMAT_YVU_SEMIPLANAR_422) {
        img->enType = IVE_IMAGE_TYPE_YUV422SP;
    } else {
        HI_ASSERT(0);
        return -1;
    }

    for (int i = 0; i < chnNum; i++) {
        img->au64PhyAddr[i] = frm->stVFrame.u64PhyAddr[i];
        img->au64VirAddr[i] = frm->stVFrame.u64VirAddr[i];
        img->au32Stride[i] = frm->stVFrame.u32Stride[i];
    }
    return 0;
}

static uint32_t line_win_color = 0;
static uint32_t line_num_color = 0;
/*
 * Yolo2检测和分类推理
 * detect and classify calculation
 */
HI_S32 Yolo2PvDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;
    int class_name_index = 0;

    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "pv detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

    objNum = Yolov2PvDetectCal(&img, objs); // Send IMG to the detection net for reasoning
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        if(objs[i].cls > 0)
            class_name_index = objs[i].cls;
        else
            class_name_index = 0;
        SAMPLE_PRT("pv yolo2_out: {%d, %d, %d, %d} cls:[%d]->[%s], score:%f\r\n", box->xmin, box->ymin, box->xmax, box->ymax, objs[i].cls, g_classname_c[class_name_index], objs[i].score);
        boxs[i] = *box;
    }

    // 构造发送参数结构体
    IVE_IMAGE_S sendImg;
    if(udp_get_conn_flag() != 0 || (tcp_client_get_conn_flag() && tcp_client_get_image_flag()))
    {
        // 转换图像用于发送
        ret = PvClassifyFrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &sendImg);
        SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "pv send image for YUV Frm to Img FAIL, ret=%#x\n", ret);

        SAMPLE_PRT("VIDEO_FRAME_INFO_S====width:%d, height:%d, entype:%d\n",
        srcFrm->stVFrame.u32Width, srcFrm->stVFrame.u32Height, srcFrm->stVFrame.enPixelFormat);
        SAMPLE_PRT("IVE_IMAGE_S====width:%d, height:%d, entype:%d\n", sendImg.u32Width, sendImg.u32Height, sendImg.enType);
        SAMPLE_PRT("congratulate FrmToU8c1Img success\n");

        // 构造发送参数结构体
        ImageSendArg arg;
        memset(&arg, 0, sizeof(arg));
        memcpy(&arg.send_img, &sendImg, sizeof(IVE_IMAGE_S)); // 浅拷贝结构体指针，不拷贝数据指针
        arg.send_type = tcp_client_get_conn_flag() ? PV_IMG_SEND_TCP : PV_IMG_SEND_UDP;

        if(arg.send_type == PV_IMG_SEND_UDP) 
        {
            udp_img_send_mqd_write(&sendImg);
            udp_set_conn_flag(0);
        }
        else if(arg.send_type == PV_IMG_SEND_TCP)
        {
            tcp_img_send_mqd_write(&sendImg);
            tcp_client_set_image_flag(0);
        }
    }

    biggestBoxIndex = GetBiggestObjectiveIndex(boxs, objNum);
    SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    line_num_color = rand() % 4;
    line_win_color = g_line_color[line_num_color];
    if (biggestBoxIndex >= 0) {
        objBoxs[0] = boxs[biggestBoxIndex];
        MppFrmDrawRects(dstFrm, objBoxs, 1, line_win_color, DRAW_RETC_THICK); // Target objnum is equal to 1

        for (int j = 0; (j < objNum) && (objNum > 1); j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = boxs[j];
                /*
                 * 其他objnum等于objnum -1
                 * Others objnum is equal to objnum -1
                 */
                MppFrmDrawRects(dstFrm, remainingBoxs, objNum - 1, line_win_color, DRAW_RETC_THICK);
            }
        }
        IveImgDestroy(&imgIn);
    }

    IveImgDestroy(&sendImg);
    
    return ret;
}

/*
 * Yolo5加载分类模型
 */
HI_S32 Yolo5PvDetectResnetClassifyLoad(uintptr_t* model)//主函数9
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;
    *model = 1;
    // ret = CnnCreate(&self, MODEL_FILE_GESTURE);  //不需要加载
    // *model = ret < 0 ? 0 : (uintptr_t)self;
    PvYolo5Init(); // Initialize the hand detection model  //支线1.3---重点---这才是加载yolov5模型的入口
    SAMPLE_PRT("Load hand detect claasify model success\n");
    /*
     * Uart串口初始化
     * Uart open init
     */
    pvUartFd = UartOpenInit();
    if (pvUartFd < 0) {
        printf("uart1 open failed\r\n");
    } else {
        printf("uart1 open successed\r\n");
    }
    return ret;
}

/*
 * Yolo5卸载分类模型
 */
HI_S32 Yolo5PvDetectResnetClassifyUnload(uintptr_t model)
{
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    PvYolo5Exit(); // Uninitialize the hand detection model
    close(pvUartFd);
    SAMPLE_PRT("Unload hand detect claasify model success\n");

    return 0;
}

/*
 * Yolo5检测和分类推理
 */
HI_S32 Yolo5PvDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)//2 //cnnmodel，rezeimg，img
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;
    int class_name_index = 0;

    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "pv detect for YUV Frm to Img FAIL, ret=%#x\n", ret);
    objNum = PvYolov5DetectCal(&img, objs); // Send IMG to the detection net for reasoning
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
            if(objs[i].cls > 0)
                class_name_index = objs[i].cls;
            else
                class_name_index = 0;
            SAMPLE_PRT("yolo5_out: {%d, %d, %d, %d} cls:[%d]->%s], score:%f \n", box->xmin, box->ymin, box->xmax, box->ymax, objs[i].cls, g_classname_c[class_name_index], objs[i].score);
        boxs[i] = *box;
    }

    biggestBoxIndex = GetBiggestObjectiveIndex(boxs, objNum);
    SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    switch(line_num_color)
    {
        case 0:
            line_win_color = RGB888_GREEN;
            break;
        case 1:
            line_win_color = RGB888_RED;
            break;
        case 2:
            line_win_color = RGB888_YELLOW;
            break;
        case 3:
            line_win_color = RGB888_BLUE;
            break;
        default:
            SAMPLE_PRT("line_num_clolr type error.\r\n");
            break;
    }
    line_num_color++;
    if(line_num_color == 3)
        line_num_color = 0;

    if (biggestBoxIndex >= 0) {
        objBoxs[0] = boxs[biggestBoxIndex];
        MppFrmDrawRects(dstFrm, objBoxs, 1, line_win_color, DRAW_RETC_THICK); // Target objnum is equal to 1

        for (int j = 0; (j < objNum) && (objNum > 1); j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = boxs[j];
                /*
                 * 其他手objnum等于objnum -1
                 * Others objnum is equal to objnum -1
                 */
                MppFrmDrawRects(dstFrm, remainingBoxs, objNum - 1, line_win_color, DRAW_RETC_THICK);
            }
        }
        
        IveImgDestroy(&imgIn);
    }
    free(objs);
    return 1;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
