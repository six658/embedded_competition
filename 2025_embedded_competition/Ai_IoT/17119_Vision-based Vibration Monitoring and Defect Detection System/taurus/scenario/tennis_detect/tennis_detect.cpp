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
#include "tennis_detect.h"

#include "sample_comm_nnie.h"
#include "sample_comm_ive.h"
#include "sample_media_ai.h"
#include "vgs_img.h"
#include "misc_util.h"

#ifdef __cplusplus
extern "C" {
#endif
#include "uart.h"
#ifdef __cplusplus
}
#endif

// 欧拉放大配置结构体
struct EulerSettings
{
    int levels = 4;                    // 金字塔层数
    double alpha = 500.0;               // 放大系数
    double lambda_c = 16.0;            // 截止波长
    double cutoff_frequency_high = 15.4; // 高频截止
    double cutoff_frequency_low = 0.05; // 低频截止
    double chrom_attenuation = 0.1;    // 色度衰减
    double exaggeration_factor = 100.0;  // 夸张因子
};

static std::vector<cv::Mat> buildPyramid(const cv::Mat& frame, const EulerSettings& config);
static cv::Mat processEulerFrame(const cv::Mat& inputFrame, const EulerSettings& config);
static cv::Mat processFrameToFrame(const cv::Mat& inputFrame, const EulerSettings& config);
static void CalcAndShowAmplitude(const cv::Mat& amplifiedImage);

using namespace std;
using namespace cv;

static IVE_SRC_IMAGE_S pstSrc;
static IVE_DST_IMAGE_S pstDst;
static IVE_CSC_CTRL_S stCscCtrl;

// 欧拉放大静态变量
static std::vector<cv::Mat> g_low_pass1, g_low_pass2, g_filtered;
static bool g_euler_initialized = false;
static int g_frame_count = 0;

static cv::Mat g_lastVibFrame;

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

HI_S32 tennis_detect::TennisDetectLoad(uintptr_t* model)
{
    HI_S32 ret = 1;
    *model = 1;
    SAMPLE_PRT("TennisDetectLoad success\n");

    return ret;
}

HI_S32 tennis_detect::TennisDetectUnload(uintptr_t model)
{
    model = 0;

    return HI_SUCCESS;
}


