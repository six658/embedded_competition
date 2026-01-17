#include <iostream>
#include <sys/time.h>
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>

#include "hi_comm_ive.h"
#include "sample_comm_nnie.h"
#include "sample_comm_ive.h"
#include "sample_media_ai.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
// #include "hisignalling.h"

#include "common.h"
#include "ntp_client.h"
#include "status_judgment.h"
#include "ai_infer_process.h"
#include "yolo_post.h"
#include "parking_detect.h"
#include "yolov3_detect.h"
#include "yolov5_detect.h"
#include "platenet_ocr.h"

#define MODEL_FILE_YOLOV3    "/userdata/models/yolov3_detect.wk" // darknet framework wk model
#define MODEL_FILE_YOLOV5    "/userdata/models/yolov5_car_plate.wk" // darknet framework wk model
#define MODEL_FILE_PLATENET    "/userdata/models/platenet_ocr.wk" // darknet framework wk model

#define DETECT_FRM_WIDTH     416
#define DETECT_FRM_HEIGHT    416
#define DRAW_RETC_THICK    2

using namespace std;
using namespace cv;

extern AiPlugLib g_workPlug_yolo;
extern AiPlugLib g_workPlug_platenet;

extern cv::Mat Parking_Mat;
extern char PostParkingName[BUFFER_SIZE];
extern ParkingObject PostParkingInfo;
extern int Parking_flag;
extern pthread_mutex_t post_img_lock;

static IVE_SRC_IMAGE_S pstSrc_orgin;
static IVE_DST_IMAGE_S pstDst_orgin;
static IVE_CSC_CTRL_S stCscCtrl_orgin;
static IVE_SRC_IMAGE_S pstSrc_crop;
static IVE_DST_IMAGE_S pstDst_crop;
static IVE_CSC_CTRL_S stCscCtrl_crop;

typedef struct
{
    RectBox rectbox;
    int label;
    float conf;
}ObjectInfo;

