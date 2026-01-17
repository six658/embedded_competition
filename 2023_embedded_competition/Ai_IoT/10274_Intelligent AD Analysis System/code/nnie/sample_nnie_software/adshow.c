#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <math.h>

#include "hi_comm_vo.h"
#include "mpi_vo.h"
#include "hi_comm_ive.h"
#include "sample_comm_ive.h"
#include "sample_comm.h"
#include "sdk.h"
#include "ive_img.h"
#include "hi_debug.h"

#define IMG_FULL_CHN    3 // Full channel / three channel, for YUV444, RGB888

/*
 * Sample实现将IVE image格式转成video frame格式
 * Sample implements converting IVE image format into video frame format
 */

typedef struct HiSampleIveColorSpaceConvInfo {
    IVE_SRC_IMAGE_S stSrc;
    FILE* pFpSrc;
    FILE* pFpDst;
} SampleIveColorSpaceConvInfo;

static SampleIveColorSpaceConvInfo g_stColorSpaceInfo;
static SAMPLE_VO_CONFIG_S voconfig = {0};
static VB_CONFIG_S vbconfig={0};
/*
 * 销毁IVE image
 * Destory IVE image
 */
// void IveImgDestroy(IVE_IMAGE_S* img)
// {
//     for (int i = 0; i < IMG_FULL_CHN; i++) {
//         if (img->au64PhyAddr[0] && img->au64VirAddr[0]) {
//             HI_MPI_SYS_MmzFree(img->au64PhyAddr[i], (void*)((uintptr_t)img->au64VirAddr[i]));
//             img->au64PhyAddr[i] = 0;
//             img->au64VirAddr[i] = 0;
//         }
//     }
//     if (memset_s(img, sizeof(*img), 0, sizeof(*img)) != EOK) {
//         HI_ASSERT(0);
//     }
// }

/*
 * 函数：色彩转换去初始化
 * function : color convert uninit
 */
static HI_VOID SampleIveColorConvertUninit(SampleIveColorSpaceConvInfo* pstColorConvertInfo)
{
    IveImgDestroy(&pstColorConvertInfo->stSrc);

    IVE_CLOSE_FILE(pstColorConvertInfo->pFpSrc);
    IVE_CLOSE_FILE(pstColorConvertInfo->pFpDst);
}

/*
 * 函数：色彩转换初始化
 * function : color convert init
 */
static HI_S32 SampleIveColorConvertInit(SampleIveColorSpaceConvInfo* g_stColorSpaceInfo,
    HI_CHAR* pchSrcFileName, HI_CHAR* pchDstFileName, HI_U32 u32Width, HI_U32 u32Height)
{
    HI_S32 s32Ret;

    memset_s(g_stColorSpaceInfo, sizeof(SampleIveColorSpaceConvInfo), 0, sizeof(SampleIveColorSpaceConvInfo));

    s32Ret = SAMPLE_COMM_IVE_CreateImage(&g_stColorSpaceInfo->stSrc, IVE_IMAGE_TYPE_YUV420SP, u32Width, u32Height);
    SAMPLE_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, COLOR_CONVERT_INIT_FAIL,
        "Error(%#x), Create Src Image failed!\n", s32Ret);

    s32Ret = HI_FAILURE;
    g_stColorSpaceInfo->pFpSrc = fopen(pchSrcFileName, "rb");
    SAMPLE_CHECK_EXPR_GOTO(HI_NULL == g_stColorSpaceInfo->pFpSrc, COLOR_CONVERT_INIT_FAIL,
        "Error, Open file %s failed!\n", pchSrcFileName);

    g_stColorSpaceInfo->pFpDst = fopen(pchDstFileName, "wb");
    SAMPLE_CHECK_EXPR_GOTO(HI_NULL == g_stColorSpaceInfo->pFpDst, COLOR_CONVERT_INIT_FAIL,
        "Error, Open file %s failed!\n", pchDstFileName);

    s32Ret = HI_SUCCESS;

