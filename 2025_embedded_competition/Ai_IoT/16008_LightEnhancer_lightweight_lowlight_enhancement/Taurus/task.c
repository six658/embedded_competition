#include <sys/ioctl.h>
#include <sys/prctl.h>

#include "hi_comm_svp.h"    // 神经，sample_comm_svp.h依赖hi_comm_svp.h里定义的类型，但它又不include它。。。

#include "sample_comm.h"
#include "sample_comm_svp.h"

#include "media.h"
#include "utils.h"
#include "nnie.h"
#include "ive_img.h"
#include "vgs_img.h"
#include "model.h"
#include "task.h"

#include <sys/time.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */


HI_BOOL g_bEnhanceThreadStopSignal = HI_FALSE;
pthread_t g_hEnhanceThreadHandle = 0;
HI_BOOL g_bPrePostProcessThreadStopSignal = HI_FALSE;
pthread_t g_hPrePostProcessThreadHandle = 0;

#define BUFFER_SIZE           16    // buffer size for thread name
HI_CHAR acEnhanceThreadName[BUFFER_SIZE] = {0};
HI_CHAR acPrePostProcessThreadName[BUFFER_SIZE] = {0};

VIDEO_FRAME_INFO_S g_astInputFrame[FUSION_NUM] = {0};
VIDEO_FRAME_INFO_S g_astResizeFrame[FUSION_NUM] = {0};
IVE_IMAGE_S g_astImg[FUSION_NUM] = {0};
VIDEO_FRAME_INFO_S g_stResultFrame;

#define UPDATE_FRAME_NUM    1   // frame num of one update for fusion frame queue
int g_s32CollectedFrameNum = 0;
int g_s32UpdateFrameIdx = 0;
HI_BOOL g_bIsFrameQueueFull = HI_FALSE;
HI_BOOL g_bIsFrameQueueReady = HI_FALSE;
HI_BOOL g_bIsInferenceFinished = HI_FALSE;

MODEL_OUT_DEVICE_E g_eOutDevice = MODEL_OUT_MIPI; // model outputs the frame to the selected device
HI_U64 g_u64AlreadyOutputFrameNum = 0;

extern MediaInfo g_MediaInfo;
extern AI_RESULT_S g_aiResult;
extern HI_S32 g_modelInOutWidth;
extern HI_S32 g_modelInOutHeight;
extern SAMPLE_SVP_NNIE_PARAM_S g_param;


static HI_S32 EnhanceAiProcess()
{
    HI_S32 s32Ret;

    Enhance_PRT("Begin Enhance\n");
    s32Ret = ComputeOnImg(g_astImg, FUSION_NUM);   // current size and model: 115ms per image
    SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, EnhanceAiProcess failed with %#x!\n", s32Ret);    
    
    return s32Ret;
}

static HI_VOID* EnhanceMainProc(HI_VOID* arg)
{
    HI_S32 s32Ret;
    struct timeval start, end, start2;
    long seconds, useconds;
    double mtime;
    
    s32Ret = MppFrmCreate(&g_stResultFrame, g_modelInOutWidth, g_modelInOutHeight, PIXEL_FORMAT_YVU_SEMIPLANAR_420, DATA_BITWIDTH_8, COMPRESS_MODE_NONE, 0);
    Enhance_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, ResFrm_alloc_fail, "ResFrm Alloc Fail, ret=%#x", s32Ret);

    while (HI_FALSE == g_bEnhanceThreadStopSignal) {
        gettimeofday(&start2, NULL);
        while(HI_FALSE == g_bIsFrameQueueReady && HI_FALSE == g_bEnhanceThreadStopSignal);  // 加入对ThreadStopSignal的判断，避免GetFrame失败导致的死循环
        gettimeofday(&end, NULL);
        seconds  = end.tv_sec  - start2.tv_sec;  // 秒差
        useconds = end.tv_usec - start2.tv_usec; // 微秒差
        mtime = ((seconds) * 1000 + useconds / 1000.0) + 0.5; // 转换为毫秒
        printf("Wait for fusion frame Elapsed time: %f ms\n", mtime);
        
        gettimeofday(&start, NULL);
        s32Ret = EnhanceAiProcess();
        gettimeofday(&end, NULL);
        seconds  = end.tv_sec  - start.tv_sec;  // 秒差
        useconds = end.tv_usec - start.tv_usec; // 微秒差
        mtime = ((seconds) * 1000 + useconds / 1000.0) + 0.5; // 转换为毫秒
        printf("One frame AiProcess Elapsed time: %f ms\n", mtime);
        
        seconds  = end.tv_sec  - start2.tv_sec;  // 秒差
        useconds = end.tv_usec - start2.tv_usec; // 微秒差
        mtime = ((seconds) * 1000 + useconds / 1000.0) + 0.5; // 转换为毫秒
        printf("Output one frame Elapsed time: %f ms\n", mtime);
    }    

