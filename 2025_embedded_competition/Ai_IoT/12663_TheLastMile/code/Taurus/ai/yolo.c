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
#include <poll.h>
#include <sys/time.h>
#include <sys/select.h>
#include <errno.h>
#include <math.h>
#include <sys/prctl.h>
#include <limits.h>
#include "sample_comm.h"
#include "hi_mipi_tx.h"
#include "../jeep_car/CarUtil.h"
#include "autoconf.h"
#include "../rtsp_lib/rtsp_demo.h"
#include "../rtsp_lib/rtsp_push_client.h"
#include "../jeep_car/CarLcd.h"
#include "../mp4_lib/mp4v2.h"
#include "sample_comm_nnie.h"
#include "hi_common.h"
#include "hi_comm_sys.h"
#include "hi_comm_svp.h"
#include "hi_comm_ive.h"
#include "yolo.h"
#include "ai_infer.h"
#include "vgs_img.h"
#include "osd_img.h"
#include "ive_img.h"
#include "misc_util.h"

extern int g_detect_1s; // 1s内检测到的目标次数
#define HAND_FRM_WIDTH    640
#define HAND_FRM_HEIGHT   384
#define AI_SAMPLE_CFG_FILE      "./sample_ai.conf"
#define BUFFER_SIZE           16    // buffer size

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

#define LANE_ID_SUBSCRIPT_0    0
#define LANE_ID_SUBSCRIPT_1    1
#define LANE_ID_SUBSCRIPT_2    2
#define LANE_ID_SUBSCRIPT_3    3

// #define DETECT_OBJ_MAX     32   // detect max obj
#define DETECT_OBJ_MAX     2   // detect max obj
#define DRAW_RETC_THICK    6    // Draw the width of the line[2,8]

#define TXT_BEGX            20
#define TXT_BEGY            20
#define ARGB1555_RED        0xFC00 // 1 11111 00000 00000
#define ARGB1555_GREEN      0x83E0 // 1 00000 11111 00000
#define ARGB1555_BLUE       0x801F // 1 00000 00000 11111
#define ARGB1555_YELLOW     0xFFE0 // 1 11111 11111 00000
#define ARGB1555_YELLOW2    0xFF00 // 1 11111 11111 00000
#define ARGB1555_WHITE      0xFFFF // 1 11111 11111 11111
#define ARGB1555_BLACK      0x8000 // 1 00000 00000 00000

static uintptr_t g_Model = 0;
static IVE_IMAGE_S img;
static int biggestBoxIndex;
static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
static RectBox boxs[DETECT_OBJ_MAX] = {0};
OsdSet* g_osds = NULL; // OSD set for Plug to output OSD in resFrm
/*
 * 加载模型
 * Load hand detect and classify model
 */
static HI_S32 YoloFdLoad(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;

    ret = Yolo2Create(&self, MODEL_FILE);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("Yolo2FdLoad ret:%d\n", ret);

    return ret;
}
/*
 * 卸载手部检测和手势分类模型
 * Unload hand detect and classify model
 */
static HI_S32 Yolo2FdUnload(uintptr_t model)
{
    Yolo2Destory((SAMPLE_SVP_NNIE_CFG_S*)model);
    return 0;
}

static HI_S32 HandDetect(uintptr_t model, IVE_IMAGE_S *srcYuv, DetectObjInfo boxs[])
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    int objNum;

    int ret = Yolo2CalImg(self, srcYuv, boxs, DETECT_OBJ_MAX, &objNum);

    if (ret < 0) {
        SAMPLE_PRT("Hand detect Yolo2CalImg FAIL, for cal FAIL, ret:%d\n", ret);
        return ret;
    }

    return objNum;
}

HI_S32 HandDetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[])
{
    int ret = HandDetect(g_Model, srcYuv, resArr);
    return ret;
}

/*
 * 获得最大的手
 * Get the maximum hand
 */
