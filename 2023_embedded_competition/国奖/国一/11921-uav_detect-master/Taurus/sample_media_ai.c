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

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/prctl.h>

#include "hi_mipi_tx.h"
#include "sdk.h"
#include "sample_comm.h"
#include "ai_infer_process.h"
//#include "cnn_trash_classify.h"
#include "hand_classify.h"
#include "vgs_img.h"
#include "osd_img.h"
#include "posix_help.h"
#include "sample_media_ai.h"
#include "misc_util.h"
#include "rtspservice.h"
#include "rtputils.h"
#include "ringfifo.h"
// #include "venc.h"
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */
extern int g_s32Quit ;
static HI_BOOL g_bAiProcessStopSignal = HI_FALSE;
static HI_U32 g_num = 0;
AicMediaInfo g_aicMediaInfo = { 0 };
static pthread_t g_aiProcessThread ;
AiPlugLib g_workPlug = {0};
static SAMPLE_VI_CONFIG_S s_stViConfig = { 0 };
int num_distance = 0;
int threshold_distance = 100;

#define HAND_FRM_WIDTH    384
#define HAND_FRM_HEIGHT   216
#define AI_SAMPLE_CFG_FILE      "./sample_ai.conf"
#define BUFFER_SIZE           16    // buffer size
#define ERR_FATAL                   -9
#define USLEEP_TIME   1000 // 1000: usleep time, in microseconds
#define G_MBUF_LENGTH 50 // 50: length of g_mbuf
#define ALIGN_DOWN_SIZE 2

#define G_MBUF_ARRAY_SUBSCRIPT_0     0
#define G_MBUF_ARRAY_SUBSCRIPT_1     1
#define G_MBUF_ARRAY_SUBSCRIPT_2     2
#define G_MBUF_ARRAY_SUBSCRIPT_3     3
#define G_MBUF_ARRAY_SUBSCRIPT_4     4
#define G_MBUF_ARRAY_SUBSCRIPT_5     5
#define G_MBUF_ARRAY_SUBSCRIPT_6     6
#define G_MBUF_ARRAY_SUBSCRIPT_7     7
#define G_MBUF_ARRAY_SUBSCRIPT_8     8
#define G_MBUF_ARRAY_SUBSCRIPT_9     9
#define G_MBUF_ARRAY_SUBSCRIPT_10    10
#define G_MBUF_ARRAY_SUBSCRIPT_11    11
#define G_MBUF_ARRAY_SUBSCRIPT_12    12
#define G_MBUF_ARRAY_SUBSCRIPT_13    13
#define G_MBUF_ARRAY_SUBSCRIPT_14    14
#define G_MBUF_ARRAY_SUBSCRIPT_15    15
#define G_MBUF_ARRAY_SUBSCRIPT_16    16
static HI_BOOL s_bNnieStopSignal = HI_FALSE;
#define LANE_ID_SUBSCRIPT_0    0
#define LANE_ID_SUBSCRIPT_1    1
#define LANE_ID_SUBSCRIPT_2    2
#define LANE_ID_SUBSCRIPT_3    3
#define DRAW_RETC_THICK    4  
// #define SERVER_RTSP_PORT_DEFAULT 554
// #define SERVER_RTSP_IP "192.168.200.200"
// #define SERVER_RTSP_IP "192.168.43.146"

static unsigned char g_mBuf[G_MBUF_LENGTH];
static SampleVoModeMux g_sampleVoModeMux = {0};
static VO_PUB_ATTR_S stVoPubAttr = {0};
static VO_VIDEO_LAYER_ATTR_S  stLayerAttr    = {0};
static VO_CSC_S               stVideoCSC     = {0};
static RECT_S stDefDispRect  = {0, 0, 800, 480};
static SIZE_S stDefImageSize = {800, 480};
static SAMPLE_IVE_SWITCH_S s_stRfcnSwitch = { HI_FALSE, HI_FALSE };
// static unsigned char uartRead[100] = {0};
HI_CHAR acThreadName[16] = {0};

typedef struct StSampleUserVoConfigs {
    VO_SYNC_INFO_S stSyncInfo;
    VO_USER_INTFSYNC_ATTR_S stUserIntfSyncAttr;
    HI_U32 u32PreDiv;
    HI_U32 u32DevDiv;
    HI_U32 u32Framerate;
    combo_dev_cfg_t stcombo_dev_cfgl;
} SAMPLE_USER_VO_CONFIG_S;


