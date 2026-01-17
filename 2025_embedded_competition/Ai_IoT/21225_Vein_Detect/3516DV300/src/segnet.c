
#include "sample_nnie_main.h"
#include "sample_nnie.c" 

static HI_VOID *SAMPLE_IVE_MdProc(HI_VOID *pArgs)
{
    HI_S32 s32Ret;
    SAMPLE_IVE_MD_S *pstMd = NULL;
    MD_ATTR_S *pstMdAttr = NULL;
    VIDEO_FRAME_INFO_S stBaseFrmInfo;
    VIDEO_FRAME_INFO_S stExtFrmInfo;
    HI_S32 s32VpssGrp = 0;
    HI_S32 as32VpssChn[] = {VPSS_CHN0, VPSS_CHN1};
    HI_S32 s32MilliSec = SAMPLE_IVE_FRM_TIMEOUT;
    MD_CHN MdChn = 0;
    VO_LAYER voLayer = 0;
    VO_CHN voChn = 0;
    HI_BOOL bInstant = HI_TRUE;
    HI_S32 s32CurIdx = 0;
    HI_BOOL bFirstFrm = HI_TRUE;

    pstMd = (SAMPLE_IVE_MD_S *)(pArgs);
    pstMdAttr = &(pstMd->stMdAttr);

    // 初始化分割网络
    SAMPLE_SVP_NNIE_PARAM_S stNnieParam;
    SAMPLE_SVP_NNIE_SSD_SOFTWARE_PARAM_S stSoftWareParam;
    s32Ret = SAMPLE_SVP_NNIE_Ssd_SoftwareInit(&stNnieParam, &stSoftWareParam);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("SAMPLE_SVP_NNIE_Ssd_SoftwareInit fail,Error(%#x)\n", s32Ret);
        return NULL;
    }

    while (HI_FALSE == s_bStopSignal) {
        s32Ret = HI_MPI_VPSS_GetChnFrame(s32VpssGrp, as32VpssChn[1], &stExtFrmInfo, s32MilliSec);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_GetChnFrame failed, VPSS_GRP(%d), VPSS_CHN(%d)!\n", s32Ret, s32VpssGrp,
                as32VpssChn[1]);
            continue;
        }

        s32Ret = HI_MPI_VPSS_GetChnFrame(s32VpssGrp, as32VpssChn[0], &stBaseFrmInfo, s32MilliSec);
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXT_RELEASE,
            "Error(%#x),HI_MPI_VPSS_GetChnFrame failed, VPSS_GRP(%d), VPSS_CHN(%d)!\n", s32Ret, s32VpssGrp,
            as32VpssChn[0]);

        // 调用分割网络处理
        s32Ret = SAMPLE_SVP_NNIE_Segnet();  // 调用分割网络函数
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("SAMPLE_SVP_NNIE_Segnet fail,Error(%#x)\n", s32Ret);
            goto BASE_RELEASE;
        }

        s32Ret = HI_MPI_VO_SendFrame(voLayer, voChn, &stBaseFrmInfo, s32MilliSec);
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, BASE_RELEASE, "HI_MPI_VO_SendFrame fail,Error(%#x)\n", s32Ret);

    BASE_RELEASE:
        s32Ret = HI_MPI_VPSS_ReleaseChnFrame(s32VpssGrp, as32VpssChn[0], &stBaseFrmInfo);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n", s32Ret, s32VpssGrp,
                as32VpssChn[0]);
        }

    EXT_RELEASE:
        s32Ret = HI_MPI_VPSS_ReleaseChnFrame(s32VpssGrp, as32VpssChn[1], &stExtFrmInfo);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n", s32Ret, s32VpssGrp,
                as32VpssChn[1]);
        }
    }

    return HI_NULL;
}