static HI_VOID IveImageParamCfgFrame(IVE_SRC_IMAGE_S *pstSrc, IVE_DST_IMAGE_S *pstDst,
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

static HI_VOID IveImageParamCfgImage(IVE_SRC_IMAGE_S *pstSrc, IVE_DST_IMAGE_S *pstDst,
    IVE_IMAGE_S *srcImage)
{
    pstSrc->enType = IVE_IMAGE_TYPE_YUV420SP;
    pstSrc->au64VirAddr[0] = srcImage->au64VirAddr[0];
    pstSrc->au64VirAddr[1] = srcImage->au64VirAddr[1];
    pstSrc->au64VirAddr[2] = srcImage->au64VirAddr[2]; // 2: Image data virtual address

    pstSrc->au64PhyAddr[0] = srcImage->au64PhyAddr[0];
    pstSrc->au64PhyAddr[1] = srcImage->au64PhyAddr[1];
    pstSrc->au64PhyAddr[2] = srcImage->au64PhyAddr[2]; // 2: Image data physical address

    pstSrc->au32Stride[0] = srcImage->au32Stride[0];
    pstSrc->au32Stride[1] = srcImage->au32Stride[1];
    pstSrc->au32Stride[2] = srcImage->au32Stride[2]; // 2: Image data span

    pstSrc->u32Width = srcImage->u32Width;
    pstSrc->u32Height = srcImage->u32Height;

    pstDst->enType = IVE_IMAGE_TYPE_U8C3_PACKAGE;
    pstDst->u32Width = pstSrc->u32Width;
    pstDst->u32Height = pstSrc->u32Height;
    pstDst->au32Stride[0] = pstSrc->au32Stride[0];
    pstDst->au32Stride[1] = 0;
    pstDst->au32Stride[2] = 0; // 2: Image data span
}

static HI_S32 YUVFrame2RGB(VIDEO_FRAME_INFO_S *srcFrame, IPC_IMAGE *dstImage)
{
    IVE_HANDLE hIveHandle;
    HI_S32 s32Ret = 0;
    stCscCtrl_orgin.enMode = IVE_CSC_MODE_PIC_BT709_YUV2RGB; // IVE_CSC_MODE_VIDEO_BT601_YUV2RGB
    IveImageParamCfgFrame(&pstSrc_orgin, &pstDst_orgin, srcFrame);

    s32Ret = HI_MPI_SYS_MmzAlloc_Cached(&pstDst_orgin.au64PhyAddr[0], (void **)&pstDst_orgin.au64VirAddr[0],
        "User", HI_NULL, pstDst_orgin.u32Height*pstDst_orgin.au32Stride[0] * 3); // 3: multiple
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst_orgin.au64PhyAddr[0], (void *)pstDst_orgin.au64VirAddr[0]);
        SAMPLE_PRT("HI_MPI_SYS_MmzFree err\n");
        return s32Ret;
    }

    s32Ret = HI_MPI_SYS_MmzFlushCache(pstDst_orgin.au64PhyAddr[0], (void *)pstDst_orgin.au64VirAddr[0],
        pstDst_orgin.u32Height*pstDst_orgin.au32Stride[0] * 3); // 3: multiple
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst_orgin.au64PhyAddr[0], (void *)pstDst_orgin.au64VirAddr[0]);
        return s32Ret;
    }

    // 3: multiple
    memset_s((void *)pstDst_orgin.au64VirAddr[0], pstDst_orgin.u32Height*pstDst_orgin.au32Stride[0] * 3,
        0, pstDst_orgin.u32Height*pstDst_orgin.au32Stride[0] * 3); // 3: multiple
    HI_BOOL bInstant = HI_TRUE;

    s32Ret = HI_MPI_IVE_CSC(&hIveHandle, &pstSrc_orgin, &pstDst_orgin, &stCscCtrl_orgin, bInstant);
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst_orgin.au64PhyAddr[0], (void *)pstDst_orgin.au64VirAddr[0]);
        return s32Ret;
    }

    s32Ret = HI_MPI_IVE_CSC(&hIveHandle, &pstSrc_orgin, &pstDst_orgin, &stCscCtrl_orgin, bInstant);
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst_orgin.au64PhyAddr[0], (void *)pstDst_orgin.au64VirAddr[0]);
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

    dstImage->u64PhyAddr = pstDst_orgin.au64PhyAddr[0];
    dstImage->u64VirAddr = pstDst_orgin.au64VirAddr[0];
    dstImage->u32Width = pstDst_orgin.u32Width;
    dstImage->u32Height = pstDst_orgin.u32Height;
    dstImage->u32Stride = pstDst_orgin.au32Stride[0];

    return HI_SUCCESS;
}

static HI_S32 YUVImage2RGB(IVE_IMAGE_S *srcImage, IPC_IMAGE *dstImage)
{
    IVE_HANDLE hIveHandle;
    HI_S32 s32Ret = 0;
    stCscCtrl_crop.enMode = IVE_CSC_MODE_PIC_BT709_YUV2RGB; // IVE_CSC_MODE_VIDEO_BT601_YUV2RGB
    IveImageParamCfgImage(&pstSrc_crop, &pstDst_crop, srcImage);

    s32Ret = HI_MPI_SYS_MmzAlloc_Cached(&pstDst_crop.au64PhyAddr[0], (void **)&pstDst_crop.au64VirAddr[0],
        "User", HI_NULL, pstDst_crop.u32Height*pstDst_crop.au32Stride[0] * 3); // 3: multiple
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst_crop.au64PhyAddr[0], (void *)pstDst_crop.au64VirAddr[0]);
        SAMPLE_PRT("HI_MPI_SYS_MmzFree err\n");
        return s32Ret;
    }

    s32Ret = HI_MPI_SYS_MmzFlushCache(pstDst_crop.au64PhyAddr[0], (void *)pstDst_crop.au64VirAddr[0],
        pstDst_crop.u32Height*pstDst_crop.au32Stride[0] * 3); // 3: multiple
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst_crop.au64PhyAddr[0], (void *)pstDst_crop.au64VirAddr[0]);
        return s32Ret;
    }
    // 3: multiple
    memset_s((void *)pstDst_crop.au64VirAddr[0], pstDst_crop.u32Height*pstDst_crop.au32Stride[0] * 3,
        0, pstDst_crop.u32Height*pstDst_crop.au32Stride[0] * 3); // 3: multiple
    HI_BOOL bInstant = HI_TRUE;

    s32Ret = HI_MPI_IVE_CSC(&hIveHandle, &pstSrc_crop, &pstDst_crop, &stCscCtrl_crop, bInstant);
    if (HI_SUCCESS != s32Ret) {
        HI_MPI_SYS_MmzFree(pstDst_crop.au64PhyAddr[0], (void *)pstDst_crop.au64VirAddr[0]);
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

    dstImage->u64PhyAddr = pstDst_crop.au64PhyAddr[0];
    dstImage->u64VirAddr = pstDst_crop.au64VirAddr[0];
    dstImage->u32Width = pstDst_crop.u32Width;
    dstImage->u32Height = pstDst_crop.u32Height;
    dstImage->u32Stride = pstDst_crop.au32Stride[0];

    return HI_SUCCESS;
}