static HI_S32 GetBiggestHandIndex(RectBox boxs[], int detectNum)
{
    HI_S32 handIndex = 0;
    HI_S32 biggestBoxIndex = handIndex;
    HI_S32 biggestBoxWidth = boxs[handIndex].xmax - boxs[handIndex].xmin + 1;
    HI_S32 biggestBoxHeight = boxs[handIndex].ymax - boxs[handIndex].ymin + 1;
    HI_S32 biggestBoxArea = biggestBoxWidth * biggestBoxHeight;

    for (handIndex = 1; handIndex < detectNum; handIndex++) {
        HI_S32 boxWidth = boxs[handIndex].xmax - boxs[handIndex].xmin + 1;
        HI_S32 boxHeight = boxs[handIndex].ymax - boxs[handIndex].ymin + 1;
        HI_S32 boxArea = boxWidth * boxHeight;
        if (biggestBoxArea < boxArea) {
            biggestBoxArea = boxArea;
            biggestBoxIndex = handIndex;
        }
        biggestBoxWidth = boxs[biggestBoxIndex].xmax - boxs[biggestBoxIndex].xmin + 1;
        biggestBoxHeight = boxs[biggestBoxIndex].ymax - boxs[biggestBoxIndex].ymin + 1;
    }

    if ((biggestBoxWidth == 1) || (biggestBoxHeight == 1) || (detectNum == 0)) {
        biggestBoxIndex = -1;
    }

    return biggestBoxIndex;
}

/*
 * 手部检测推理
 * Hand detect calculation
 */
static OsdSet* g_osdsTrash = NULL;
static HI_S32 g_osd0Trash = -1;
#define OSD_ON
HI_S32 Yolo2HandDetectCal(VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;
#ifdef OSD_ON
    HI_CHAR osdBuf[256] = "Tank";
    HI_OSD_ATTR_S rgn;
    static HI_BOOL last_detect = HI_FALSE;
#endif
    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

    /* 使用YOLO模型对图像进行手部检测，返回检测到的手部数量及每个手部的边界框信息。 */
    objNum = HandDetectCal(&img, objs); // Send IMG to the detection net for reasoning

    for (int i = 0; i < objNum; i++) {
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        SAMPLE_PRT("yolo2_out: {%d, %d, %d, %d},score = %.3f\n", box->xmin, box->ymin, box->xmax, box->ymax, objs[i].score);
        snprintf(osdBuf, sizeof(osdBuf), "%s%.1f%%", "Tank", objs[i].score * 100); // 使用 snprintf 将格式化后的字符串写入 osdBuf
        boxs[i] = *box;
    }

    biggestBoxIndex = GetBiggestHandIndex(boxs, objNum);
    // SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    if (biggestBoxIndex >= 0) {
        objBoxs[0] = boxs[biggestBoxIndex];
        MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_GREEN, DRAW_RETC_THICK); // Target hand objnum is equal to 1
        g_detect_1s++;
#ifdef OSD_ON
        /*尝试加英文标签*/
        if(objBoxs[0].xmin % 2 != 0)
            objBoxs[0].xmin += 1;
        if(objBoxs[0].ymin % 2 != 0)
            objBoxs[0].ymin += 1;
        TxtRgnInit(&rgn, osdBuf, objBoxs[0].xmin, objBoxs[0].ymin, ARGB1555_GREEN); // font width and heigt use default 40
        OsdsSetRgn(g_osdsTrash, g_osd0Trash, &rgn);
        last_detect = HI_TRUE;
        /*尝试加英文标签*/
#endif
        for (int j = 0; (j < objNum) && (objNum > 1); j++) {
            if (j != biggestBoxIndex) {
                remainingBoxs[num++] = boxs[j];
                /*
                 * 其他手objnum等于objnum -1
                 * Others hand objnum is equal to objnum -1
                 */
                MppFrmDrawRects(dstFrm, remainingBoxs, objNum - 1, RGB888_RED, DRAW_RETC_THICK);
            }
        }
    }
#ifdef OSD_ON
    else {
        // 隐藏OSD
        if(last_detect == HI_TRUE)
        {
            TxtRgnClear(&rgn, "clear", 20, 20, ARGB1555_GREEN);
            OsdsSetRgn(g_osdsTrash, g_osd0Trash, &rgn);
            SAMPLE_PRT("OsdsClear\n");
            last_detect = HI_FALSE;
        }
    }