static HI_VOID HandClassifyAiProcess(VIDEO_FRAME_INFO_S frm,VO_LAYER voLayer,VO_CHN voChn,int num_1,VIDEO_FRAME_INFO_S dst,char* uartRead_1,char* uartRead_2)
{
    int ret;
    // int num_1=0;
    HI_S32 s32Ret;
    if (GetCfgBool("hand_classify_switch:support_hand_classify", true)) {
        if (g_workPlug.model == 0) {
            ret = Yolo2HandDetectResnetClassifyLoad(&g_workPlug.model);
            if (ret == 0){
                printf("---------------------model success-------------------\n");
            }
            // if (ret < 0) {
            //     g_workPlug.model = 0;
            //     SAMPLE_CHECK_EXPR_GOTO(ret < 0, HAND_RELEASE,
            //         "load hand classify model err, ret=%#x\n", ret);
            // }
        }

        VIDEO_FRAME_INFO_S resizeFrm;
        ret = MppFrmResize(&frm, &resizeFrm, HAND_FRM_WIDTH, HAND_FRM_HEIGHT);
        // SAMPLE_PRT("HAND_FRM_WIDTH=%u,HAND_FRM_HEIGHT=%u\n",resizeFrm.stVFrame.u32Width,resizeFrm.stVFrame.u32Height);
        // num_1=num_1;
        ret = Yolo2HandDetectResnetClassifyCal(g_workPlug.model, &resizeFrm,&dst,num_1,uartRead_1,uartRead_2);

        ret =HI_MPI_VENC_SendFrame(0,&dst,0);
        if (ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VENC_SendFrame-----------failed!\n");
        }

        ret = HI_MPI_VO_SendFrame(voLayer, voChn, &dst, 0);//将视频图像送入指定输出通道显示。
        // // //voLayer 视频输出视频层号。voChn 视频输出通道的通道号。frm视频数据信息指针。  全都为输入。
        // SAMPLE_CHECK_EXPR_GOTO(ret != HI_SUCCESS, BASE_RELEASE,
        //     "HI_MPI_VO_SendFrame fail, Error(%#x)\n", ret);
        if (ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VO_SendFrame -----------failed,Grp chn!\n");
        }
        MppFrmDestroy(&resizeFrm);
    }

    // BASE_RELEASE:
    //     s32Ret = HI_MPI_VPSS_ReleaseChnFrame(0, 1, &dst);
    //     if (s32Ret != HI_SUCCESS) {
    //         SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame -----------failed,Grp(%d) chn(%d)!\n", s32Ret, 0,
    //             1);
    //     }

}

