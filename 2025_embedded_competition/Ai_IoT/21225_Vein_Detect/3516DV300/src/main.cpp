#include <ctime>
#include <iostream>
#include <opencv2/opencv.hpp>
#include "frangi.h"

#include "hi_comm_ive.h"
#include "hi_ive.h"
#include "mpi_ive.h"
#include "mpi_sys.h"

#include "hi_debug.h"
#include "smp_color_space_convert.h"
#include "sdk.h"
#include "sample_comm_ive.h"
#include "sample_vio.h"

extern "C" {
#include "camera.h"
}

extern int OrigImgToFrm(const IVE_IMAGE_S *img, VIDEO_FRAME_INFO_S* frm);
extern int FrmToU8c1Img(const VIDEO_FRAME_INFO_S* frm, IVE_IMAGE_S *img);
extern int configHistStruct(IVE_EQUALIZE_HIST_CTRL_S *pstEqualizeHistCtrl);

using namespace cv;

int main()
{
    HI_S32 s32Ret;
    // 初始化摄像头结构体
    Camera cam = {0};

    // 初始化摄像头设备
    if (camera_init(&cam, "/dev/video0", WIDTH, HEIGHT) != 0) {
        std::cerr << "Failed to initialize camera" << std::endl;
        return -1;
    }

    // 开始捕获
    if (camera_start(&cam) != 0) {
        std::cerr << "Failed to start camera" << std::endl;
        camera_cleanup(&cam);
        return -1;
    }

    float r = 1.4;
    int p;

    IVE_HANDLE iveHnd;

    VIDEO_FRAME_INFO_S* frm;

    IVE_IMAGE_S *oriImg;
    s32Ret = SAMPLE_COMM_IVE_CreateImage(oriImg, IVE_IMAGE_TYPE_YUV420SP, WIDTH, HEIGHT);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "SAMPLE_COMM_IVE_CreateImage oriImg FAIL, ret=%x\n", s32Ret);

    IVE_IMAGE_S *grayImg;
    s32Ret = SAMPLE_COMM_IVE_CreateImage(grayImg, IVE_IMAGE_TYPE_U8C1, WIDTH, HEIGHT);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "SAMPLE_COMM_IVE_CreateImage grayImg FAIL, ret=%x\n", s32Ret);

    IVE_IMAGE_S *histImg;
    s32Ret = SAMPLE_COMM_IVE_CreateImage(histImg, IVE_IMAGE_TYPE_U8C1, WIDTH, HEIGHT);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "SAMPLE_COMM_IVE_CreateImage histImg FAIL, ret=%x\n", s32Ret);

    IVE_IMAGE_S *binImg;
    s32Ret = SAMPLE_COMM_IVE_CreateImage(binImg, IVE_IMAGE_TYPE_U8C1, WIDTH, HEIGHT);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "SAMPLE_COMM_IVE_CreateImage binImg FAIL, ret=%x\n", s32Ret);

    
    sdk_init();

    SAMPLE_VIO_ViOnlineVpssOfflineRoute(0);

    while (true) {
        // 捕获一帧数据
        unsigned char *frame_data = nullptr;
        size_t frame_size = 0;

        double cpu_time_used;

        // if (camera_capture_frame(&cam, &frame_data, &frame_size) != 0) {
        //     std::cerr << "Failed to capture frame" << std::endl;
        //     break;
        // }
        s32Ret = SAMPLE_COMM_IVE_ReadFromCamera(&cam, oriImg);

        s32Ret = OrigImgToFrm(oriImg, frm);
        SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "OrigImgToFrm, ret=%x\n", s32Ret);

        s32Ret = FrmToU8c1Img(frm, grayImg);
        SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "FrmToU8c1Img, ret=%x\n", s32Ret);

        IVE_EQUALIZE_HIST_CTRL_S *pstEqualizeHistCtrl;
        configHistStruct(pstEqualizeHistCtrl);
        HI_MPI_IVE_EqualizeHist(&iveHnd,grayImg,histImg,pstEqualizeHistCtrl,HI_FALSE);

        IVE_THRESH_CTRL_S *pstThrCtrl;
        pstThrCtrl->enMode = IVE_THRESH_MODE_BINARY;
        pstThrCtrl->u8LowThr = 117;
        pstThrCtrl->u8HighThr = 246;
        HI_MPI_IVE_Thresh(&iveHnd,histImg,binImg,pstThrCtrl,HI_FALSE);

        s32Ret = OrigImgToFrm(binImg, frm);
        SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "for Frm2Img FAIL, ret=%x\n", s32Ret);

        s32Ret = HI_MPI_VPSS_SendFrame(0, 0, frm, 0);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x), HI_MPI_VPSS_SendFrame failed!\n", s32Ret);
        }

    }

    // SampleIveFrmToRgbImgToYuv();

    // 释放资源
    camera_stop(&cam);
    camera_cleanup(&cam);

    sdk_exit();
    std::cout << "\nsdk exit success\n" ;

    return 0;
}