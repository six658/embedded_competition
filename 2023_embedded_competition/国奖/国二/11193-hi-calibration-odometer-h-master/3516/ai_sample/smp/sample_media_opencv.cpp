/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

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
#include "tennis_detect.h"
#include "vgs_img.h"
#include "base_interface.h"
#include "posix_help.h"
#include "sample_media_ai.h"
#include "sample_media_opencv.h"

#include <time.h>
#include <opencv2/opencv.hpp>  
#include <iostream>  

#include "opencv2/imgcodecs/legacy/constants_c.h"
#include <opencv2/highgui/highgui_c.h>

using namespace std;
using namespace cv;

static HI_BOOL s_bOpenCVProcessStopSignal = HI_FALSE;
static pthread_t g_openCVProcessThread = 0;
static int g_opencv = 0;
static AicMediaInfo g_aicTennisMediaInfo = { 0 };
static AiPlugLib g_tennisWorkPlug = {0};
static HI_CHAR tennisDetectThreadName[16] = {0};

//打开双目摄像头
extern VideoCapture cam; 
void save_two_pic(int);


/*
 * ����VI�豸��Ϣ
 * Set VI device information
 */
static void TennisViCfgSetDev(ViCfg* self, int devId, WDR_MODE_E wdrMode)
{
    HI_ASSERT(self);
    HI_ASSERT((int)wdrMode < WDR_MODE_BUTT);

    self->astViInfo[0].stDevInfo.ViDev = devId;
    self->astViInfo[0].stDevInfo.enWDRMode = wdrMode;
}

/*
 * ����VIͨ��
 * Set up the VI channel
 */