static HI_VOID* GetVpssChnFrameHandClassify(HI_VOID* arg)
{
    int num_1=0;
    HI_S32 s32Ret;
    SAMPLE_SVP_NNIE_PARAM_S *pstParam = NULL;
    SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSwParam = NULL;
    VIDEO_FRAME_INFO_S stBaseFrmInfo;
    VIDEO_FRAME_INFO_S stExtFrmInfo;
    const HI_S32 s32MilliSec = 20000; /* 20000ms timeout */
    const VO_LAYER voLayer = 0;
    const VO_CHN voChn = 0;
    const HI_S32 s32VpssGrp = 0;
    const HI_S32 as32VpssChn[] = {VPSS_CHN0, VPSS_CHN1};
    static unsigned char uartRead_1[10] = {0};
    static unsigned char uartRead_2[10] = {0};
    SAMPLE_PRT("vpssGrp:%d, vpssChn0:%d,vpssChn1:%d\n", s32VpssGrp, as32VpssChn[0],as32VpssChn[1]);
    
     while (HI_FALSE == s_bNnieStopSignal) {
        s32Ret = HI_MPI_VPSS_GetChnFrame(s32VpssGrp, as32VpssChn[1], &stExtFrmInfo, s32MilliSec);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_GetChnFrame failed, VPSS_GRP(%d), VPSS_CHN(%d)!\n", s32Ret, s32VpssGrp,
                as32VpssChn[1]);
            continue;
        }
        num_1+=1;
        s32Ret = HI_MPI_VPSS_GetChnFrame(s32VpssGrp, as32VpssChn[0], &stBaseFrmInfo, s32MilliSec);
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXT_RELEASE,
            "Error(%#x),HI_MPI_VPSS_GetChnFrame failed, VPSS_GRP(%d), VPSS_CHN(%d)!\n", s32Ret, s32VpssGrp,
            as32VpssChn[0]);

        if (g_num == 0) {
            ConfBaseInit(AI_SAMPLE_CFG_FILE);
            g_num++;
        }

        // printf("Uart uartReadBuff  read data:%s\n", uartRead);
        //  gettimeofday(&tStart, NULL);
        // printf("s:%d ms:%d\n",(int)(tStart.tv_sec),(int)(tStart.tv_usec));
        HandClassifyAiProcess(stBaseFrmInfo, voLayer, voChn,num_1,stExtFrmInfo,uartRead_1,uartRead_2);
        
        // s32Ret = HI_MPI_VO_SendFrame(voLayer, voChn, &stBaseFrmInfo, s32MilliSec);
        // SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, BASE_RELEASE, "HI_MPI_VO_SendFrame failed, Error(%#x)!\n", s32Ret);
        // gettimeofday(&tEnd, NULL);
        // printf("s1:%d ms1:%d\n",(int)(tEnd.tv_sec),(int)(tEnd.tv_usec));
        // printf("sec:%d  ms:%d\n",(int)(tEnd.tv_sec)-(int)(tStart.tv_sec),(int)(tEnd.tv_usec)-(int)(tStart.tv_usec));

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



static HI_VOID Pause(HI_VOID)
{
    printf("---------------press Enter key to exit!---------------\n");
    (void)getchar();
    g_s32Quit = 1;
}


static HI_S32 HandClassifyAiThreadProcess(HI_VOID)
{
    HI_S32 s32Ret;
    if (snprintf_s(acThreadName, BUFFER_SIZE, BUFFER_SIZE - 1, "AIProcess") < 0) {
        HI_ASSERT(0);
    }
    prctl(PR_SET_NAME, (unsigned long)acThreadName, 0, 0, 0);
    s32Ret = pthread_create(&g_aiProcessThread, NULL, GetVpssChnFrameHandClassify, NULL);

    return s32Ret;
}

static HI_S32 PauseDoUnloadCnnModel(HI_VOID)
{
    HI_S32 s32Ret = HI_SUCCESS;

    if (GetCfgBool("trash_classify_switch:support_trash_classify", true)) {
        if (memset_s(&g_workPlug, sizeof(g_workPlug), 0x00, sizeof(g_workPlug)) != EOK) {
            HI_ASSERT(0);
        }
        /*
         * 退出运行时，应卸载模型
         * When exiting the operation, the model should be unloaded
         */
        s32Ret = CnnTrashClassifyUnloadModel(g_workPlug.model);
        SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "unload cnn trash classify model err:%x\n", s32Ret);
        ConfBaseExt();
        g_num = 0;
        OsdsClear(g_aicMediaInfo.osds);
        OsdsDestroy(g_aicMediaInfo.osds);
    }

    return s32Ret;
}

static HI_S32 PauseDoUnloadHandClassifyModel(HI_VOID)
{
    HI_S32 s32Ret = HI_SUCCESS;

    if (GetCfgBool("hand_classify_switch:support_hand_classify", true)) {
        if (memset_s(&g_workPlug, sizeof(g_workPlug), 0x00, sizeof(g_workPlug)) != EOK) {
            HI_ASSERT(0);
        }
        /*
         * 退出运行时，应卸载模型
         * When exiting the operation, the model should be unloaded
         */
        s32Ret = Yolo2HandDetectResnetClassifyUnload(g_workPlug.model);
        SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "unload hand model err:%x\n", s32Ret);
        ConfBaseExt();
        g_num = 0;
    }

    return s32Ret;
}


