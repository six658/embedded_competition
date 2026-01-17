#include "venc_ai.h"
#include "sample_comm.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

int VENC_H265_H264()
{
    HI_S32 s32Ret;
    PIC_SIZE_E      enSize[2]     = {PIC_D1_MIPI, PIC_D1_MIPI};
    HI_S32          s32ChnNum     = 2;
    VENC_CHN        VencChn[2]    = {0, 1};
    HI_U32          u32Profile[2] = {0, 0};
    PAYLOAD_TYPE_E  enPayLoad[2]  = {PT_H265, PT_H264};
    VENC_GOP_MODE_E enGopMode = VENC_GOPMODE_NORMALP;
    VENC_GOP_ATTR_S stGopAttr;
    SAMPLE_RC_E     enRcMode = SAMPLE_RC_CBR;
    HI_BOOL         bRcnRefShareBuf = HI_TRUE;

    /******************************************
    start stream venc
    ******************************************/
    s32Ret = SAMPLE_COMM_VENC_GetGopAttr(enGopMode, &stGopAttr);
    if (HI_SUCCESS != s32Ret)
    {
        return HI_FAILURE;
    }

   /***encode h.265 **/
    s32Ret = SAMPLE_COMM_VENC_Start(VencChn[0], enPayLoad[0], enSize[0], enRcMode, u32Profile[0], bRcnRefShareBuf, &stGopAttr);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
        return s32Ret;
    }

    /***encode h.264 **/
    s32Ret = SAMPLE_COMM_VENC_Start(VencChn[1], enPayLoad[1], enSize[1], enRcMode, u32Profile[1], bRcnRefShareBuf, &stGopAttr);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Venc Start failed for %#x!\n", s32Ret);
        goto EXIT_VENC_H265_STOP;
    }

    /******************************************
     stream save process (事实上没有save)
    ******************************************/
    s32Ret = SAMPLE_COMM_VENC_StartGetStream(VencChn, s32ChnNum);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_PRT("Start Venc failed!\n");
        goto EXIT_VENC_H264_STOP;
    }

    return s32Ret;

EXIT_VENC_H264_STOP:
    SAMPLE_COMM_VENC_Stop(VencChn[1]);
EXIT_VENC_H265_STOP:
    SAMPLE_COMM_VENC_Stop(VencChn[0]);

    return s32Ret;
}

int StopVenc()
{
    int s32Ret = HI_SUCCESS;
    SAMPLE_COMM_VENC_StopGetStream();
    SAMPLE_COMM_VENC_Stop(1);
    SAMPLE_COMM_VENC_Stop(0);
    return s32Ret;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
