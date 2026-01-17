//
// Created by cTony on 2025/5/20.
//
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <csignal>
#include <unistd.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>

#include "hi_mipi_tx.h"
#include "sdk.h"
#include "sample_comm.h"

#include "ai_infer_process.h"
#include "pose_detect.h"
#include "vgs_img.h"
#include "base_interface.h"
#include "posix_help.h"
#include "media_ai.h"
#include "media_self.h"
#include "uart.h"

#include "ive_img.h"



using namespace std;

static HI_BOOL s_bAiProcessStopSignal = HI_FALSE;
static HI_BOOL s_bUartProcessStopSignal = HI_FALSE;
static pthread_t g_AiProcessThread = 0;
static pthread_t g_UartProcessThread = 0;
static int g_num = 0;
static AicMediaInfo g_aicPoseMediaInfo = {0};
static AiPlugLib g_poseWorkPlug = {0};
static HI_CHAR poseDetectThreadName[16] = {0};
static HI_CHAR UartThreadName[16] = {0};
static pthread_t threadId = 0;

int uartFd = 0;
char uartReadBuff[2048] = {0}; /* 读取buff大小为2048 */
int RecvLen = 9;
extern int is_send, is_recv;
extern char uartSendBuff[];

static void PoseViCfgSetDev(ViCfg* self, int devId, WDR_MODE_E wdrMode)
{
    HI_ASSERT(self);
    HI_ASSERT((int)wdrMode < WDR_MODE_BUTT);

    self->astViInfo[0].stDevInfo.ViDev = devId;
    self->astViInfo[0].stDevInfo.enWDRMode = wdrMode;
}

static void PoseViCfgSetChn(ViCfg* self, int chnId, PIXEL_FORMAT_E pixFormat,
    VIDEO_FORMAT_E videoFormat, DYNAMIC_RANGE_E dynamicRange)
{
    HI_ASSERT(self);
    HI_ASSERT((int)pixFormat < PIXEL_FORMAT_BUTT);
    HI_ASSERT((int)videoFormat < VIDEO_FORMAT_BUTT);
    HI_ASSERT((int)dynamicRange < DYNAMIC_RANGE_BUTT);

    self->astViInfo[0].stChnInfo.ViChn = chnId;
    self->astViInfo[0].stChnInfo.enPixFormat = pixFormat;
    self->astViInfo[0].stChnInfo.enVideoFormat = videoFormat;
    self->astViInfo[0].stChnInfo.enDynamicRange = dynamicRange;
}

static HI_VOID PoseViPramCfg(HI_VOID)
{
    ViCfgInit(&g_aicPoseMediaInfo.viCfg);
    PoseViCfgSetDev(&g_aicPoseMediaInfo.viCfg, 0, WDR_MODE_NONE);
    ViCfgSetPipe(&g_aicPoseMediaInfo.viCfg, 0, -1, -1, -1);
    g_aicPoseMediaInfo.viCfg.astViInfo[0].stPipeInfo.enMastPipeMode = VI_OFFLINE_VPSS_OFFLINE;   // 设置vi与vpss之间的通信模式（离线-离线）
    PoseViCfgSetChn(&g_aicPoseMediaInfo.viCfg, 0, PIXEL_FORMAT_YVU_SEMIPLANAR_420,
        VIDEO_FORMAT_LINEAR, DYNAMIC_RANGE_SDR8);                                                // 设置vi物理通道数据的像素格式、数据流动方式、动态空间
    g_aicPoseMediaInfo.viCfg.astViInfo[0].stChnInfo.enCompressMode = COMPRESS_MODE_SEG;
}