static void TennisViCfgSetChn(ViCfg* self, int chnId, PIXEL_FORMAT_E pixFormat,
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

static HI_VOID TennisViPramCfg(HI_VOID)
{
    ViCfgInit(&g_aicTennisMediaInfo.viCfg);
    TennisViCfgSetDev(&g_aicTennisMediaInfo.viCfg, 0, WDR_MODE_NONE);
    ViCfgSetPipe(&g_aicTennisMediaInfo.viCfg, 0, -1, -1, -1);
    g_aicTennisMediaInfo.viCfg.astViInfo[0].stPipeInfo.enMastPipeMode = VI_OFFLINE_VPSS_OFFLINE;
    TennisViCfgSetChn(&g_aicTennisMediaInfo.viCfg, 0, PIXEL_FORMAT_YVU_SEMIPLANAR_420,
        VIDEO_FORMAT_LINEAR, DYNAMIC_RANGE_SDR8);
    g_aicTennisMediaInfo.viCfg.astViInfo[0].stChnInfo.enCompressMode = COMPRESS_MODE_SEG;
}

static HI_VOID TennisStVbParamCfg(VbCfg *self)
{
    memset_s(&g_aicTennisMediaInfo.vbCfg, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
    // 2: The number of buffer pools that can be accommodated in the entire system
    self->u32MaxPoolCnt              = 2;

    /*
     * ��ȡһ֡ͼƬ��buffer��С
     * Get picture buffer size
     */
    g_aicTennisMediaInfo.u32BlkSize = COMMON_GetPicBufferSize(g_aicTennisMediaInfo.stSize.u32Width,
        g_aicTennisMediaInfo.stSize.u32Height, SAMPLE_PIXEL_FORMAT, DATA_BITWIDTH_8, COMPRESS_MODE_SEG, DEFAULT_ALIGN);
    self->astCommPool[0].u64BlkSize  = g_aicTennisMediaInfo.u32BlkSize;
    // 10: Number of cache blocks per cache pool. Value range: (0, 10240]
    self->astCommPool[0].u32BlkCnt   = 10;

    /*
     * ��ȡraw buffer�Ĵ�С
     * Get raw buffer size
     */
    g_aicTennisMediaInfo.u32BlkSize = VI_GetRawBufferSize(g_aicTennisMediaInfo.stSize.u32Width,
        g_aicTennisMediaInfo.stSize.u32Height, PIXEL_FORMAT_RGB_BAYER_16BPP, COMPRESS_MODE_NONE, DEFAULT_ALIGN);
    self->astCommPool[1].u64BlkSize  = g_aicTennisMediaInfo.u32BlkSize;
    // 4: Number of cache blocks per cache pool. Value range: (0, 10240]
    self->astCommPool[1].u32BlkCnt   = 4;
}

static HI_VOID TennisVpssParamCfg(HI_VOID)
{
    VpssCfgInit(&g_aicTennisMediaInfo.vpssCfg);
    VpssCfgSetGrp(&g_aicTennisMediaInfo.vpssCfg, 0, NULL,
        g_aicTennisMediaInfo.stSize.u32Width, g_aicTennisMediaInfo.stSize.u32Width);
    g_aicTennisMediaInfo.vpssCfg.grpAttr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    // 1920:AICSTART_VI_OUTWIDTH, 1080: AICSTART_VI_OUTHEIGHT
    VpssCfgAddChn(&g_aicTennisMediaInfo.vpssCfg, 1, NULL, 2592, 1944);  //1920, 1080        1920, 1152 (5:3)        2140, 1152(13:7)        2592,1944(imx最大范围)      AIC: snsMaxSize=2592x1536
    HI_ASSERT(!g_aicTennisMediaInfo.viSess);
}

static HI_VOID TennisStVoParamCfg(VoCfg *self)
{
    SAMPLE_COMM_VO_GetDefConfig(self);
    self->enDstDynamicRange = DYNAMIC_RANGE_SDR8;

    self->enVoIntfType = VO_INTF_MIPI; /* set VO int type */
    self->enIntfSync = VO_OUTPUT_USER; /* set VO output information */

    self->enPicSize = g_aicTennisMediaInfo.enPicSize;
}

static HI_VOID TennisDetectAiProcess(VIDEO_FRAME_INFO_S frm, VO_LAYER voLayer, VO_CHN voChn , int pic_id)
{
    int ret;
    tennis_detect opencv;
    if (GetCfgBool("tennis_detect_switch:support_tennis_detect", true)) {
        if (g_tennisWorkPlug.model == 0) {
            ret = opencv.TennisDetectLoad(&g_tennisWorkPlug.model);
            if (ret < 0) {
                g_tennisWorkPlug.model = 0;
                SAMPLE_CHECK_EXPR_GOTO(ret < 0, TENNIS_RELEASE, "TennisDetectLoad err, ret=%#x\n", ret);
            }
        }

        VIDEO_FRAME_INFO_S calFrm;
        VIDEO_FRAME_INFO_S calFrm2;
        ret = MppFrmResize(&frm, &calFrm, 1920, 1440); // 640: FRM_WIDTH, 480: FRM_HEIGHT         修改 640,480      //
        //memcpy(&calFrm , &frm , sizeof(VIDEO_FRAME_INFO_S));

        //ret = opencv.TennisDetectCal(g_tennisWorkPlug.model, &calFrm, &frm , pic_id);
        ret = opencv.TennisDetectCal(g_tennisWorkPlug.model, &calFrm, &calFrm , pic_id);
        SAMPLE_CHECK_EXPR_GOTO(ret < 0, TENNIS_RELEASE, "TennisDetectCal err, ret=%#x\n", ret);

        ret = MppFrmResize(&frm, &calFrm2, 1920, 1080);
        ret = HI_MPI_VO_SendFrame(voLayer, voChn, &calFrm2, 0);
        SAMPLE_CHECK_EXPR_GOTO(ret != HI_SUCCESS, TENNIS_RELEASE,
            "HI_MPI_VO_SendFrame err, ret=%#x\n", ret);
        MppFrmDestroy(&calFrm);
        MppFrmDestroy(&calFrm2);
    }

    TENNIS_RELEASE:
        ret = HI_MPI_VPSS_ReleaseChnFrame(g_aicTennisMediaInfo.vpssGrp, g_aicTennisMediaInfo.vpssChn0, &frm);
        if (ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",
                ret, g_aicTennisMediaInfo.vpssGrp, g_aicTennisMediaInfo.vpssChn0);
        }
}

static HI_VOID* GetVpssChnFrameTennisDetect(HI_VOID* arg)
{
    int ret;
    VIDEO_FRAME_INFO_S frm;
    HI_S32 s32MilliSec = 2000;
    VO_LAYER voLayer = 0;
    VO_CHN voChn = 0;

    SAMPLE_PRT("vpssGrp:%d, vpssChn0:%d\n", g_aicTennisMediaInfo.vpssGrp, g_aicTennisMediaInfo.vpssChn0);
    // 计时，每隔5s拍一张
    int pic_id = 0;
    time_t now;
    time(&now);
    int time_start = (int)now;
    int time_now = (int)now;

    while (HI_FALSE == s_bOpenCVProcessStopSignal) {
        ret = HI_MPI_VPSS_GetChnFrame(g_aicTennisMediaInfo.vpssGrp, g_aicTennisMediaInfo.vpssChn0, &frm, s32MilliSec);
        if (ret != 0) {
            SAMPLE_PRT("HI_MPI_VPSS_GetChnFrame FAIL, err=%#x, grp=%d, chn=%d\n",
                ret, g_aicTennisMediaInfo.vpssGrp, g_aicTennisMediaInfo.vpssChn0);
            ret = HI_MPI_VPSS_ReleaseChnFrame(g_aicTennisMediaInfo.vpssGrp, g_aicTennisMediaInfo.vpssChn0, &frm);
            if (ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",
                    ret, g_aicTennisMediaInfo.vpssGrp, g_aicTennisMediaInfo.vpssChn0);
            }
            continue;
        }
        SAMPLE_PRT("get vpss frame success, weight:%d, height:%d\n", frm.stVFrame.u32Width, frm.stVFrame.u32Height);

        if (g_opencv == 0) {
            ConfBaseInit("./sample_ai.conf");
            g_opencv++;
        }
        time(&now);
        int time_now = (int)now;
        if (time_now - time_start > 2 * pic_id)
        {
            TennisDetectAiProcess(frm, voLayer, voChn , pic_id);  
            save_two_pic(pic_id);
            pic_id++;
        }
        else
            TennisDetectAiProcess(frm, voLayer, voChn , -1);  
            save_two_pic(-1);
        
    }

    return HI_NULL;
}