HI_S32 tennis_detect::TennisDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    (void)model;
    int ret = 0;
    RectBox boxs[32] = {0}; // 32: TENNIS_OBJ_MAX
    int j = 0;

    Mat image;
    SAMPLE_PRT("Enter TennisDetectCal\n");
    frame2Mat(srcFrm, image);
    SAMPLE_PRT("After frame2Mat, image.size: %d\n", image.size());
    if (image.size == 0) {
        SAMPLE_PRT("image is null\n");
        return HI_FAILURE;
    }


    EulerSettings eulerConfig;
    eulerConfig.levels = 4;                    
    eulerConfig.alpha = 500.0;                 
    eulerConfig.lambda_c = 16.0;               
    eulerConfig.cutoff_frequency_high = 15.4;   
    eulerConfig.cutoff_frequency_low = 0.05;   
    eulerConfig.chrom_attenuation = 0.1;     
    eulerConfig.exaggeration_factor = 100.0;    
    
    // 应用欧拉放大
    Mat amplifiedImage = processFrameToFrame(image, eulerConfig);

    // 计算振幅并显示
    SAMPLE_PRT("Before CalcAndShowAmplitude\n");
    CalcAndShowAmplitude(amplifiedImage);
    SAMPLE_PRT("After CalcAndShowAmplitude\n");
    
    // 使用放大后的图像进行检测
    Mat src = amplifiedImage;
    Mat src1 = src.clone();
    
    Mat dst, edge, gray, hsv;

    dst.create(src1.size(), src1.type()); // Create a matrix of the same type and size as src (dst)

    /*
     * cvtColor运算符用于将图像从一个颜色空间转换到另一个颜色空间
     * The cvtColor operator is used to convert an image from one color space to another color space
     */
    cvtColor(src1, hsv, COLOR_BGR2HSV); // Convert original image to HSV image

    /*
     * 二值化hsv图像，这里是对绿色背景进行二值化，
     * 这个参数可以根据需要调整
     *
     * Binarize the hsv image, here is to binarize the green background,
     * this parameter can be adjusted according to requirements
     */
    inRange(hsv, Scalar(31, 82, 68), Scalar(65, 248, 255), gray); // 31: B, 82: G, 68:R / 65: B, 248:G, 255:R

    /*
     * 使用canny算子进行边缘检测
     * Use canny operator for edge detection
     */
    Canny(gray, gray, 3, 9, 3); // 3: threshold1, 9: threshold2, 3: apertureSize
    vector<vector<Point>> contours;
    findContours(gray, contours, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE, Point());
    SAMPLE_PRT("contours.size():%d\n", contours.size());
    SAMPLE_PRT("12345\n");

    for (int i = 0; i < (int)contours.size(); i++) {
        if (contours.size() > 40) { // 40: contours.size() extremes
            continue;
        }

        Rect ret1 = boundingRect(Mat(contours[i]));
        ret1.x -= 5; // 5: x coordinate translation
        ret1.y -= 5; // 5: y coordinate translation
        ret1.width += 10; // 10: Rectangle width plus 10
        ret1.height += 10; // 10: Rectangle height plus 10

        // 20: Rectangle width and height pixel extremes
        if ((ret1.width > 20) && (ret1.height > 20)) {
            boxs[j].xmin = ret1.x * 3; // 3: optimized value
            boxs[j].ymin = (int)(ret1.y * 2.25); // 2.25: optimized value
            boxs[j].xmax = boxs[j].xmin + ret1.width * 3; // 3: optimized value
            boxs[j].ymax = boxs[j].ymin + (int)ret1.height * 2.25; // 2.25: optimized value
            j++;
        }
    }
    // 25: detect boxesNum
    if (j > 0 && j <= 25) {
        SAMPLE_PRT("box num:%d\n", j);
        MppFrmDrawRects(dstFrm, boxs, j, RGB888_RED, 2); // 2: DRAW_RETC_THICK
    }

    return ret;
}

static std::vector<cv::Mat> buildPyramid(const cv::Mat& frame, const EulerSettings& config)
{
    std::vector<cv::Mat> pyramid;
 
    cv::Mat input;
    frame.convertTo(input, CV_32FC3, 1.0 / 255.0f);
    cv::cvtColor(input, input, cv::COLOR_BGR2Lab);
    
    cv::Mat current = input;
    for (int l = 0; l < config.levels; l++) {
        cv::Mat down, up;
        cv::pyrDown(current, down);
        cv::pyrUp(down, up, current.size());
        pyramid.push_back(current - up);  
        current = down;
    }
    pyramid.push_back(current);  
    pyramid.push_back(input);   
    
    return pyramid;
}