static HI_VOID PoseStVbParamCfg(VbCfg *self)
{
    memset_s(&g_aicPoseMediaInfo.vbCfg, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
    // 2: The number of buffer pools that can be accommodated in the entire system
    self->u32MaxPoolCnt              = 2;

    /*
     * Get picture buffer size
     */
    g_aicPoseMediaInfo.u32BlkSize = COMMON_GetPicBufferSize(3840,
        2160, SAMPLE_PIXEL_FORMAT, DATA_BITWIDTH_8, COMPRESS_MODE_SEG, DEFAULT_ALIGN);
    self->astCommPool[0].u64BlkSize  = g_aicPoseMediaInfo.u32BlkSize;
    // 10: Number of cache blocks per cache pool. Value range: (0, 10240]
    self->astCommPool[0].u32BlkCnt   = 10;

    /*
     * Get raw buffer size
     */
    g_aicPoseMediaInfo.u32BlkSize = VI_GetRawBufferSize(3840,
        2160, PIXEL_FORMAT_RGB_BAYER_16BPP, COMPRESS_MODE_NONE, DEFAULT_ALIGN);
    self->astCommPool[1].u64BlkSize  = g_aicPoseMediaInfo.u32BlkSize;
    // 4: Number of cache blocks per cache pool. Value range: (0, 10240]
    self->astCommPool[1].u32BlkCnt   = 4;
}


static HI_VOID PoseVpssParamCfg(HI_VOID)
{
    VpssCfgInit(&g_aicPoseMediaInfo.vpssCfg);
    VpssCfgSetGrp(&g_aicPoseMediaInfo.vpssCfg, 0, NULL,
        g_aicPoseMediaInfo.stSize.u32Width, g_aicPoseMediaInfo.stSize.u32Width);
    g_aicPoseMediaInfo.vpssCfg.grpAttr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    // 1920:AICSTART_VI_OUTWIDTH, 1080: AICSTART_VI_OUTHEIGHT
    VpssCfgAddChn(&g_aicPoseMediaInfo.vpssCfg, 1, NULL, 1920, 1080);
    HI_ASSERT(!g_aicPoseMediaInfo.viSess);
}


static HI_VOID PoseStVoParamCfg(VoCfg *self)
{
    SAMPLE_COMM_VO_GetDefConfig(self);
    self->enDstDynamicRange = DYNAMIC_RANGE_SDR8;

    self->enVoIntfType = VO_INTF_HDMI; /* set VO int type */
    self->enIntfSync = VO_OUTPUT_1080P60; /* set VO output information */

    self->enPicSize = g_aicPoseMediaInfo.enPicSize;
}


static HI_VOID PoseDetectAiProcess(VIDEO_FRAME_INFO_S frm, VO_LAYER voLayer, VO_CHN voChn)
{
    int ret;
    pose_detect pose;
    if (GetCfgBool("pose_detect_switch:support_pose_detect", true)) {
        if (g_poseWorkPlug.model == 0) {
            ret = pose.PoseDetectLoad(&g_poseWorkPlug.model);
            if (ret < 0) {
                g_poseWorkPlug.model = 0;
                SAMPLE_CHECK_EXPR_GOTO(ret < 0, POSE_RELEASE, "PoseDetectLoad err, ret=%#x\n", ret);
            }
        }

        VIDEO_FRAME_INFO_S calFrm;
        MppFrmResize(&frm, &calFrm, 640, 384);
        ret = pose.PoseDetectCal(g_poseWorkPlug.model, &calFrm, &frm);
        SAMPLE_CHECK_EXPR_GOTO(ret < 0, POSE_RELEASE, "PoseDetectCal err, ret=%#x\n", ret);

        ret = HI_MPI_VO_SendFrame(voLayer, voChn, &frm, 0);
        SAMPLE_CHECK_EXPR_GOTO(ret != HI_SUCCESS, POSE_RELEASE,
            "HI_MPI_VO_SendFrame err, ret=%#x\n", ret);
        MppFrmDestroy(&calFrm);
    }

    POSE_RELEASE:
        ret = HI_MPI_VPSS_ReleaseChnFrame(g_aicPoseMediaInfo.vpssGrp, g_aicPoseMediaInfo.vpssChn0, &frm);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",
            ret, g_aicPoseMediaInfo.vpssGrp, g_aicPoseMediaInfo.vpssChn0);
    }
}

