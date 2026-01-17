/*
 * Copyright (c) 2023 HiSilicon (Shanghai) Technologies CO., LIMITED.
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
#include <cstdlib>
#include <opencv2/opencv.hpp>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <string>
#include <vector>
#include "tennis_detect.h"

#include "sample_comm_nnie.h"
#include "sample_comm_ive.h"
#include "sample_media_ai.h"
#include "vgs_img.h"
#include "misc_util.h"
#include "hisignalling.h"

using namespace std;
using namespace cv;

static IVE_SRC_IMAGE_S pstSrc;
static IVE_DST_IMAGE_S pstDst;
static IVE_CSC_CTRL_S stCscCtrl;

int uartFd_cv = 0;

bool swapcontoursflag(vector<Point> contours1, vector<Point> contours2);
void sortcontours(vector<vector<Point>>& contours);
void funcmatchTemplate(Mat roi, int);
void showinfo(int index);

static HI_VOID deleteFiles(const std::string& folderPath)
{
	std::string command = "rm -rf " + folderPath + "/*";
	std::system(command.c_str());
}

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

// static HI_S32 Matframe2(Mat &srcMat, VIDEO_FRAME_INFO_S *dstFrame)
// {
//     HI_U32 dstFrame->stVFrame.u32Width = srcMat.weight();
//     HI_U32 dstFrame->stVFrame.u32Height = srcMat.height();
//     int bufLen = w * h * 3;
//     HI_U8 *srcRGB = NULL;
//     IPC_IMAGE dstImage;
//     if (yuvFrame2rgb(srcFrame, &dstImage) != HI_SUCCESS) {
//         SAMPLE_PRT("yuvFrame2rgb err\n");
//         return HI_FAILURE;
//     }
//     srcRGB = (HI_U8 *)dstImage.u64VirAddr;
//     dstMat.create(h, w, CV_8UC3);
//     memcpy_s(dstMat.data, bufLen * sizeof(HI_U8), srcRGB, bufLen * sizeof(HI_U8));
//     HI_MPI_SYS_MmzFree(dstImage.u64PhyAddr, (void *)&(dstImage.u64VirAddr));
//     return HI_SUCCESS;
// }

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

/*
 * 车牌识别推理
 * license plate recognition calculation
 */
HI_S32 tennis_detect::TennisDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    (void)model;
    int ret = 0;

    uartFd_cv = UartOpenInit();
	char *begin = "a";
	UartSend(uartFd_cv, (char*)begin, strlen(begin));
	cout<<"{";

    Mat image;
    frame2Mat(srcFrm, image);
    if (image.size == 0) {
        SAMPLE_PRT("image is null\n");
        return HI_FAILURE;
    }
    
    // cout << "OpenCV version: " << CV_VERSION << endl;

    Mat img = image;
	Mat dst;
	
	//cout << img.size() << endl;
	resize(img, img, Size(440, 140));
	//cout << img.size() << endl;

	// 灰度图
	cvtColor(img, dst, COLOR_BGR2GRAY);
	//	show("gray", dst);

	// 二值图
	threshold(dst, dst, 125, 255, THRESH_BINARY);
	//	show("thresh", dst);

	// 开运算
	Mat kernel = getStructuringElement(0, Size(2, 3));
	morphologyEx(dst, dst, MORPH_CLOSE, kernel, Point(-1, -1), 5);
	//	show("open", dst);

	// Canny算子
	Canny(dst, dst, 100, 200);
	//	show("canny", dst);

	// 轮廓检测
	vector<vector<Point>> contours;
	vector<Vec4i> hierarchy;
	Mat dstcopy;
	dst.copyTo(dstcopy);
	findContours(dstcopy, contours, hierarchy, RETR_EXTERNAL, CHAIN_APPROX_SIMPLE, Point());
	//drawContours(img, contours, -1, Scalar(0, 0, 255), 1);

    // cout<<"sortcontours begin"<<endl;
	// sortcontours(contours);
    // cout<<"sortcontours end"<<endl;

	// 最大外接矩形
	for (int i = 0, j = 0; i < contours.size(); i++)
	{
		Rect rect = boundingRect(contours[i]);
		//cout << i << "\theight:" << rect.height << "\t" << "width:" << rect.width << endl;
		//cout << i << "\tx:" << rect.x <<endl;

		if (rect.height > 1.8*rect.width && rect.height >= 90)
		{
			//rectangle(img, rect, Scalar(0, 0, 255), 2, LINE_4, 0);

			// 符合条件，截取输出
			int x = rect.x;				// 左上角 x 坐标
			int y = rect.y;				// 左上角 y 坐标
			int width = rect.width;		// 截取区域宽度
			int height = rect.height;	// 截取区域高度

			Rect roi(x, y, width, height);

			// 使用矩形区域对象来截取图像的一部分
			Mat croppedImage = img(roi);

			resize(croppedImage, croppedImage, Size(20, 20));
			cvtColor(croppedImage, croppedImage, COLOR_BGR2GRAY);
			threshold(croppedImage, croppedImage, 125, 255, THRESH_BINARY);

			funcmatchTemplate(croppedImage, j++);
		}
	}

    // SAMPLE_PRT("cv success\n");

	char *end = "b";
	UartSend(uartFd_cv, (char*)end, strlen(end));
	cout<<"}"<<endl;

    return ret;
}