COLOR_CONVERT_INIT_FAIL:

    if (HI_SUCCESS != s32Ret) {
        SampleIveColorConvertUninit(g_stColorSpaceInfo);
    }
    return s32Ret;
}
static HI_S32 SampleIveReadFile(SampleIveColorSpaceConvInfo* g_stColorSpaceInfo)
{
    HI_S32 s32Ret = SAMPLE_COMM_IVE_ReadFile(&(g_stColorSpaceInfo->stSrc), g_stColorSpaceInfo->pFpSrc);
    SAMPLE_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, "Error(%#x), Read src file failed!\n", s32Ret);
    return s32Ret;
}

/*
 * IVE_IMAGE_S格式转成VIDEO_FRAME_INFO_S格式
 * 复制数据指针，不复制数据
 *
 * IVE image to video frame.
 * Copy the data pointer, do not copy the data.
 */
// int OrigImgToFrm(const IVE_IMAGE_S *img, VIDEO_FRAME_INFO_S* frm)
// {
//     static const int chnNum = 2;
//     IVE_IMAGE_TYPE_E enType = img->enType;
//     if (memset_s(frm, sizeof(*frm), 0, sizeof(*frm)) != EOK) {
//         HI_ASSERT(0);
//     }

//     frm->stVFrame.u32Width = img->u32Width;
//     frm->stVFrame.u32Height = img->u32Height;

//     if (enType == IVE_IMAGE_TYPE_YUV420SP) {
//         frm->stVFrame.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
//     } else if (enType == IVE_IMAGE_TYPE_YUV422SP) {
//         frm->stVFrame.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_422;
//     } else {
//         HI_ASSERT(0);
//         return -1;
//     }

//     for (int i = 0; i < chnNum; i++) {
//         frm->stVFrame.u64PhyAddr[i] = img->au64PhyAddr[i];
//         frm->stVFrame.u64VirAddr[i] = img->au64VirAddr[i];
//         frm->stVFrame.u32Stride[i] = img->au32Stride[i];
//     }
//     return 0;
// }

VIDEO_FRAME_INFO_S SampleIveOrigImgToFrm(HI_CHAR* pchSrcFileName)
{
    HI_U16 u32Width = 1920;
    HI_U16 u32Height = 1080;

    //HI_CHAR* pchSrcFileName = "./data/input/color_convert_img/UsePic_1920_1080_420.yuv";
    HI_CHAR achDstFileName[IVE_FILE_NAME_LEN];
    VIDEO_FRAME_INFO_S frm;
    HI_S32 s32Ret;
    /*
     * 初始化g_stColorSpaceInfo结构体
     * Initialize the g_stColorSpaceInfo structure
     */
    memset_s(&g_stColorSpaceInfo, sizeof(g_stColorSpaceInfo), 0, sizeof(g_stColorSpaceInfo));
    SAMPLE_COMM_IVE_CheckIveMpiInit();

    if (snprintf_s(achDstFileName, sizeof(achDstFileName), sizeof(achDstFileName) - 1,
        "complete_%s.yuv", "ive_to_video") < 0) {
        HI_ASSERT(0);
    }

    s32Ret = SampleIveColorConvertInit(&g_stColorSpaceInfo, pchSrcFileName, achDstFileName, u32Width, u32Height);
    SAMPLE_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CONVERT_FAIL,
        "Error(%#x), SampleIveColorConvertInit failed!\n", s32Ret);

    s32Ret = SampleIveReadFile(&g_stColorSpaceInfo);
    SAMPLE_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CONVERT_FAIL, "Error(%#x), SampleIveReadFile failed!\n", s32Ret);

    s32Ret = OrigImgToFrm(&g_stColorSpaceInfo.stSrc, &frm);
    SAMPLE_PRT("IVE_IMAGE_S====width:%d, height:%d, entype:%d\n",
        g_stColorSpaceInfo.stSrc.u32Width, g_stColorSpaceInfo.stSrc.u32Height, g_stColorSpaceInfo.stSrc.enType);
    SAMPLE_PRT("VIDEO_FRAME_INFO_S====width:%d, height:%d, entype:%d\n",
        frm.stVFrame.u32Width, frm.stVFrame.u32Height, frm.stVFrame.enPixelFormat);
    SAMPLE_PRT("congratulate origImgToFrm success\n");
    SAMPLE_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, CONVERT_FAIL, "Error(%#x), OrigImgToFrm failed!\n", s32Ret);

    memset_s(&frm, sizeof(VIDEO_FRAME_INFO_S), 0, sizeof(VIDEO_FRAME_INFO_S));
    SampleIveColorConvertUninit(&g_stColorSpaceInfo);
    memset_s(&g_stColorSpaceInfo, sizeof(g_stColorSpaceInfo), 0, sizeof(g_stColorSpaceInfo));
    
    return frm;