static HI_VOID* GetVpssChnFramePoseDetect(HI_VOID* arg)
{
    int ret;
    VIDEO_FRAME_INFO_S frm;
    HI_S32 s32MilliSec = 2000;
    VO_LAYER voLayer = 0;
    VO_CHN voChn = 0;

    SAMPLE_PRT("vpssGrp:%d, vpssChn0:%d\n", g_aicPoseMediaInfo.vpssGrp, g_aicPoseMediaInfo.vpssChn0);

    while (HI_FALSE == s_bAiProcessStopSignal) {
        ret = HI_MPI_VPSS_GetChnFrame(g_aicPoseMediaInfo.vpssGrp, g_aicPoseMediaInfo.vpssChn0, &frm, s32MilliSec); // 获取VPSS处理过的图像
        if (ret != 0) {
            SAMPLE_PRT("HI_MPI_VPSS_GetChnFrame FAIL, err=%#x, grp=%d, chn=%d\n",
                ret, g_aicPoseMediaInfo.vpssGrp, g_aicPoseMediaInfo.vpssChn0);
            ret = HI_MPI_VPSS_ReleaseChnFrame(g_aicPoseMediaInfo.vpssGrp, g_aicPoseMediaInfo.vpssChn0, &frm);
            if (ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",
                    ret, g_aicPoseMediaInfo.vpssGrp, g_aicPoseMediaInfo.vpssChn0);
            }
            continue;
        }
        // SAMPLE_PRT("get vpss frame success, width:%d, height:%d\n", frm.stVFrame.u32Width, frm.stVFrame.u32Height);

        if (g_num == 0) {
            ConfBaseInit("./sample_ai.conf"); // 加载配置文件（什么文件？）
            g_num++;
        }
        PoseDetectAiProcess(frm, voLayer, voChn);
    }

    return HI_NULL;
}

static HI_S32 PoseDetectAiThreadProcess(HI_VOID)
{
    HI_S32 s32Ret;
    if (snprintf_s(poseDetectThreadName, sizeof(poseDetectThreadName),
        sizeof(poseDetectThreadName) - 1, "OpencvProcess") < 0) {
        HI_ASSERT(0);
        }
    prctl(PR_SET_NAME, (unsigned long)poseDetectThreadName, 0, 0, 0);
    s32Ret = pthread_create(&g_AiProcessThread, NULL, GetVpssChnFramePoseDetect, NULL);

    return s32Ret;
}

static HI_VOID PauseDoUnloadPoseModel(HI_VOID)
{
    if (GetCfgBool("pose_detect_switch:support_pose_detect", true)) {
        memset_s(&g_poseWorkPlug, sizeof(g_poseWorkPlug), 0x00, sizeof(g_poseWorkPlug));
        ConfBaseExt();
        SAMPLE_PRT("pose detect exit success\n");
        g_num = 0;
    }
}

static HI_VOID* UartListening(HI_VOID* arg)
{
    int ret;
    int readLen = 0;
    uartFd = UartOpenInit();
    SAMPLE_PRT("uart1 open successed\r\n");

    while (HI_FALSE == s_bUartProcessStopSignal) {
        readLen = UartRead(uartFd, uartReadBuff, RecvLen, 200); /* 1000 :time out */
        if (readLen > 0) {
            is_recv = 1;
            // SAMPLE_PRT("Uart read data:%s\r\n", uartReadBuff);
        }
        if (is_send == 1) {
            UartSend(uartFd, uartSendBuff, strlen(uartSendBuff));
            is_send = 0;
        }
    }

    return HI_NULL;
}

static HI_S32 UartThreadProcess(HI_VOID)
{
    HI_S32 s32Ret;
    if (snprintf_s(UartThreadName, sizeof(UartThreadName),
        sizeof(UartThreadName) - 1, "UartProcess") < 0) {
        HI_ASSERT(0);
        }
    prctl(PR_SET_NAME, (unsigned long)UartThreadName, 0, 0, 0);
    s32Ret = pthread_create(&g_UartProcessThread, NULL, UartListening, NULL);

    return s32Ret;
}

static HI_VOID PauseDoUnloadUart(HI_VOID)
{
    UartClose(uartFd);
    uartFd = 0;
    SAMPLE_PRT("pose detect exit success\n");
}