bool swapcontoursflag(vector<Point> contours1, vector<Point> contours2)
{
	bool ret = true;

    cout<<"swapcontoursflag begin"<<endl;

	Rect rect1 = boundingRect(contours1);
	Rect rect2 = boundingRect(contours2);

	if (rect1.x < rect2.x) ret = false;

	return ret;
}

void sortcontours(vector<vector<Point>>& contours)
{
	vector<Rect> rect;

    cout<<"sort begin"<<endl;

	for (int i = 0; i < contours.size() - 1; i++)
	{
        cout<<"i ok"<<endl;
		for (int j = 0; j < contours.size() - i; j++)
		{
            cout<<"j ok"<<endl;
			if (swapcontoursflag(contours[j], contours[j + 1]))
			{
				contours[j].swap(contours[j + 1]);

                cout<<"swapcontours success"<<endl;
			}
		}
	}
}

void funcmatchTemplate(Mat roi, int position)
{
	const int num_char = 36;
	double score[num_char] = { 0 };
	double max = -1;
	int index = 0;
	int template_method = TM_SQDIFF_NORMED;
	string tempaddr = "/userdata/models/test/";

	if (position == 0) goto a;
	else if (position == 1) goto b;
	else goto c;
a:
	for (int i = 34; i < num_char; i++)
	{
		for (int j = 1; j <= 20; j++)
		{
			Mat TEMPLATE, result;

			TEMPLATE = imread(tempaddr + to_string(i + 1) + "/0 (" + to_string(j) + ")" + ".png");
            if(TEMPLATE.empty())
            {
                cout<<"template empty"<<endl;
                return;
            }

			cvtColor(TEMPLATE, TEMPLATE, COLOR_BGR2GRAY);
			threshold(TEMPLATE, TEMPLATE, 10, 255, THRESH_BINARY);

			double minVal, maxVal;

			//show("roi", roi);
			//show("temp", TEMPLATE);

			matchTemplate(roi, TEMPLATE, result, TM_CCOEFF);
			minMaxLoc(result, &minVal, &maxVal);

			//cout << "maxVal:" << maxVal << endl;

			score[i] += maxVal;

			//cout << "score[" << i << "] = " << score[i] << endl;
		}

		if (score[i] > max)
		{
			max = score[i];
			index = i;
			//cout << index << "\tmax:" << max << endl;
		}
	}
	showinfo(index);
	goto end;
b:
	for (int i = 10; i < 34; i++)
	{
		for (int j = 1; j <= 20; j++)
		{
			Mat TEMPLATE, result;

			TEMPLATE = imread(tempaddr + to_string(i + 1) + "/0 (" + to_string(j) + ")" + ".png");

			cvtColor(TEMPLATE, TEMPLATE, COLOR_BGR2GRAY);
			threshold(TEMPLATE, TEMPLATE, 10, 255, THRESH_BINARY);

			double minVal, maxVal;

			//show("roi", roi);
			//show("temp", TEMPLATE);

			matchTemplate(roi, TEMPLATE, result, TM_CCOEFF);
			minMaxLoc(result, &minVal, &maxVal);

			//cout << "maxVal:" << maxVal << endl;

			score[i] += maxVal;

			//cout << "score[" << i << "] = " << score[i] << endl;
		}

		if (score[i] > max)
		{
			max = score[i];
			index = i;
			//cout << index << "\tmax:" << max << endl;
		}
	}
	showinfo(index);
	goto end;
c:
	for (int i = 0; i < 34; i++)
	{
		for (int j = 1; j <= 20; j++)
		{
			Mat TEMPLATE, result;

			TEMPLATE = imread(tempaddr + to_string(i + 1) + "/0 (" + to_string(j) + ")" + ".png");

			cvtColor(TEMPLATE, TEMPLATE, COLOR_BGR2GRAY);
			threshold(TEMPLATE, TEMPLATE, 10, 255, THRESH_BINARY);

			double minVal, maxVal;

			//show("roi", roi);
			//show("temp", TEMPLATE);

			matchTemplate(roi, TEMPLATE, result, TM_CCOEFF);
			minMaxLoc(result, &minVal, &maxVal);

			//cout << "maxVal:" << maxVal << endl;

			score[i] += maxVal;

			//cout << "score[" << i << "] = " << score[i] << endl;
		}

		if (score[i] > max)
		{
			max = score[i];
			index = i;
			//cout << index << "\tmax:" << max << endl;
		}
	}
	showinfo(index);
	goto end;

end:
	return;
}

