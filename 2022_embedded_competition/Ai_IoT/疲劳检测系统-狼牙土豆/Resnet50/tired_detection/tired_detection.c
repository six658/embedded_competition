#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <sys/prctl.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "posix_help.h"
#include "audio_aac_adp.h"
#include "base_interface.h"
#include "hisignalling.h"
#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* End of #ifdef __cplusplus */

#define MODEL_FILE_TIRED_DETECTION "/userdata/data/nnie_model/detection/tired_detection.wk" // Open source model conversion
#define BUFFER_SIZE 16
#define DETECT_OBJ_MAX 32 // buffer size
    int uartFd = 0;
    static IVE_IMAGE_S img;
    static uintptr_t g_tiredModel = 0;

    HI_S32 TiredDetectionLoadModel(uintptr_t *model)
    {
        SAMPLE_SVP_NNIE_CFG_S *self = NULL;
        HI_S32 ret;
        HI_CHAR audioThreadName[BUFFER_SIZE] = {0};

        ret = ResnetCreate(&self, MODEL_FILE_TIRED_DETECTION);
        SAMPLE_PRT("laod tired detection model, ret:%d\n", ret);

        *model = ret < 0 ? 0 : (uintptr_t)self;

        /* uart open init */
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
    /* hand gesture recognition info */
    static void HandDetectFlag(const HI_FLOAT *yaw_pitch)
    {
        HI_CHAR *gestureName = NULL;

        TiredDetectType tired_type = NotTired;

        if (yaw_pitch[0] > 0 && yaw_pitch[1] > 0)
        {
            tired_type = IsTired;
        }
        else
        {
            tired_type = NotTired;
        }

        UartSendRead(uartFd, tired_type); 
        SAMPLE_PRT("tired detect success\n");
    }
    static HI_S32 TiredDetect(uintptr_t model, IVE_IMAGE_S *srcYuv)
    {
        SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S *)model;
        HI_FLOAT yaw_pitch[2];
        int ret = ResnetCalImg(self, srcYuv, yaw_pitch);
        if (ret < 0)
        {
            SAMPLE_PRT("Tired detect ResnetCalImg FAIL, for cal FAIL, ret:%d\n", ret);
            return ret;
        }
        //处理得到的数据
        HandDetectFlag(yaw_pitch);

        return ret;
    }
    HI_S32 TiredDetectCal(IVE_IMAGE_S *srcYuv)
    {
        int ret = TiredDetect(g_tiredModel, srcYuv);
        return ret;
    }

    /* YUV video frame to RGB ive image */
    int FrmToRgbImg(VIDEO_FRAME_INFO_S *srcFrm, IVE_DST_IMAGE_S *dstImg)
    {
        HI_ASSERT(srcFrm && dstImg);
        const static int chnNum = 3;
        IVE_HANDLE iveHnd;
        IVE_SRC_IMAGE_S srcImg;
        HI_BOOL finish;
        int ret;

        if (memset_s(&srcImg, sizeof(srcImg), 0, sizeof(srcImg)) != EOK)
        {
            HI_ASSERT(0);
        }
        srcImg.u32Width = srcFrm->stVFrame.u32Width;
        srcImg.u32Height = srcFrm->stVFrame.u32Height;

        PIXEL_FORMAT_E enPixelFormat = srcFrm->stVFrame.enPixelFormat;
        if (enPixelFormat == PIXEL_FORMAT_YVU_SEMIPLANAR_420)
        {
            srcImg.enType = IVE_IMAGE_TYPE_YUV420SP;
        }
        else if (enPixelFormat == PIXEL_FORMAT_YVU_SEMIPLANAR_422)
        {
            srcImg.enType = IVE_IMAGE_TYPE_YUV422SP;
        }
        else
        {
            HI_ASSERT(0);
            return -1;
        }

        // Copy the addresses of the 3 channels separately
        for (int i = 0; i < chnNum; i++)
        {
            srcImg.au64PhyAddr[i] = srcFrm->stVFrame.u64PhyAddr[i];
            srcImg.au64VirAddr[i] = srcFrm->stVFrame.u64VirAddr[i];
            srcImg.au32Stride[i] = srcFrm->stVFrame.u32Stride[i];
        }

        ret = IveImgCreate(dstImg, IVE_IMAGE_TYPE_U8C3_PLANAR, srcImg.u32Width, srcImg.u32Height);
        SAMPLE_CHECK_EXPR_RET(HI_SUCCESS != ret, ret, "Error(%#x), IveImgCreate failed!\n", ret);

        IVE_CSC_CTRL_S stCSCCtrl = {IVE_CSC_MODE_PIC_BT601_YUV2RGB};
        ret = HI_MPI_IVE_CSC(&iveHnd, &srcImg, dstImg, &stCSCCtrl, HI_TRUE);
        SAMPLE_CHECK_EXPR_GOTO(HI_SUCCESS != ret, FAIL, "Error(%#x), HI_MPI_IVE_CSC failed!\n", ret);

        ret = HI_MPI_IVE_Query(iveHnd, &finish, HI_TRUE);
        SAMPLE_CHECK_EXPR_GOTO(HI_SUCCESS != ret, FAIL, "Error(%#x), HI_MPI_IVE_Query failed!\n", ret);
        return ret;

    FAIL:
        IveImgDestroy(dstImg);
        return ret;
    }

    //传进的是resize之后的数据和原图像，原图像可以作处理之后输出
    HI_S32 TiredDetecionCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
    {
        SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S *)model;
        HI_S32 resLen = 0;
        int objNum;
        int ret;
        int num = 0;

        ret = FrmToOrigImg((VIDEO_FRAME_INFO_S *)srcFrm, &img);
        SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "tired detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

        // ret = FrmToRgbImg((VIDEO_FRAME_INFO_S *)srcFrm, &img);
        // LOGI("VIDEO_FRAME_INFO_S====width:%d, height:%d, entype:%d\n",
        //      frm.stVFrame.u32Width, frm.stVFrame.u32Height, frm.stVFrame.enPixelFormat);
        // LOGI("IVE_IMAGE_S====width:%d, height:%d, entype:%d\n", img.u32Width, img.u32Height, img.enType);
        SAMPLE_CHECK_EXPR_RET(HI_SUCCESS != ret, "Error(%#x), FrmToRgbImg failed!\n", ret);

        objNum = TiredDetect(model, &img); // Send IMG to the detection net for reasoning

        //后处理
        // for (int i = 0; i < objNum; i++) {
        //     cnnBoxs[i] = objs[i].box;
        //     RectBox *box = &objs[i].box;
        //     RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
        //         dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        //     SAMPLE_PRT("yolo2_out: {%d, %d, %d, %d}\n", box->xmin, box->ymin, box->xmax, box->ymax);
        //     boxs[i] = *box;
        // }
        // biggestBoxIndex = GetBiggestHandIndex(boxs, objNum);
        // SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

        // // When an object is detected, a rectangle is drawn in the DSTFRM
        // if (biggestBoxIndex >= 0) {
        //     objBoxs[0] = boxs[biggestBoxIndex];
        //     MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_GREEN, DRAW_RETC_THICK); // Target hand objnum is equal to 1

        //     for (int j = 0; (j < objNum) && (objNum > 1); j++) {
        //         if (j != biggestBoxIndex) {
        //             remainingBoxs[num++] = boxs[j];
        //             // others hand objnum is equal to objnum -1
        //             MppFrmDrawRects(dstFrm, remainingBoxs, objNum - 1, RGB888_RED, DRAW_RETC_THICK);
        //         }
        //     }

        //     // Crop the image to classification network
        // ret = ImgYuvCrop(&img, &imgIn, &cnnBoxs[biggestBoxIndex]);
        // SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "ImgYuvCrop FAIL, ret=%#x\n", ret);

        // if ((imgIn.u32Width >= WIDTH_LIMIT) && (imgIn.u32Height >= HEIGHT_LIMIT)) {
        //     COMPRESS_MODE_E enCompressMode = srcFrm->stVFrame.enCompressMode;
        //     ret = OrigImgToFrm(&imgIn, &frmIn);
        //     frmIn.stVFrame.enCompressMode = enCompressMode;
        //     SAMPLE_PRT("crop u32Width = %d, img.u32Height = %d\n", imgIn.u32Width, imgIn.u32Height);
        //     ret = MppFrmResize(&frmIn, &frmDst, IMAGE_WIDTH, IMAGE_HEIGHT);
        //     ret = FrmToOrigImg(&frmDst, &imgDst);
        //     ret = CnnCalU8c1Img(self,  &imgDst, numInfo, sizeof(numInfo) / sizeof((numInfo)[0]), &resLen);
        //     SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "CnnCalU8c1Img FAIL, ret=%#x\n", ret);
        //     HI_ASSERT(resLen <= sizeof(numInfo) / sizeof(numInfo[0]));
        //     HandDetectFlag(numInfo[0]);
        //     MppFrmDestroy(&frmDst);
        // }
        // IveImgDestroy(&img);
        return ret;
    }
    HI_S32 TiredDetectionUnloadModel(uintptr_t model)
    {
        // CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
        SAMPLE_PRT("unload tired detect model success\n");

        // if (GetCfgBool("audio_player:support_audio", true)) {
        //     SkPairDestroy(&g_stmChn);
        //     SAMPLE_PRT("SkPairDestroy success\n");
        //     g_bAudioProcessStopSignal = HI_TRUE;
        //     pthread_join(g_audioProcessThread, NULL);
        //     g_audioProcessThread = 0;
        // }

        return HI_SUCCESS;
    }
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