static HI_S32 ResizeFrame2Mat(VIDEO_FRAME_INFO_S *srcFrame, Mat &dstMat, uint32_t dstWidth, uint32_t dstHeight)
{
    HI_U32 ret;
    HI_U32 w, h;
    int bufLen;
    HI_U8 *srcRGB = NULL;
    IPC_IMAGE dstImage;
    VIDEO_FRAME_INFO_S resizeFrm;

    // 对原始视频流进行缩放
    ret = MppFrmResize(srcFrame, &resizeFrm, dstWidth, dstHeight);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret,"for resize FAIL, ret=%x\n", ret);

    // 将缩放后的视频流转成RGB图像
    if (YUVFrame2RGB(&resizeFrm, &dstImage) != HI_SUCCESS) {
        SAMPLE_PRT("YUVFrame2RGB err\n");
        return HI_FAILURE;
    }

    // 将RGB图像转成Mat格式
    w = dstImage.u32Width;
    h = dstImage.u32Height;
    srcRGB = (HI_U8 *)dstImage.u64VirAddr;
    dstMat.create(h, w, CV_8UC3);
    for (size_t i = 0; i < h; i++)
        memcpy_s(dstMat.data + (i * w * 3), w * 3 * sizeof(HI_U8), srcRGB + (i * 3 *dstImage.u32Stride), w * 3 * sizeof(HI_U8));

    // 释放内存
    HI_MPI_SYS_MmzFree(dstImage.u64PhyAddr, (void *)&(dstImage.u64VirAddr));
    MppFrmDestroy(&resizeFrm);
    return HI_SUCCESS;
}