void showinfo(int index)
{
	char* info = NULL;

	switch (index) {
	case 0u:
		info = "0";
		break;
	case 1u:
		info = "1";
		break;
	case 2u:
		info = "2";
		break;
	case 3u:
		info = "3";
		break;
	case 4u:
		info = "4";
		break;
	case 5u:
		info = "5";
		break;
	case 6u:
		info = "6";
		break;
	case 7u:
		info = "7";
		break;
	case 8u:
		info = "8";
		break;
	case 9u:
		info = "9";
		break;
	case 10u:
		info = "A";
		break;
	case 11u:
		info = "B";
		break;
	case 12u:
		info = "C";
		break;
	case 13u:
		info = "D";
		break;
	case 14u:
		info = "E";
		break;
	case 15u:
		info = "F";
		break;
	case 16u:
		info = "G";
		break;
	case 17u:
		info = "H";
		break;
	case 18u:
		info = "J";
		break;
	case 19u:
		info = "K";
		break;
	case 20u:
		info = "L";
		break;
	case 21u:
		info = "M";
		break;
	case 22u:
		info = "N";
		break;
	case 23u:
		info = "P";
		break;
	case 24u:
		info = "Q";
		break;
	case 25u:
		info = "R";
		break;
	case 26u:
		info = "S";
		break;
	case 27u:
		info = "T";
		break;
	case 28u:
		info = "U";
		break;
	case 29u:
		info = "V";
		break;
	case 30u:
		info = "W";
		break;
	case 31u:
		info = "X";
		break;
	case 32u:
		info = "Y";
		break;
	case 33u:
		info = "Z";
		break;
	case 34u:
		info = "e";
		break;
	case 35u:
		info = "l";
		break;
	default:
		info = "";
		break;
	}

	cout<<info;
    // if (uartFd_cv < 0) {
    //         printf("uart1 open failed\r\n");
    // } else {
    //     printf("uart1 open successed\r\n");
    // }
	UartSend(uartFd_cv, (char*)info, strlen(info));
	// HisignallingMsgSend(uartFd_cv, (char*)info, strlen(info));
}