#endif
    free(objs);
    return HI_SUCCESS;
}


static HI_VOID AiProcess(VIDEO_FRAME_INFO_S frm, VPSS_GRP VpssGrp, VPSS_CHN VpssChn, VENC_CHN vencChn)
{
    int ret;
    if(g_Model == 0){
        /* 加载yolo模型 */
        YoloFdLoad(&g_Model);
        SAMPLE_PRT("YoloFdLoad success\n");
#ifdef OSD_ON
        /* OSD相关 */
        HI_ASSERT(!g_osds);
        g_osds = OsdsCreate(HI_OSD_BINDMOD_VPSS, VpssGrp, VpssChn);
        HI_ASSERT(g_osds);
        ret = OsdLibInit();
        HI_ASSERT(ret == HI_SUCCESS);
        g_osdsTrash = g_osds;
        HI_ASSERT(g_osdsTrash);
        g_osd0Trash = OsdsCreateRgn(g_osdsTrash);
        HI_ASSERT(g_osd0Trash >= 0);
#endif
    }
    
    VIDEO_FRAME_INFO_S resizeFrm;
    ret = MppFrmResize(&frm, &resizeFrm, HAND_FRM_WIDTH, HAND_FRM_HEIGHT);
    Yolo2HandDetectCal(&resizeFrm, &frm);
    ret = HI_MPI_VENC_SendFrame(vencChn, &frm, -1); // 将处理后的帧发送至VENC
    SAMPLE_CHECK_EXPR_GOTO(ret != HI_SUCCESS, HAND_RELEASE, "HI_MPI_VENC_SendFrameEx fail, Error(%#x)\n", ret);
    MppFrmDestroy(&resizeFrm);

HAND_RELEASE:
    ret = HI_MPI_VPSS_ReleaseChnFrame(VpssGrp, VpssChn, &frm);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",ret, VpssGrp, VpssChn);
    }
}

HI_VOID* Yolo_GetVpssChnFrame(HI_VOID* arg)
{
    int ret;
    AI_PARA_S* aiPara = (AI_PARA_S*)arg; // 传进来的参数
    VIDEO_FRAME_INFO_S frm;
    HI_S32 s32MilliSec = 4000;
    
    SAMPLE_PRT("[...YoloThread...]vpssGrp:%d, vpssChn:%d, s32MilliSec = %d\n", aiPara->VpssGrp, aiPara->VpssChn,s32MilliSec);

    /* 开启AI */
    while (!g_Quit)
    {
        ret = HI_MPI_VPSS_GetChnFrame(aiPara->VpssGrp, aiPara->VpssChn, &frm, s32MilliSec);// 从VPSS的通道x获取一帧
        if(ret != 0)
        {
            SAMPLE_PRT("HI_MPI_VPSS_GetChnFrame FAIL, err=%#x, grp=%d, chn=%d\n",ret, aiPara->VpssGrp, aiPara->VpssChn);
            ret = HI_MPI_VPSS_ReleaseChnFrame(aiPara->VpssGrp, aiPara->VpssChn, &frm);
            if (ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",ret, aiPara->VpssGrp, aiPara->VpssChn);
            }
            continue;
        }
        // SAMPLE_PRT("get vpss frame success, weight:%d, height:%d\n", frm.stVFrame.u32Width, frm.stVFrame.u32Height);
        if(g_yolo_on)
            AiProcess(frm,aiPara->VpssGrp,aiPara->VpssChn,aiPara->VencChn); // 开启了AI
        else// 未开启AI
        {
            ret = HI_MPI_VENC_SendFrame(aiPara->VencChn, &frm, -1); // 将处理后的帧发送至VENC
            if(ret != HI_SUCCESS){
                SAMPLE_PRT("HI_MPI_VENC_SendFrame fail, Error(%#x)\n", ret);
            }
            ret = HI_MPI_VPSS_ReleaseChnFrame(aiPara->VpssGrp, aiPara->VpssChn, &frm);
            if (ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(%d) chn(%d)!\n",ret, aiPara->VpssGrp, aiPara->VpssChn);
            }
        }
    }
}