ResFrm_alloc_fail:
    while(g_bIsInferenceFinished);
    MppFrmDestroy(&g_stResultFrame);
    
    return HI_NULL;
}

static HI_VOID* EnhanceEntry(HI_VOID* arg)
{
    if (snprintf_s(acEnhanceThreadName, BUFFER_SIZE, BUFFER_SIZE - 1, "Enhance_Thread") < 0) {
        HI_ASSERT(0);
    }
    prctl(PR_SET_NAME, acEnhanceThreadName);
    return EnhanceMainProc(arg);
}

int EnhanceThreadStart()
{
    return pthread_create(&g_hEnhanceThreadHandle, NULL, EnhanceEntry, NULL);
}

int EnhanceThreadStop()
{
    g_bEnhanceThreadStopSignal = HI_TRUE;
    return pthread_join(g_hEnhanceThreadHandle, NULL);
}

int UpdateFrameQueueAndPostProcess()
{
    HI_S32 s32Ret;
    HI_S32 s32TimeoutMS = 20000;
    
    if(g_bIsInferenceFinished){
        memcpy(g_param.pvVirAddr, (void *)g_param.astSegData[0].astDst[0].u64VirAddr, g_param.u32DstBlobSize);
        s32Ret = FetchImgResult(WITH_PUS);
        SAMPLE_SVP_CHECK_EXPR_TRACE(HI_SUCCESS != s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR, "Error, FetchImgResult failed with %#x!\n", s32Ret);

        if(memcpy_s(g_stResultFrame.stVFrame.u64VirAddr[0], g_modelInOutWidth * g_modelInOutHeight * 3 / 2, 
            g_aiResult.yuvResult.au64VirAddr[0], g_modelInOutWidth * g_modelInOutHeight * 3 / 2) != EOK)
            HI_ASSERT(0);   // current size: 3ms per image
    
        // OrigImgToFrm(&g_aiResult.yuvResult, &g_stResultFrame);   // [Func]:vou_is_video_frame_valid [Line]:4748 [Info]:invalid VB, pool 0, phy_addr[0]:0xb3019000，大概是因为img不是从vb里申请的内存
        g_u64AlreadyOutputFrameNum += 1;
        g_stResultFrame.stVFrame.u32TimeRef = (g_astInputFrame + g_s32UpdateFrameIdx)->stVFrame.u32TimeRef;
        if(g_eOutDevice == MODEL_OUT_MIPI)
            s32Ret = HI_MPI_VO_SendFrame(0, 0, &g_stResultFrame, 1000);
        else if(g_eOutDevice == MODEL_OUT_RTSP)
            s32Ret = HI_MPI_VENC_SendFrame(1, &g_stResultFrame, 1000);
        Enhance_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "VO Send Frame Fail, ret=%x\n", s32Ret);
        g_bIsInferenceFinished = HI_FALSE;
    }
    
    for(int i = 0; i < UPDATE_FRAME_NUM; i++){
        s32Ret = HI_MPI_VPSS_ReleaseChnFrame(g_MediaInfo.vpssGrp, g_MediaInfo.vpssChn0, g_astInputFrame + g_s32UpdateFrameIdx);
        if (HI_SUCCESS != s32Ret)
            Enhance_PRT("Error(%#x), HI_MPI_VPSS_ReleaseChnFrame failed, Grp(%d) chn(%d)!\n",
                s32Ret, g_MediaInfo.vpssGrp, g_MediaInfo.vpssChn0);
        s32Ret = HI_MPI_VPSS_GetChnFrame(g_MediaInfo.vpssGrp, g_MediaInfo.vpssChn0, g_astInputFrame + g_s32UpdateFrameIdx, s32TimeoutMS);
        Enhance_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, "HI_MPI_VPSS_GetChnFrame FAIL, err=%#x, grp=%d, chn=%d\n",
                s32Ret, g_MediaInfo.vpssGrp, g_MediaInfo.vpssChn0);
        g_bIsFrameQueueReady = HI_FALSE;
        MppFrmDestroy(g_astResizeFrame + g_s32UpdateFrameIdx);
        s32Ret = MppFrmResize(g_astInputFrame + g_s32UpdateFrameIdx, g_astResizeFrame + g_s32UpdateFrameIdx, g_modelInOutWidth, g_modelInOutHeight);
        Enhance_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, "for resize FAIL, ret=%x\n", s32Ret);
        s32Ret = FrmToOrigImg(g_astResizeFrame + g_s32UpdateFrameIdx, g_astImg + g_s32UpdateFrameIdx);
        Enhance_CHECK_EXPR_RET(HI_SUCCESS != s32Ret, s32Ret, "for Frm2Img FAIL, ret=%x\n", s32Ret);
        g_bIsFrameQueueReady = HI_TRUE;
        g_s32UpdateFrameIdx = (g_s32UpdateFrameIdx + 1) % FUSION_NUM;
    }
    
    return s32Ret;
}