HI_S32 VIVPSSVENV(HI_VOID)
{
    SAMPLE_SVP_NNIE_CFG_S stNnieCfg = { 0 };
    SIZE_S stSize;
    PIC_SIZE_E enSize = PIC_1080P;
    HI_S32 s32Ret = HI_SUCCESS;
   
    s_stRfcnSwitch.bVenc = HI_TRUE;
    s_stRfcnSwitch.bVo = HI_TRUE;
    s32Ret = SAMPLE_COMM_IVE_StartViVpssVencVo(&s_stViConfig, &s_stRfcnSwitch, &enSize);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_RFCN_0, "Error(%#x),SAMPLE_COMM_IVE_StartViVpssVencVo failed!\n",
        s32Ret);
    if(s32Ret == HI_SUCCESS){
        SAMPLE_PRT("SAMPLE_COMM_IVE_StartViVpssVencVo success\n");
    }
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(enSize, &stSize);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_RFCN_0, "Error(%#x),SAMPLE_COMM_SYS_GetPicSize failed!\n", s32Ret);
     if(s32Ret == HI_SUCCESS){
        SAMPLE_PRT("SAMPLE_COMM_SYS_GetPicSize success\n");
    }
    SAMPLE_PRT("pstSize->u32Width= %d,pstSize->u32Height=%d\n",stSize.u32Width,stSize.u32Height);

    s32Ret = HandClassifyAiThreadProcess();
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "ai proccess thread creat fail:%s\n", strerror(s32Ret));
    
    Pause();
    s_bNnieStopSignal = HI_TRUE;
    // g_bAiProcessStopSignal = HI_TRUE;
    SAMPLE_COMM_VENC_StopGetStream();
    // /*
    //  * 等待一个线程结束，线程间同步的操作
    //  * Waiting for the end of a thread, the operation of synchronization between threads
    //  */
    pthread_join(g_aiProcessThread, NULL);
    // pthread_join(gs_VencPid, 0);
    g_aiProcessThread = 0;
    PauseDoUnloadHandClassifyModel();
    // SAMPLE_COMM_VENC_StopGetStream();
    // SAMPLE_COMM_VPSS_UnBind_VO(g_aicMediaInfo.vpssGrp, g_aicMediaInfo.vpssChn0, g_aicMediaInfo.voCfg.VoDev, 0);
    // pthread_detach(id);
    // while (!0) {
    //     nanosleep(&ts, NULL);
    //     EventLoop(s32MainFd);
    // }
    // sleep(2);
    // ringfree();

END_RFCN_0:
    SAMPLE_COMM_IVE_StopViVpssVencVo(&s_stViConfig, &s_stRfcnSwitch);
    return s32Ret;

// EXIT2:
//     SAMPLE_COMM_VO_StopVO(&g_aicMediaInfo.voCfg);
// EXIT1:
//     VpssStop(&g_aicMediaInfo.vpssCfg);
//     SAMPLE_COMM_VI_UnBind_VPSS(g_aicMediaInfo.viCfg.astViInfo[0].stPipeInfo.aPipe[0],
//         g_aicMediaInfo.viCfg.astViInfo[0].stChnInfo.ViChn, g_aicMediaInfo.vpssGrp);
//     ViStop(&g_aicMediaInfo.viCfg);
//     free(g_aicMediaInfo.viSess);
// EXIT:
//     SAMPLE_COMM_SYS_Exit();
//     return s32Ret;

}


HI_S32 SAMPLE_MEDIA_HAND_CLASSIFY(HI_VOID)
{
    int s32MainFd,temp;
    struct timespec ts = {1, 0};
    pthread_t id;
    //rtsp
    ringmalloc(2500*1500);
    printf("RTSP server START\n");
    PrefsInit();
    printf("listen for client connecting...\n");
    signal(SIGINT, IntHandl);
    s32MainFd = tcp_listen(SERVER_RTSP_PORT_DEFAULT);
    if (ScheduleInit() == ERR_FATAL) {
        fprintf(stderr,"Fatal: Can't start scheduler %s, %i \nServer is aborting.\n", __FILE__, __LINE__);
        return 0;
    }
    RTP_port_pool_init(RTP_DEFAULT_PORT);
    pthread_create(&id, NULL, VIVPSSVENV, NULL);
    pthread_detach(id);
    while (!g_s32Quit) {
        nanosleep(&ts, NULL);
        EventLoop(s32MainFd);
    }
    sleep(2);
    ringfree();
    sdk_exit();
    SAMPLE_PRT("\nsdk exit success\n");
    printf("The Server quit!\n");
    return 0;
}