static cv::Mat processEulerFrame(const cv::Mat& inputFrame, const EulerSettings& config)
{

    auto pyramid = buildPyramid(inputFrame, config);
    cv::Mat input = pyramid[config.levels + 1];
    

    if (!g_euler_initialized) {
        for (int l = 0; l < pyramid.size(); l++) {
            g_filtered.push_back(pyramid[l].clone());
            g_low_pass1.push_back(pyramid[l].clone());
            g_low_pass2.push_back(pyramid[l].clone());
        }
        g_euler_initialized = true;
        return input;  
    }
    
    auto w = input.cols, h = input.rows;
    auto delta = config.lambda_c / 8.0 / (1.0 + config.alpha);
    auto lambda = std::sqrt(w * w + h * h) / 3;
    

    for (int level = config.levels; level >= 0; level--) {
        if (level == config.levels || level == 0) {
            g_filtered[level] *= 0;  
            continue;
        }
   
        g_low_pass1[level] = (1 - config.cutoff_frequency_high) * g_low_pass1[level] + 
                             config.cutoff_frequency_high * pyramid[level];
        g_low_pass2[level] = (1 - config.cutoff_frequency_low) * g_low_pass2[level] + 
                             config.cutoff_frequency_low * pyramid[level];
        g_filtered[level] = g_low_pass1[level] - g_low_pass2[level];  // 带通滤波
        
        auto current_alpha = (lambda / delta / 8 - 1) * config.exaggeration_factor;
        g_filtered[level] *= std::min(config.alpha, current_alpha);
        
        lambda /= 2.0;
    }
    
    cv::Mat motion = g_filtered[config.levels];
    for (int level = config.levels - 1; level >= 0; --level) {
        cv::Mat up;
        cv::pyrUp(motion, up, g_filtered[level].size());
        motion = up + g_filtered[level];
    }
    
  
    cv::Mat planes[3];
    cv::split(motion, planes);
    planes[1] *= config.chrom_attenuation;
    planes[2] *= config.chrom_attenuation; 
    cv::merge(planes, 3, motion);
    
    motion = input + motion;
    
    return motion;
}

static cv::Mat processFrameToFrame(const cv::Mat& inputFrame, const EulerSettings& config)
{
    cv::Mat result = processEulerFrame(inputFrame, config);
    
    cv::cvtColor(result, result, cv::COLOR_Lab2BGR);
    result.convertTo(result, CV_8UC3, 255.0, 0);
    
    return result;
}

/*
vibration detect function
*/
HI_S32 tennis_detect::VibrationDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    (void)model;
    int ret = 0;

    Mat image;
    frame2Mat(srcFrm, image);
    if (image.size == 0) {
        SAMPLE_PRT("image is null\n");
        return HI_FAILURE;
    }

    EulerSettings eulerConfig;
    eulerConfig.levels = 4;
    eulerConfig.alpha = 500.0;
    eulerConfig.lambda_c = 16.0;
    eulerConfig.cutoff_frequency_high = 15.4;
    eulerConfig.cutoff_frequency_low = 0.05;
    eulerConfig.chrom_attenuation = 0.1;
    eulerConfig.exaggeration_factor = 100.0;

    Mat amplifiedImage = processFrameToFrame(image, eulerConfig);

    // 只调用统一的振幅计算与显示函数
    CalcAndShowAmplitude(amplifiedImage);

    return ret;
}

static void CalcAndShowAmplitude(const cv::Mat& amplifiedImage)
{
    double signedAmplitude = 0.0;

    // 调试信息
    SAMPLE_PRT("DEBUG: amplifiedImage size: %d x %d, type: %d\n",
        amplifiedImage.cols, amplifiedImage.rows, amplifiedImage.type());  
    SAMPLE_PRT("DEBUG: g_lastVibFrame empty: %d\n", g_lastVibFrame.empty());

    if (!g_lastVibFrame.empty() && g_lastVibFrame.size() == amplifiedImage.size() && g_lastVibFrame.type() == amplifiedImage.type()) {
        cv::Mat diffMat;
        amplifiedImage.convertTo(diffMat, CV_32F);
        cv::Mat lastFrame32F;
        g_lastVibFrame.convertTo(lastFrame32F, CV_32F);
        diffMat = diffMat - lastFrame32F;
        cv::Scalar meanDiff = cv::mean(diffMat);
        signedAmplitude = meanDiff[0];
        SAMPLE_PRT("带符号平均振幅: %f\n", signedAmplitude);
        // 发送到串口
        char sendBuf[64];
        snprintf(sendBuf, sizeof(sendBuf), "Amp: %f\n", signedAmplitude);
        UartSend(uartFd, sendBuf, strlen(sendBuf));
        // 显示到窗口
        cv::imshow("Amplified", amplifiedImage);
        cv::waitKey(1);
    }
    g_lastVibFrame = amplifiedImage.clone();
}