void save_two_pic(int pic_id)
{
    

    Mat img_raw;
    Mat left_img , right_img;
    cam.read(img_raw); // 读帧
    if (pic_id == -1) return ;

    printf("start to read img   %d!\n",pic_id);
    right_img = img_raw(Range(0,480), Range(0,640));
    left_img = img_raw(Range(0,480), Range(640,1280));
    //翻转180°
    flip(left_img, left_img, -1);
    flip(right_img, right_img, -1);

    imwrite("left_img_"+ to_string(pic_id)+".jpg",left_img);
    imwrite("right_img_"+ to_string(pic_id)+".jpg",right_img);

}

static HI_VOID PauseDoUnloadTennisModel(HI_VOID)
{
    if (GetCfgBool("tennis_detect_switch:support_tennis_detect", true)) {
        memset_s(&g_tennisWorkPlug, sizeof(g_tennisWorkPlug), 0x00, sizeof(g_tennisWorkPlug));
        ConfBaseExt();
        SAMPLE_PRT("tennis detect exit success\n");
        g_opencv = 0;
    }
}

static HI_S32 TennisDetectAiThreadProcess(HI_VOID)
{
    HI_S32 s32Ret;
    if (snprintf_s(tennisDetectThreadName, sizeof(tennisDetectThreadName),
        sizeof(tennisDetectThreadName) - 1, "OpencvProcess") < 0) {
        HI_ASSERT(0);
    }
    prctl(PR_SET_NAME, (unsigned long)tennisDetectThreadName, 0, 0, 0);
    s32Ret = pthread_create(&g_openCVProcessThread, NULL, GetVpssChnFrameTennisDetect, NULL);

    return s32Ret;
}

/*
 * ��sensor�ɼ���������ʾ��Һ�����ϣ�ͬʱ�����߳�������������������
 * ��Ƶ����->��Ƶ������ϵͳ->��Ƶ���->��ʾ��
 *
 * Display the data collected by the sensor on the LCD screen,
 * and at the same time create a thread to run tennis detect reasoning calculations
 * VI->VPSS->VO->MIPI
 */