static HI_S32 CropFrame2Mat(VIDEO_FRAME_INFO_S *srcFrame, Mat &dstMat, RectBox *CropBox)
{
    HI_S32 ret;
    int bufLen;
    HI_U8 *srcRGB = NULL;
    VIDEO_FRAME_INFO_S resizeFrm;
    IVE_IMAGE_S img;
    IVE_IMAGE_S img_crop;

    // 对视频流进行缩放
    ret = MppFrmResize(srcFrame, &resizeFrm, AICSTART_VI_OUTWIDTH, AICSTART_VI_OUTHEIGHT);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "for resize FAIL, ret=%x\n", ret);

    // 将视频流转为YUV格式图像

    ret = FrmToOrigImg(&resizeFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "for Frm2Img FAIL, ret=%x\n", ret);

    // 判断CropBox的大小
    RectBox YUVCropBox;
    static HI_U32 crop_flag_w = 0;
    static HI_U32 crop_flag_h = 0;
    HI_U32 yuv_crop_w = 0;
    HI_U32 yuv_crop_h = 0;

    yuv_crop_w = CropBox->xmax - CropBox->xmin;
    yuv_crop_h = CropBox->ymax - CropBox->ymin;
    if (yuv_crop_w % HI_OVEN_BASE) {
        CropBox->xmax++;
        yuv_crop_w++;
    }
    if (yuv_crop_h % HI_OVEN_BASE) {
        CropBox->ymax++;
        yuv_crop_h++;
    }
    // SAMPLE_PRT("CropBox w=%d h=%d\n", yuv_crop_w, yuv_crop_h);

    if (yuv_crop_w < 64)
    {
        yuv_crop_w = 64;
        crop_flag_w = 1;
    }
    if (yuv_crop_h < 64)
    {
        yuv_crop_h = 64;
        crop_flag_h = 1;
    }

    if (crop_flag_w == 1 || crop_flag_h == 1)
    {
        YUVCropBox.xmin = CropBox->xmin - (yuv_crop_w/3);
        YUVCropBox.ymin = CropBox->ymin - (yuv_crop_h/3);
        YUVCropBox.xmax = YUVCropBox.xmin + yuv_crop_w + (yuv_crop_w/3);
        YUVCropBox.ymax = YUVCropBox.ymin + yuv_crop_h + (yuv_crop_h/3);
    }
    else
    {
        YUVCropBox.xmin = CropBox->xmin;
        YUVCropBox.ymin = CropBox->ymin;
        YUVCropBox.xmax = YUVCropBox.xmin + yuv_crop_w;
        YUVCropBox.ymax = YUVCropBox.ymin + yuv_crop_h;
    }
    // SAMPLE_PRT("YUVCropBox xmin=%d xmax=%d ymin=%d ymax=%d\n", YUVCropBox.xmin, YUVCropBox.xmax, YUVCropBox.ymin, YUVCropBox.ymax);

    // 对YUV图像进行裁剪

    ret = ImgYuvCrop(&img, &img_crop, &YUVCropBox);
    SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "ImgYuvCrop FAIL, ret=%x\n", ret);

    // 把YUV图像转为RGB图像
    IPC_IMAGE dstImage;
    if (YUVImage2RGB(&img_crop, &dstImage) != HI_SUCCESS) {
        SAMPLE_PRT("yuvImage2rgb err\n");
        return HI_FAILURE;
    }

    HI_U32 rgb_crop_w, rgb_crop_h;
    // 将RGB图像转为Mat格式
    rgb_crop_w = dstImage.u32Width;
    rgb_crop_h = dstImage.u32Height;
    // SAMPLE_PRT("dstImage w=%d h=%d\n", rgb_crop_w, rgb_crop_h);
    srcRGB = (HI_U8 *)dstImage.u64VirAddr;

    if (crop_flag_w == 1 || crop_flag_h == 1)
    {
        cv::Mat resMat;
        resMat.create(rgb_crop_h, rgb_crop_w, CV_8UC3);
        for (HI_S32 i = 0; i < rgb_crop_h; i++)
            memcpy_s(resMat.data + (i * rgb_crop_w * 3 * sizeof(HI_U8)), rgb_crop_w * 3 * sizeof(HI_U8), srcRGB + (i * 3 * dstImage.u32Stride * sizeof(HI_U8)), rgb_crop_w * 3 * sizeof(HI_U8));

        HI_U32 res_crop_w, res_crop_h;
        res_crop_w = CropBox->xmax - CropBox->xmin;
        res_crop_h = CropBox->ymax - CropBox->ymin;
        // SAMPLE_PRT("roi w=%d h=%d\n", res_crop_w, res_crop_h);
        cv::Rect roi((yuv_crop_w/4), (yuv_crop_h/4), res_crop_w+(yuv_crop_w/12), res_crop_h+(yuv_crop_h/12));  // (x, y, width, height)
        dstMat = resMat(roi);
        // SAMPLE_PRT("crop success\n");
    }
    else
    {
        dstMat.create(rgb_crop_h, rgb_crop_w, CV_8UC3);
        for (HI_S32 i = 0; i < rgb_crop_h; i++)
            memcpy_s(dstMat.data + (i * rgb_crop_w * 3 * sizeof(HI_U8)), rgb_crop_w * 3 * sizeof(HI_U8), srcRGB + (i * 3 * dstImage.u32Stride * sizeof(HI_U8)), rgb_crop_w * 3 * sizeof(HI_U8));
    }

    // 释放内存
    HI_MPI_SYS_MmzFree(dstImage.u64PhyAddr, (void *)&(dstImage.u64VirAddr));
    MppFrmDestroy(&resizeFrm);

    return HI_SUCCESS;
}