CONVERT_FAIL:
    SAMPLE_COMM_IVE_IveMpiExit();
}

HI_VOID StVbParamCfg(VB_CONFIG_S *self)
{
    memset_s(&vbconfig, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
    // 2: The number of buffer pools that can be accommodated in the entire system
    self->u32MaxPoolCnt              = 128;

    /*
     * 获取一帧图片的buffer大小
     * Get picture buffer size
     */
    self->astCommPool[0].u64BlkSize  = COMMON_GetPicBufferSize(1920, 1080,
        SAMPLE_PIXEL_FORMAT, DATA_BITWIDTH_8, COMPRESS_MODE_SEG, DEFAULT_ALIGN);
    // 10: Number of cache blocks per cache pool. Value range: (0, 10240]
    self->astCommPool[0].u32BlkCnt   = 10;

    /*
     * 获取raw buffer的大小
     * Get raw buffer size
     */
    self->astCommPool[1].u64BlkSize  = VI_GetRawBufferSize(1920, 1080,
        PIXEL_FORMAT_RGB_BAYER_16BPP, COMPRESS_MODE_NONE, DEFAULT_ALIGN);
    // 4: Number of cache blocks per cache pool. Value range: (0, 10240]
    self->astCommPool[1].u32BlkCnt   = 4;
}
void main(){
    sdk_init();
    VO_LAYER voLayer = 0;
    VO_CHN voChn = 0;
    HI_S32 s32Ret = HI_SUCCESS;
    const HI_S32 s32MilliSec = -1; /* 20000ms timeout */
    HI_CHAR* pchSrcFileName = "./data/input/color_convert_img/UsePic_1920_1080_420.yuv";
    VIDEO_FRAME_INFO_S adfrm;
    //SAMPLE_VO_CONFIG_S voconfig = {0};
    //VB_CONFIG_S vbconfig={0};
    
    StVbParamCfg(&vbconfig);
    s32Ret = SAMPLE_COMM_SYS_Init(&vbconfig);
    SAMPLE_COMM_VO_GetDefConfig(&voconfig);
    voconfig.enPicSize = PIC_1080P;
    SAMPLE_COMM_VO_StartVO(&voconfig);
    adfrm = SampleIveOrigImgToFrm(pchSrcFileName); 
    s32Ret = HI_MPI_VO_SendFrame(voLayer, voChn, &adfrm, s32MilliSec);
        // SAMPLE_CHECK_EXPR_GOTO(HI_SUCCESS!=s32Ret, BASE_RELEASE,
        //     "HI_MPI_VO_SendFrame failed, Error(%#x)!\n", s32Ret);
    //s32Ret = HI_MPI_VO_GetScreenFrame(voLayer,&adfrm, s32MilliSec);
    SAMPLE_COMM_VO_StopVO(&voconfig);
    
    sdk_exit();
}