HI_S32 media_self::MEDIA_POSE_DETECT(HI_VOID)
{
    HI_S32 s32Ret;
    HI_S32 fd = 0;

    /*
     * Config VI parameter
     */
    PoseViPramCfg();

    /*
     * Obtain enPicSize through the Sensor type
     */
    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(g_aicPoseMediaInfo.viCfg.astViInfo[0].stSnsInfo.enSnsType,
        &g_aicPoseMediaInfo.enPicSize);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "get pic size by sensor fail, s32Ret=%#x\n", s32Ret);

    /*
     * Get picture size(w*h), according enPicSize
     */
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(g_aicPoseMediaInfo.enPicSize, &g_aicPoseMediaInfo.stSize);
    SAMPLE_PRT("AIC: snsMaxSize=%ux%u\n", g_aicPoseMediaInfo.stSize.u32Width, g_aicPoseMediaInfo.stSize.u32Height);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "get picture size failed, s32Ret=%#x\n", s32Ret);

    /*
     * Config VB parameter
     */
    PoseStVbParamCfg(&g_aicPoseMediaInfo.vbCfg);

    /*
     * VB init & MPI system init
     */
    SAMPLE_COMM_SYS_Exit();
    s32Ret = SAMPLE_COMM_SYS_Init(&g_aicPoseMediaInfo.vbCfg);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "system init failed, s32Ret=%#x\n", s32Ret);

    /*
     * Config VPSS parameter
     */
    PoseVpssParamCfg();
    s32Ret = ViVpssCreate(&g_aicPoseMediaInfo.viSess, &g_aicPoseMediaInfo.viCfg, &g_aicPoseMediaInfo.vpssCfg);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT1, "ViVpss Sess create FAIL, ret=%#x\n", s32Ret);
    g_aicPoseMediaInfo.vpssGrp = 0;
    g_aicPoseMediaInfo.vpssChn0 = 1;

    /*
     * Config VO parameter
     */
    PoseStVoParamCfg(&g_aicPoseMediaInfo.voCfg);

    /*
     * Start VO to MIPI lcd
     */
    // s32Ret = SampleCommVoStartMipi(&g_aicPoseMediaInfo.voCfg);
    // SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT1, "start vo FAIL. s32Ret: 0x%x\n", s32Ret);
    s32Ret = SAMPLE_COMM_VO_StartVO(&g_aicPoseMediaInfo.voCfg);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT1, "start vo (HDMI) FAIL. s32Ret: 0x%x\n", s32Ret);

    /*
     * Create work thread to run ...
     */
    s32Ret = PoseDetectAiThreadProcess();
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "ai proccess thread creat fail:%s\n", strerror(s32Ret));
    s32Ret = UartThreadProcess();
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "Uart proccess thread creat fail:%s\n", strerror(s32Ret));
    PAUSE();
    s_bAiProcessStopSignal = HI_TRUE;
    s_bUartProcessStopSignal = HI_TRUE;
    /*
     * Waiting for the end of a thread, the operation of synchronization between threads
     */
    pthread_join(g_AiProcessThread, nullptr);
    pthread_join(g_UartProcessThread, nullptr);
    g_AiProcessThread = 0;
    g_UartProcessThread = 0;
    PauseDoUnloadPoseModel();
    PauseDoUnloadUart();

    // SAMPLE_COMM_VPSS_UnBind_VO(g_aicPoseMediaInfo.vpssGrp,
    //     g_aicPoseMediaInfo.vpssChn0, g_aicPoseMediaInfo.voCfg.VoDev, 0);
    // SAMPLE_VO_DISABLE_MIPITx(fd);
    // SampleCloseMipiTxFd(fd);
    SAMPLE_COMM_VO_StopVO(&g_aicPoseMediaInfo.voCfg);
    system("echo 0 > /sys/class/gpio/gpio55/value");

EXIT1:
    VpssStop(&g_aicPoseMediaInfo.vpssCfg);
    SAMPLE_COMM_VI_UnBind_VPSS(g_aicPoseMediaInfo.viCfg.astViInfo[0].stPipeInfo.aPipe[0],
        g_aicPoseMediaInfo.viCfg.astViInfo[0].stChnInfo.ViChn, g_aicPoseMediaInfo.vpssGrp);
    ViStop(&g_aicPoseMediaInfo.viCfg);
    SAMPLE_COMM_VO_StopVO(&g_aicPoseMediaInfo.voCfg);
    free(g_aicPoseMediaInfo.viSess);
EXIT:
    SAMPLE_COMM_VO_StopVO(&g_aicPoseMediaInfo.voCfg);
    SAMPLE_COMM_SYS_Exit();
    return s32Ret;
}