HI_S32 parking_detect::ParkingDetectLoad(HI_VOID)
{
    HI_S32 ret;
    yolov5_detect yolov5;
    platenet_ocr platenet;
    
    ret = yolov5.Yolo5DetectLoadModel(MODEL_FILE_YOLOV5);
    
    if (ret != HI_SUCCESS)
    {
        SAMPLE_PRT("Load detect model faild\n");
    }
    ret = platenet.PlateNetLoadModel(MODEL_FILE_PLATENET);
    if (ret != HI_SUCCESS)
    {
        SAMPLE_PRT("Load detect model faild\n");
    }

    return ret;
}

HI_S32 parking_detect::ParkingDetectUnload(HI_VOID)
{
    yolov5_detect yolov5;
    yolov5.Yolo5DetectUnloadModel();
    platenet_ocr platenet;
    platenet.PlateNetUnloadModel();
    SAMPLE_PRT("Unload detect model and lprnet model success\n");

    return 0;
}

HI_S32 parking_detect::ParkingDetectCal(VIDEO_FRAME_INFO_S *srcFrm)
{
    int ret = 0;
    int time_use = 0;
    yolov5_detect yolov5;
    platenet_ocr platenet;

    Mat origin_image;
    std::vector<Object> yolo_results;
    std::vector<int> ocr_results;
    // struct timeval start,end;

    // yolo车辆检测开始
    // gettimeofday(&start,NULL);

    // 将视频流缩放至yolo网络输入图片大小
    ResizeFrame2Mat(srcFrm, origin_image, DETECT_FRM_WIDTH, DETECT_FRM_HEIGHT);
    if (origin_image.size == 0) {
        SAMPLE_PRT("origin_image is null\n");
        return HI_FAILURE;
    }

    // 将缩放后发图片放入网络检测
    ret = yolov5.Yolo5DetectCal(origin_image, yolo_results);
    // SAMPLE_PRT("********Yolo5DetectCal result num %d********\n",ret);
    // yolo车辆检测结束
    origin_image.release();

    // 打印检测结果
    if (yolo_results.size() > 0)
    {
        for (size_t i = 0; i < yolo_results.size(); i++)
        {
            ObjectInfo car_obj;

            car_obj.rectbox.xmin = (int)yolo_results[i].bbox.x;
            car_obj.rectbox.ymin = (int)yolo_results[i].bbox.y;
            car_obj.rectbox.xmax = (int)(yolo_results[i].bbox.x + yolo_results[i].bbox.width);
            car_obj.rectbox.ymax = (int)(yolo_results[i].bbox.y + yolo_results[i].bbox.height);
            car_obj.conf = yolo_results[i].confidence;
            car_obj.label = yolo_results[i].class_label;

            if (car_obj.label == CLS_CAR)
            {
                // SAMPLE_PRT("---car %.3f %d %d %d %d---\n", car_obj.conf, car_obj.rectbox.xmin, car_obj.rectbox.ymin, car_obj.rectbox.xmax, car_obj.rectbox.ymax);               
                
                ret  = CrossOrNotNew(&car_obj.rectbox);
                int parking_index = ret;

                if (parking_index >= 0)
                {
                    for (size_t j = 0; j < yolo_results.size(); j++)
                    {
                        ObjectInfo plate_obj;

                        plate_obj.rectbox.xmin = (int)yolo_results[j].bbox.x;
                        plate_obj.rectbox.ymin = (int)yolo_results[j].bbox.y;
                        plate_obj.rectbox.xmax = (int)(yolo_results[j].bbox.x + yolo_results[j].bbox.width);
                        plate_obj.rectbox.ymax = (int)(yolo_results[j].bbox.y + yolo_results[j].bbox.height);
                        plate_obj.conf = yolo_results[j].confidence;
                        plate_obj.label = yolo_results[j].class_label;

                        if (plate_obj.label == CLS_PLATE)
                        {
                            // SAMPLE_PRT("---plate %.3f %d %d %d %d---\n", plate_obj.conf, plate_obj.rectbox.xmin, plate_obj.rectbox.ymin, plate_obj.rectbox.xmax, plate_obj.rectbox.ymax);

                            if (plate_obj.rectbox.xmin > car_obj.rectbox.xmin && plate_obj.rectbox.ymin > car_obj.rectbox.ymin && plate_obj.rectbox.xmax < car_obj.rectbox.xmax && plate_obj.rectbox.ymax < car_obj.rectbox.ymax)
                            {
                                if (Init_Parking.Object[parking_index].ParkingStatus == CarStatus_IN)
                                {
                                    Mat crop_image;
                                    CropFrame2Mat(srcFrm, crop_image, &plate_obj.rectbox);
                                    ret = platenet.PlateNetCal(crop_image, ocr_results);
                                    
                                    int buf_len = 0;
                                    char* plate_num = Init_Parking.Object[parking_index].carobject.number_plate;
                                    memset(plate_num, 0, BUFFER_SIZE);

                                    for (size_t k = 0; k < ocr_results.size(); ++k) 
                                    {
                                        ret = sprintf(plate_num + buf_len,"%s",plate_chr[ocr_results[k]]);
                                        buf_len += ret;
                                    }
                                    crop_image.release();
                                }

                                Get_Local_Time(Init_Parking.Object[parking_index].ParkingTime);
                                Init_Parking.Object[parking_index].carobject.CarCoordinates.xmin = car_obj.rectbox.xmin;
                                Init_Parking.Object[parking_index].carobject.CarCoordinates.ymin = car_obj.rectbox.ymin;
                                Init_Parking.Object[parking_index].carobject.CarCoordinates.xmax = car_obj.rectbox.xmax;
                                Init_Parking.Object[parking_index].carobject.CarCoordinates.ymax = car_obj.rectbox.ymax;

                                if (Parking_flag == 0 && Init_Parking.Object[parking_index].ParkingStatus != PostParkingInfo.ParkingStatus)
                                {
                                    pthread_mutex_lock(&post_img_lock);
                        
                                    // 将视频流缩放至post要求大小
                                    ResizeFrame2Mat(srcFrm, Parking_Mat, POST_FRM_WIDTH, POST_FRM_HEIGHT);
                                    if (Parking_Mat.size == 0) {
                                        SAMPLE_PRT("Parking_Mat is null\n");
                                        return HI_FAILURE;
                                    }

                                    memset(PostParkingName, 0, BUFFER_SIZE);
                                    memcpy(PostParkingName, Init_Parking.ParkingName, strlen(Init_Parking.ParkingName));
                                    PostParkingInfo.ParkingID = Init_Parking.Object[parking_index].ParkingID;
                                    PostParkingInfo.ParkingStatus = Init_Parking.Object[parking_index].ParkingStatus;
                                    memset(PostParkingInfo.carobject.number_plate, 0, BUFFER_SIZE);
                                    memcpy(PostParkingInfo.carobject.number_plate, Init_Parking.Object[parking_index].carobject.number_plate,strlen(Init_Parking.Object[parking_index].carobject.number_plate));
                                    memset(PostParkingInfo.ParkingTime, 0, BUFFER_SIZE);
                                    memcpy(PostParkingInfo.ParkingTime, Init_Parking.Object[parking_index].ParkingTime,strlen(Init_Parking.Object[parking_index].ParkingTime));
                                    PostParkingInfo.carobject.CarCoordinates.xmin = Init_Parking.Object[parking_index].carobject.CarCoordinates.xmin;
                                    PostParkingInfo.carobject.CarCoordinates.ymin = Init_Parking.Object[parking_index].carobject.CarCoordinates.ymin;
                                    PostParkingInfo.carobject.CarCoordinates.xmax = Init_Parking.Object[parking_index].carobject.CarCoordinates.xmax;
                                    PostParkingInfo.carobject.CarCoordinates.ymax = Init_Parking.Object[parking_index].carobject.CarCoordinates.ymax;

                                    Parking_flag = 1;

                                    pthread_mutex_unlock(&post_img_lock);
                                }
                            }
                        }
                    }
                }   
            }
        }
    }

    // gettimeofday(&end,NULL);
    // time_use = (end.tv_sec - start.tv_sec)*1000000 + (end.tv_usec - start.tv_usec);   //us
    // SAMPLE_PRT("********ParkingDetectCal time use %d us********\n",time_use);

    return HI_SUCCESS;
}
