#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include "tennis_detect.h"

#include <iostream>
#include <sstream>
#include <vector>
#include <string>
#include <chrono>
#include <ctime>
#include <filesystem>

#include "sample_comm_nnie.h"
#include "plant_ai.h"
#include "ai_infer_process.h"
#include "yolov5.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"

using namespace std;
using namespace cv;

static IVE_SRC_IMAGE_S pstSrc;
static IVE_DST_IMAGE_S pstDst;
static IVE_CSC_CTRL_S stCscCtrl;



#ifdef __cplusplus
#if __cplusplus
extern "C" {
    #include "hisignalling.h"
    unsigned int UartOpenInit();
    int UartSend(int fd, char *buf, int len);
    int UartRead(int uartFd, char *buf, int len, int timeoutMs);

    void InitGpio1(void);
    void InitGpio2(void);
#endif
#endif /* End of #ifdef __cplusplus */

#define HAND_FRM_WIDTH     640
#define HAND_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    2    // Draw the width of the line
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224
#define MODEL_FILE_GESTURE    "/userdata/models/hand_classify/rice_inst.wk" // darknet framework wk model  //支线1.1：这是在嵌入式设备的位置，不需要用到的模型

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
 * 加载植物检测模型
 * Load plant detect model
 */
HI_S32 Yolo5PlantDetectLoad(uintptr_t* model)//主函数9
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
        SAMPLE_PRT("uart1 open failed!!!!!!\n");
    } else {
        printf("uart1 open successed\r\n");
        SAMPLE_PRT("uart1 open successed!!!!!!\n");
    }
    return ret;
}

/*
 * 卸载植物检测模型
 * Unload plant detect model
 */
HI_S32 Yolo5PlantDetectUnload(uintptr_t model)
{
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    HandDetectExit(); // Uninitialize the hand detection model
    close(uartFd);
    SAMPLE_PRT("Unload hand detect claasify model success\n");

    return 0;
}

/*
 * 获得最大的植物
 * Get the maximum Plant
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

/*
 * 识别信息
 * recognition info
 * 未使用
 */
static void HandDetectFlag(const RecogNumInfo resBuf)
{
    
    HI_CHAR *gestureName = NULL;
    switch (resBuf.num) {
        case 0u:
            gestureName = "gesture fist";
            UartSendRead(uartFd, FistGesture); 
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "gesture indexUp";
            UartSendRead(uartFd, ForefingerGesture); 
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 2u:
            gestureName = "gesture OK";
            UartSendRead(uartFd, OkGesture);
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 3u:
            gestureName = "gesture palm";
            UartSendRead(uartFd, PalmGesture); 
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 4u:
            gestureName = "gesture yes";
            UartSendRead(uartFd, YesGesture); 
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 5u:
            gestureName = "gesture pinchOpen";
            UartSendRead(uartFd, ForefingerAndThumbGesture); 
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 6u:
            gestureName = "gesture phoneCall";
            UartSendRead(uartFd, LittleFingerAndThumbGesture); 
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        default:
            gestureName = "gesture others";
             UartSendRead(uartFd, InvalidGesture); 
             SAMPLE_PRT("----gesture name----:%s\n", gestureName);
           break;
    }
     SAMPLE_PRT("hand gesture success\n");
}

/*
 * 植物病虫害识别信息
 * Plant recognition info
 * 自定义植物病虫害检测类型
 */

char classnamee[6][20] = {
    {"riceleafroller"},
    {"ricewaterweevil"},
    {"riceleafhopper"},
    {"bacterialblight"},
    {"brownspot"},
    {"riceblast"},
};



void PrintIveImageInfo(const IVE_IMAGE_S *img) {
    if (img == NULL) {
        printf("\nImage pointer is NULL\n");
        return;
    }
    printf("\nImage Info: Width=%u, Height=%u, Type=%d, VirAddr[0]=0x%llx, PhyAddr[0]=0x%llx, Stride[0]=%u\n",
        img->u32Width, img->u32Height, img->enType,
        img->au64VirAddr[0], img->au64PhyAddr[0], img->au32Stride[0]);
}




//yvu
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


static HI_S32 yuvFrame2rgb(VIDEO_FRAME_INFO_S *srcFrame, IPC_IMAGE *dstImage)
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
    IPC_IMAGE dstImage;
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


int frame_index = 1; // 全局或静态变量用于记录当前帧号