int FillFrameQueue()
{
    HI_S32 s32Ret;
    HI_S32 s32TimeoutMS = 20000;

    for(int i = 0; i < FUSION_NUM; i++){
        g_s32CollectedFrameNum = i;
        s32Ret = HI_MPI_VPSS_GetChnFrame(g_MediaInfo.vpssGrp, g_MediaInfo.vpssChn0, g_astInputFrame + i, s32TimeoutMS); // 如果用不到原始帧，可以把g_ast换成g_st，不搞数组，节省空间
        Enhance_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Release_frame, "HI_MPI_VPSS_GetChnFrame FAIL, err=%#x, grp=%d, chn=%d\n",
                s32Ret, g_MediaInfo.vpssGrp, g_MediaInfo.vpssChn0);
        s32Ret = MppFrmResize(g_astInputFrame + i, g_astResizeFrame + i, g_modelInOutWidth, g_modelInOutHeight);
        Enhance_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Destroy_frame, "for resize FAIL, ret=%x\n", s32Ret);
        s32Ret = FrmToOrigImg(g_astResizeFrame + i, g_astImg + i);
        Enhance_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, Destroy_frame, "for Frm2Img FAIL, ret=%x\n", s32Ret);
    }
    Enhance_PRT("Get vpss frame success, weight:%d, height:%d\n", g_astInputFrame[0].stVFrame.u32Width, g_astInputFrame[0].stVFrame.u32Height);
    g_bIsFrameQueueFull = HI_TRUE;
    g_bIsFrameQueueReady = HI_TRUE;
    return s32Ret;
Destroy_frame:
    DestroyFusionFrame();
Release_frame:
    ReleaseFusionFrame();
    return s32Ret;
}

int ReleaseFusionFrame()
{
    HI_S32 s32Ret;    
    for(int i = g_s32CollectedFrameNum; i >= 0; i--){
        s32Ret = HI_MPI_VPSS_ReleaseChnFrame(g_MediaInfo.vpssGrp, g_MediaInfo.vpssChn0, g_astInputFrame + i);
        if (HI_SUCCESS != s32Ret)
            Enhance_PRT("Error(%#x), HI_MPI_VPSS_ReleaseChnFrame failed, Grp(%d) chn(%d)!\n",
                s32Ret, g_MediaInfo.vpssGrp, g_MediaInfo.vpssChn0);
    }
    g_bIsFrameQueueFull = HI_FALSE; // 理论上这个状态只变一次，似乎这里就不需要
    g_bIsFrameQueueReady = HI_FALSE;
    return s32Ret;
}

int DestroyFusionFrame()
{
    HI_S32 s32Ret;    
    for(int i = g_s32CollectedFrameNum; i >= 0; i--){
        MppFrmDestroy(g_astResizeFrame + i);
    }
    g_bIsFrameQueueFull = HI_FALSE;
    g_bIsFrameQueueReady = HI_FALSE;
    return s32Ret;
}

static HI_VOID* PrePostProcessMainProc(HI_VOID* arg)
{
    while(HI_FALSE == g_bPrePostProcessThreadStopSignal){
       if(g_bIsFrameQueueFull)  UpdateFrameQueueAndPostProcess();
       else FillFrameQueue();
    }
    if(g_bIsFrameQueueFull){
        DestroyFusionFrame();
        ReleaseFusionFrame();
    }

    return HI_NULL;
}

static HI_VOID* PrePostProcessEntry(HI_VOID* arg)
{
    if (snprintf_s(acPrePostProcessThreadName, BUFFER_SIZE, BUFFER_SIZE - 1, "GFF_Thread") < 0) {
        HI_ASSERT(0);
    }
    prctl(PR_SET_NAME, acPrePostProcessThreadName);
    return PrePostProcessMainProc(arg);
}

int PrePostProcessThreadStart()
{
    return pthread_create(&g_hPrePostProcessThreadHandle, NULL, PrePostProcessEntry, NULL);
}

int PrePostProcessThreadStop()
{
    g_bPrePostProcessThreadStopSignal = HI_TRUE;
    return pthread_join(g_hPrePostProcessThreadHandle, NULL);
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