HI_S32 sample_media_opencv::SAMPLE_MEDIA_TENNIS_DETECT(HI_VOID)
{
    HI_S32 s32Ret;
    HI_S32 fd = 0;

    /*
     * ����VI����
     * Config VI parameter
     */
    TennisViPramCfg();

    /*
     * ͨ��Sensor�ͺŻ�ȡenPicSize
     * Obtain enPicSize through the Sensor type
     */
    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(g_aicTennisMediaInfo.viCfg.astViInfo[0].stSnsInfo.enSnsType,
        &g_aicTennisMediaInfo.enPicSize);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "get pic size by sensor fail, s32Ret=%#x\n", s32Ret);

    /*
     * ����enPicSize���õ�ͼƬ�Ŀ���
     * Get picture size(w*h), according enPicSize
     */
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(g_aicTennisMediaInfo.enPicSize, &g_aicTennisMediaInfo.stSize);
    SAMPLE_PRT("AIC: snsMaxSize=%ux%u\n", g_aicTennisMediaInfo.stSize.u32Width, g_aicTennisMediaInfo.stSize.u32Height);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "get picture size failed, s32Ret=%#x\n", s32Ret);

    /*
     * ����VB����
     * Config VB parameter
     */
    TennisStVbParamCfg(&g_aicTennisMediaInfo.vbCfg);

    /*
     * ��Ƶ����س�ʼ���Լ�MPIϵͳ��ʼ��
     * VB init & MPI system init
     */
    s32Ret = SAMPLE_COMM_SYS_Init(&g_aicTennisMediaInfo.vbCfg);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "system init failed, s32Ret=%#x\n", s32Ret);

    /*
     * ����VO��MIPIͨ·����ȡMIPI�豸
     * Set VO config to MIPI, get MIPI device
     */
    s32Ret = SAMPLE_VO_CONFIG_MIPI(&fd);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT, "CONFIG MIPI FAIL.s32Ret:0x%x\n", s32Ret);

    /*
     * ����VPSS����
     * Config VPSS parameter
     */
    TennisVpssParamCfg();
    s32Ret = ViVpssCreate(&g_aicTennisMediaInfo.viSess, &g_aicTennisMediaInfo.viCfg, &g_aicTennisMediaInfo.vpssCfg);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT1, "ViVpss Sess create FAIL, ret=%#x\n", s32Ret);
    g_aicTennisMediaInfo.vpssGrp = 0;
    g_aicTennisMediaInfo.vpssChn0 = 1;

    /*
     * ����VO����
     * Config VO parameter
     */
    TennisStVoParamCfg(&g_aicTennisMediaInfo.voCfg);

    /*
     * ����VO��MIPI lcdͨ·
     * Start VO to MIPI lcd
     */
    s32Ret = SampleCommVoStartMipi(&g_aicTennisMediaInfo.voCfg);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT1, "start vo FAIL. s32Ret: 0x%x\n", s32Ret);

    /*
     * VPSS��VO
     * VPSS bind VO
     */
    s32Ret = SAMPLE_COMM_VPSS_Bind_VO(g_aicTennisMediaInfo.vpssGrp,
        g_aicTennisMediaInfo.vpssChn0, g_aicTennisMediaInfo.voCfg.VoDev, 0);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT2, "vo bind vpss FAIL. s32Ret: 0x%x\n", s32Ret);
    SAMPLE_PRT("vpssGrp:%d, vpssChn:%d\n", g_aicTennisMediaInfo.vpssGrp, g_aicTennisMediaInfo.vpssChn0);


    /*
    *   开启双目摄像头
    *
    */
   //打开摄像头

    if (!cam.isOpened()){
        cout << "cam open failed!" << endl;
        getchar();
        return -1;
    }
    printf("cam open success!\n");
    cam.set(CAP_PROP_FRAME_WIDTH,1280);
    cam.set(CAP_PROP_FRAME_HEIGHT,480);
    cam.set(CAP_PROP_FOURCC ,VideoWriter::fourcc('M', 'J', 'P', 'G'));
    /*
     * ���������߳�����ai
     * Create work thread to run ai
     */
    s32Ret = TennisDetectAiThreadProcess();
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "ai proccess thread creat fail:%s\n", strerror(s32Ret));
    PAUSE();
    s_bOpenCVProcessStopSignal = HI_TRUE;
    /*
     * �ȴ�һ���߳̽������̼߳�ͬ���Ĳ���
     * Waiting for the end of a thread, the operation of synchronization between threads
     */
    pthread_join(g_openCVProcessThread, nullptr);
    g_openCVProcessThread = 0;
    PauseDoUnloadTennisModel();

    SAMPLE_COMM_VPSS_UnBind_VO(g_aicTennisMediaInfo.vpssGrp,
        g_aicTennisMediaInfo.vpssChn0, g_aicTennisMediaInfo.voCfg.VoDev, 0);
    SAMPLE_VO_DISABLE_MIPITx(fd);
    SampleCloseMipiTxFd(fd);
    system("echo 0 > /sys/class/gpio/gpio55/value");

EXIT2:
    SAMPLE_COMM_VO_StopVO(&g_aicTennisMediaInfo.voCfg);
EXIT1:
    VpssStop(&g_aicTennisMediaInfo.vpssCfg);
    SAMPLE_COMM_VI_UnBind_VPSS(g_aicTennisMediaInfo.viCfg.astViInfo[0].stPipeInfo.aPipe[0],
        g_aicTennisMediaInfo.viCfg.astViInfo[0].stChnInfo.ViChn, g_aicTennisMediaInfo.vpssGrp);
    ViStop(&g_aicTennisMediaInfo.viCfg);
    free(g_aicTennisMediaInfo.viSess);
EXIT:
    SAMPLE_COMM_SYS_Exit();
    return s32Ret;
}