std::vector<unsigned char> get_jpeg_image_data(VIDEO_FRAME_INFO_S *srcFrame) {
    // Step 1: 将视频帧转成 cv::Mat 图像（假设你已经实现了 frame2Mat）
    cv::Mat image;
    frame2Mat(srcFrame, image);  // 这个函数你自己实现

    // Step 2: 设置 JPEG 压缩参数（可选）
    std::vector<int> params;
    params.push_back(cv::IMWRITE_JPEG_QUALITY);
    params.push_back(80); // 质量等级 0~100

    // Step 3: 编码为 JPEG 格式（不保存到文件）
    std::vector<unsigned char> jpeg_data;
    bool success = cv::imencode(".jpg", image, jpeg_data, params);
    if (!success) {
        std::cerr << "JPEG 编码失败！" << std::endl;
        jpeg_data.clear();
    }

    return jpeg_data;
}

void upload_jpeg_data(const unsigned char *data, int size) {
    if (!data || size <= 0) {
        std::cerr << "无效的 JPEG 数据\n";
        return;
    }

    int total_packets = (size + BUF_SIZE - 1) / BUF_SIZE;

    for (int i = 0; i < total_packets; ++i) {
        Packet pkt;
        pkt.frame_index = frame_index;
        pkt.packet_index = i;
        pkt.total_packets = total_packets;

        int offset = i * BUF_SIZE;
        int copy_size = (offset + BUF_SIZE <= size) ? BUF_SIZE : (size - offset);
        memcpy(pkt.data, data + offset, copy_size);

        sendto(sockfd, &pkt, sizeof(int)*3 + copy_size, 0,
               (struct sockaddr*)&server_addr, sizeof(server_addr));
    }

    std::cout << "Sent frame " << frame_index++ << ", size: " << size / 1024 << " KB\n";
}

void process_frame(VIDEO_FRAME_INFO_S *srcFrame) {
    // Step 1: 获取 JPEG 图像数据
    std::vector<unsigned char> jpeg_data = get_jpeg_image_data(srcFrame);
    if (jpeg_data.empty()) {
        std::cerr << "无法获取 JPEG 数据\n";
        return;
    }

    // Step 2: 上传 JPEG 数据
    upload_jpeg_data(jpeg_data.data(), jpeg_data.size());
}

void saveCurrentFrame(VIDEO_FRAME_INFO_S *srcFrame, const char *dir_path) {
    // Step 1: 将视频帧转成 Mat 图像
    cv::Mat image;
    frame2Mat(srcFrame, image);
    // Step 2: 构造文件名
    char filename[128];
    snprintf(filename, sizeof(filename), "%s/Frame_%d.jpg", dir_path, frame_index++);

    // Step 3: 设置 JPEG 压缩参数（可选）
    std::vector<int> params;
    params.push_back(cv::IMWRITE_JPEG_QUALITY);
    params.push_back(80); // 质量等级 0~100

    // Step 4: 保存图像
    bool success = cv::imwrite(filename, image, params);
    if (success) {
        std::cout << "图像已保存：" << filename << std::endl;
    } else {
        std::cerr << "图像保存失败！路径可能不存在或权限不足。" << std::endl;
    }
}

/*
 * 植物检测模型推理
 * plant detect calculation
 */
HI_S32 Yolo5PlantDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)//2 //cnnmodel，rezeimg，img
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;
     unsigned int rett = 0;
 char next[5] = "\n";

    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", ret);
    objNum = HandDetectCal(&img, objs); // Send IMG to the detection net for reasoning
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        SAMPLE_PRT("yolo5_out: {%d, %d, %d, %d} cls:%s, score:%f \n", box->xmin, box->ymin, box->xmax, box->ymax, classnamee[objs[i].cls], objs[i].score);
        
         rett = UartSend(uartFd, classnamee[objs[i].cls], strlen(classnamee[objs[i].cls]));
         ret = UartSend(uartFd, next, strlen(next));//串口1发送给3861   
         if(rett == 0 || ret == 0)
         {
             SAMPLE_PRT("uart send error\n");
         }
        

        boxs[i] = *box;
    }
    biggestBoxIndex = GetBiggestHandIndex(boxs, objNum);
    SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    if (biggestBoxIndex >= 0) {
        objBoxs[0] = boxs[biggestBoxIndex];
        MppFrmDrawRects(srcFrm, objBoxs, 1, RGB888_GREEN,2); // Target hand objnum is equal to 1

        for (int j = 0; (j < objNum) && (objNum > 1); j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = boxs[j];
                /*
                 * 其他手objnum等于objnum -1
                 * Others hand objnum is equal to objnum -1
                 */
                MppFrmDrawRects(srcFrm, remainingBoxs, objNum - 1, RGB888_RED, 2);
            }
        }
    }
    process_frame(srcFrm);
    
    free(objs);
    return 1;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
