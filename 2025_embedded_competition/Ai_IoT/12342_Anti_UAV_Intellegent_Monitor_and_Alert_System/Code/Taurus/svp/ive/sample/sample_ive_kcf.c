/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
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
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>
#include <signal.h>
#include <pthread.h>
#include <sys/prctl.h>
#include <math.h>
#include <sys/ioctl.h>


#include "hi_common.h"
#include "hi_comm_sys.h"
#include "hi_comm_svp.h"
#include "sample_comm.h"
#include "sample_comm_svp.h"
#include "sample_comm_nnie.h"
#include "sample_ive_main.h"
#include "sample_comm_ive.h"
#include "sample_ive_queue.h"
#include "sample_media_ai.h"
#include "ive_img.h"
#include "sample_svp_nnie_software.h"
#include "vgs_img.h"
#include "ai_infer_process.h"
#include "hi_mipi_tx.h"
#include "sdk.h"
// #include "cnn_trash_classify.h"
// #include "hand_classify.h"
#include "vgs_img.h"
#include "osd_img.h"
#include "posix_help.h"

#define SAMPLE_IVE_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define SAMPLE_IVE_MIN(a, b) (((a) < (b)) ? (a) : (b))

#define SAMPLE_IVE_MUTEX_INIT_LOCK(mutex)       \
    do {                                        \
        (void)pthread_mutex_init(&(mutex), NULL); \
    } while (0)
#define SAMPLE_IVE_MUTEX_LOCK(mutex)      \
    do {                                  \
        (void)pthread_mutex_lock(&(mutex)); \
    } while (0)
#define SAMPLE_IVE_MUTEX_UNLOCK(mutex)      \
    do {                                    \
        (void)pthread_mutex_unlock(&(mutex)); \
    } while (0)
#define SAMPLE_IVE_MUTEX_DESTROY(mutex)      \
    do {                                     \
        (void)pthread_mutex_destroy(&(mutex)); \
    } while (0)

static HI_BOOL g_bAiProcessStopSignal = HI_FALSE;
static HI_U32 g_num = 0;
AicMediaInfo g_aicMediaInfo = { 0 };
static pthread_t g_aiProcessThread = 0;
AiPlugLib g_workPlug = {0};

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


#define SAMPLE_IVE_KCF_NODE_MAX_NUM 64
#define SAMPLE_IVE_KCF_GAUSS_PEAK_TOTAL_SIZE 455680
#define SAMPLE_IVE_KCF_COS_WINDOW_TOTAL_SIZE 832
#define SAMPLE_IVE_KCF_COS_WINDOW_SIZE 64
#define SAMPLE_IVE_KCF_TEMP_BUF_SIZE 47616
#define SAMPLE_IVE_KCF_HOG_FEATRUE_BUF_SIZE 47616

#define SAMPLE_IVE_KCF_ROI_PADDING_MAX_WIDTH 1024
#define SAMPLE_IVE_KCF_ROI_PADDING_MIN_WIDTH 40
#define SAMPLE_IVE_KCF_ROI_PADDING_MAX_HEIGHT 1024
#define SAMPLE_IVE_KCF_ROI_PADDING_MIN_HEIGHT 40

#define SAMPLE_IVE_QUEUE_LEN 16

#define SAMPLE_IVE_PROPOSAL_WIDTH 6 /* the number of proposal values */
#define SAMPLE_IVE_COORDI_NUM 4     /* coordinate numbers */
#define SAMPLE_IVE_QUANT_BASE 4096  /* the base value */
#define SAMPLE_IVE_SCORE_NUM 2      /* the num of RPN scores */
#define SAMPLE_IVE_HALF 0.5f        /* the half value */
#define SAMPLE_IVE_X_MIN_OFFSET     0
#define SAMPLE_IVE_Y_MIN_OFFSET     1
#define SAMPLE_IVE_X_MAX_OFFSET     2
#define SAMPLE_IVE_Y_MAX_OFFSET     3
#define SAMPLE_IVE_SCORE_OFFSET     4
#define SAMPLE_IVE_SUPPRESS_FLAG_OFFSET   5
#define SAMPLE_IVE_KCF_BASE_ANCHOR_ARR_NUM 4
#define SAMPLE_IVE_KCF_IDX_0        0
#define SAMPLE_IVE_KCF_IDX_1        1
#define SAMPLE_IVE_KCF_IDX_2        2
#define SAMPLE_IVE_KCF_IDX_3        3
#define SAMPLE_IVE_KCF_IDX_4        4
#define SAMPLE_IVE_KCF_SEG_1        1
#define SAMPLE_IVE_KCF_SEG_2        2
#define SAMPLE_IVE_KCF_CLASS_NUM    21
#define SAMPLE_IVE_KCF_RATIO_ANCHOR_NUM  3
#define SAMPLE_IVE_KCF_SCALE_ANCHOR_NUM  3
#define SAMPLE_IVE_KCF_SCALE_0          (8 * SAMPLE_IVE_QUANT_BASE)
#define SAMPLE_IVE_KCF_SCALE_1          (16 * SAMPLE_IVE_QUANT_BASE)
#define SAMPLE_IVE_KCF_SCALE_2          (32 * SAMPLE_IVE_QUANT_BASE)
#define SAMPLE_IVE_KCF_RATIO_0          (0.5 * SAMPLE_IVE_QUANT_BASE)
#define SAMPLE_IVE_KCF_RATIO_1          (1 * SAMPLE_IVE_QUANT_BASE)
#define SAMPLE_IVE_KCF_RATIO_2          (2 * SAMPLE_IVE_QUANT_BASE)
#define SAMPLE_IVE_KCF_MIN_SIZE         16
#define SAMPLE_IVE_KCF_FILTER_THR       0
#define SAMPLE_IVE_KCF_SPATIAL_SCALE    (0.0625 * SAMPLE_IVE_QUANT_BASE)
#define SAMPLE_IVE_KCF_NMS_THR          (0.7 * SAMPLE_IVE_QUANT_BASE)
#define SAMPLE_IVE_KCF_NUM_BEFORE_NMS   6000
#define SAMPLE_IVE_KCF_SCORE_THR        0.3f
#define SAMPLE_IVE_KCF_VALID_NMS_THR   (0.3 * 4096)
#define SAMPLE_IVE_KCF_ROI_FIX_POINT    256
#define SAMPLE_IVE_KCF_PAD_FIX_POINT    32
#define SAMPLE_IVE_KCF_PAD_VALUE_2      2
#define SAMPLE_IVE_KCF_PAD_VALUE_48     (1.5 * 32)
#define SAMPLE_IVE_KCF_CAR_IDX          7
#define SAMPLE_IVE_KCF_DRONE_IDX        1 //无人机类型Index
#define SAMPLE_IVE_KCF_IOU_NMS_THR      0.3f
#define SAMPLE_IVE_KCF_INTER_FACTOR     (0.02 * 1024 * 32)
#define SAMPLE_IVE_KCF_LAMDA            10
#define SAMPLE_IVE_KCF_SIGMA            (0.5 * 256)
#define SAMPLE_IVE_KCF_TRANC_ALFA       (0.2 * 4096)
#define SAMPLE_IVE_KCF_RESP_THR         32
#define SAMPLE_IVE_KCF_BLK_CNT_4        4
#define SAMPLE_IVE_KCF_BLK_CNT_10       10
#define SAMPLE_IVE_KCF_MAX_POOL_CNT     10
#define SAMPLE_IVE_KCF_RPN_MAX_ROI_NUM  300
#define SAMPLE_IVE_KCF_VPSS_MAX_CHN     2
#define SAMPLE_IVE_KCF_MAX_PIC_SIZE     3
#define SAMPLE_IVE_KCF_COLOR            0x0000FF00
#define SAMPLE_IVE_KCF_MAX_BBOX         64
#define SAMPLE_IVE_KCF_MAX_FRM_NUM      2
#define SAMPLE_IVE_KCF_CONV_OUT_NUM     2

///YOLO参数
#define SAMPLE_SVP_NNIE_ADDR_ALIGN_16 16 /* 16 byte alignment */
#define SAMPLE_SVP_NNIE_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define SAMPLE_SVP_NNIE_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define SAMPLE_SVP_NNIE_SIGMOID(x) (HI_FLOAT)((1.0f) / (1 + exp(-(x))))

//图像大小
#define DRONE_FRM_WIDTH 640
#define DRONE_FRM_HEIGHT 640


#define SAMPLE_SVP_NNIE_COORDI_NUM 4                         /* coordinate numbers */
#define SAMPLE_SVP_NNIE_PROPOSAL_WIDTH 6                     /* the number of proposal values */
#define SAMPLE_SVP_NNIE_QUANT_BASE 4096                      /* the base value */
#define SAMPLE_SVP_NNIE_SCORE_NUM 2                          /* the num of RPN scores */
#define SAMPLE_SVP_NNIE_X_MIN_OFFSET 0                       /* the offset of RPN min x */
#define SAMPLE_SVP_NNIE_Y_MIN_OFFSET 1                       /* the offset of RPN min y */
#define SAMPLE_SVP_NNIE_X_MAX_OFFSET 2                       /* the offset of RPN max x */
#define SAMPLE_SVP_NNIE_Y_MAX_OFFSET 3                       /* the offset of RPN max y */
#define SAMPLE_SVP_NNIE_SCORE_OFFSET 4                       /* the offset of RPN scores */
#define SAMPLE_SVP_NNIE_SUPPRESS_FLAG_OFFSET 5               /* the offset of suppress flag */
#define SAMPLE_SVP_NNIE_BBOX_AND_CONFIDENCE 5                /* bbox coordinate and confidence */
#define SAMPLE_SVP_NNIE_HALF 0.5f                            /* the half value */
#define SAMPLE_SVP_NNIE_YOLOV3_REPORT_BLOB_NUM 3             /* yolov3 report blob num */
#define SAMPLE_SVP_NNIE_YOLOV3_EACH_GRID_BIAS_NUM 6          /* yolov3 bias num of each grid */
#define SAMPLE_SVP_NNIE_YOLOV3_EACH_BBOX_INFER_RESULT_NUM 85 /* yolov3 inference result num of each bbox */

static hi_bool g_stop_signal = HI_FALSE;

typedef enum hiSAMPLE_IVE_CNN_GET_FRM_STATUS_E {
    CNN_GET_FRM_START = 0x0,
    CNN_GET_FRM_END = 0x1,

    CNN_GET_FRM_BUTT
} SAMPLE_IVE_CNN_GET_FRM_STATUS_E;

typedef enum hiSAMPLE_IVE_CNN_PROC_STATUS_E {
    CNN_PROC_START = 0x0,
    CNN_PROC_END = 0x1,

    CNN_PROC_BUTT
} SAMPLE_IVE_CNN_PROC_STATUS_E;

typedef struct hiSAMPLE_IVE_KCF_S {
    IVE_ROI_INFO_S astRoiInfo[SAMPLE_IVE_KCF_MAX_BBOX];
    HI_U32 u32RoiNum;
    IVE_MEM_INFO_S stTotalMem;
    IVE_MEM_INFO_S stListMem;
    IVE_MEM_INFO_S stCosWinX;
    IVE_MEM_INFO_S stCosWinY;
    IVE_MEM_INFO_S stGaussPeak;
    IVE_KCF_OBJ_LIST_S stObjList;
    IVE_KCF_PRO_CTRL_S stKcfProCtrl;
    IVE_KCF_BBOX_S astBbox[SAMPLE_IVE_KCF_MAX_BBOX];
    HI_U32 u32BboxObjNum;
    IVE_KCF_BBOX_CTRL_S stKcfBboxCtrl;
    HI_U3Q5 u3q5Padding;
    HI_U8 u8Reserved;

    SAMPLE_IVE_CNN_GET_FRM_STATUS_E enCnnGetFrmStat;
    SAMPLE_IVE_CNN_PROC_STATUS_E enCnnProcStat;
    HI_BOOL bNewDetect;
    HI_BOOL bFirstDetect;

    SAMPLE_IVE_QUEUE_S *pstQueueHead;
    VIDEO_FRAME_INFO_S astFrameInfo[SAMPLE_IVE_KCF_MAX_FRM_NUM];
    pthread_mutex_t CnnDetectMutex;
    pthread_mutex_t QueueMutex;
    pthread_mutex_t GetFrmMutex;
} SAMPLE_IVE_KCF_S;

// /* cnn para */
// static SAMPLE_SVP_NNIE_MODEL_S s_stCnnModel = { 0 };
// static SAMPLE_SVP_NNIE_PARAM_S s_stCnnNnieParam = { 0 };
// static SAMPLE_SVP_NNIE_CNN_SOFTWARE_PARAM_S s_stCnnSoftwareParam = { 0 };
// /* segment para */
// static SAMPLE_SVP_NNIE_MODEL_S s_stSegnetModel = { 0 };
// static SAMPLE_SVP_NNIE_PARAM_S s_stSegnetNnieParam = { 0 };

/* rfcn para */
static SAMPLE_SVP_NNIE_MODEL_S s_stRfcnModel = {0};
static SAMPLE_SVP_NNIE_PARAM_S s_stRfcnNnieParam = {0};
static SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S s_stRfcnSoftwareParam = {0};
static HI_BOOL s_bIveKcfStopSignal = HI_FALSE;
static pthread_t s_IveDetectThread = 0;
static pthread_t s_IveGetFrmThread = 0;
static pthread_t s_IveTrackThread = 0;
static SAMPLE_VI_CONFIG_S s_stViConfig = {0};
static SAMPLE_VO_CONFIG_S s_stVoConfig = {0};
static SAMPLE_IVE_KCF_S s_stIveKcfInfo = {0};

/* yolov3 para */
static SAMPLE_SVP_NNIE_MODEL_S s_stYolov3Model = { 0 };
static SAMPLE_SVP_NNIE_PARAM_S s_stYolov3NnieParam = { 0 };
static SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S s_stYolov3SoftwareParam = { 0 };
/* yolov2 para */
static SAMPLE_SVP_NNIE_MODEL_S s_stYolov2Model = { 0 };
static SAMPLE_SVP_NNIE_PARAM_S s_stYolov2NnieParam = { 0 };
static SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S s_stYolov2SoftwareParam = { 0 };

static SAMPLE_SVP_NNIE_CFG_S stNnieCfg = { 0 };
static IVE_IMAGE_S img;


/* stack for sort */
typedef struct hiSAMPLE_IVE_STACK {
    HI_S32 s32Min;
    HI_S32 s32Max;
} SAMPLE_IVE_STACK_S;

static HI_FLOAT s_af32ExpCoef[10][16] = {
    {
        1.0f, 1.00024f, 1.00049f, 1.00073f, 1.00098f, 1.00122f, 1.00147f, 1.00171f,
        1.00196f, 1.0022f, 1.00244f, 1.00269f, 1.00293f, 1.00318f, 1.00342f, 1.00367f
    },
    {
        1.0f, 1.00391f, 1.00784f, 1.01179f, 1.01575f, 1.01972f, 1.02371f, 1.02772f,
        1.03174f, 1.03578f, 1.03984f, 1.04391f, 1.04799f, 1.05209f, 1.05621f, 1.06034f
    },
    {
        1.0f, 1.06449f, 1.13315f, 1.20623f, 1.28403f, 1.36684f, 1.45499f, 1.54883f,
        1.64872f, 1.75505f, 1.86825f, 1.98874f, 2.117f, 2.25353f, 2.39888f, 2.55359f
    },
    {
        1.0f, 2.71828f, 7.38906f, 20.0855f, 54.5981f, 148.413f, 403.429f, 1096.63f,
        2980.96f, 8103.08f, 22026.5f, 59874.1f, 162755.0f, 442413.0f, 1.2026e+006f, 3.26902e+006f
    },
    {
        1.0f, 8.88611e+006f, 7.8963e+013f, 7.01674e+020f, 6.23515e+027f, 5.54062e+034f,
        5.54062e+034f, 5.54062e+034f, 5.54062e+034f, 5.54062e+034f, 5.54062e+034f,
        5.54062e+034f, 5.54062e+034f, 5.54062e+034f, 5.54062e+034f, 5.54062e+034f
    },
    {
        1.0f, 0.999756f, 0.999512f, 0.999268f, 0.999024f, 0.99878f, 0.998536f,
        0.998292f, 0.998049f, 0.997805f, 0.997562f, 0.997318f, 0.997075f,
        0.996831f, 0.996588f, 0.996345f
    },
    {
        1.0f, 0.996101f, 0.992218f, 0.98835f, 0.984496f, 0.980658f, 0.976835f,
        0.973027f, 0.969233f, 0.965455f, 0.961691f, 0.957941f, 0.954207f,
        0.950487f, 0.946781f, 0.94309f
    },
    {
        1.0f, 0.939413f, 0.882497f, 0.829029f, 0.778801f, 0.731616f, 0.687289f,
        0.645649f, 0.606531f, 0.569783f, 0.535261f, 0.502832f, 0.472367f,
        0.443747f, 0.416862f, 0.391606f
    },
    {
        1.0f, 0.367879f, 0.135335f, 0.0497871f, 0.0183156f, 0.00673795f, 0.00247875f,
        0.000911882f, 0.000335463f, 0.00012341f, 4.53999e-005f, 1.67017e-005f,
        6.14421e-006f, 2.26033e-006f, 8.31529e-007f, 3.05902e-007f
    },
    {
        1.0f, 1.12535e-007f, 1.26642e-014f, 1.42516e-021f, 1.60381e-028f, 1.80485e-035f,
        2.03048e-042f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f
    }
};

static unsigned char g_mBuf[G_MBUF_LENGTH];
static SampleVoModeMux g_sampleVoModeMux = {0};
static VO_PUB_ATTR_S stVoPubAttr = {0};
static VO_VIDEO_LAYER_ATTR_S  stLayerAttr    = {0};
static VO_CSC_S               stVideoCSC     = {0};
static RECT_S stDefDispRect  = {0, 0, 800, 480};
static SIZE_S stDefImageSize = {800, 480};

HI_CHAR acThreadName[16] = {0};

typedef struct StSampleUserVoConfigs {
    VO_SYNC_INFO_S stSyncInfo;
    VO_USER_INTFSYNC_ATTR_S stUserIntfSyncAttr;
    HI_U32 u32PreDiv;
    HI_U32 u32DevDiv;
    HI_U32 u32Framerate;
    combo_dev_cfg_t stcombo_dev_cfgl;
} SAMPLE_USER_VO_CONFIG_S;


HI_VOID ViPramCfg(HI_VOID)
{
    ViCfgInit(&g_aicMediaInfo.viCfg);
    ViCfgSetDev(&g_aicMediaInfo.viCfg, 0, -1);
    ViCfgSetPipe(&g_aicMediaInfo.viCfg, 0, -1, -1, -1);
    g_aicMediaInfo.viCfg.astViInfo[0].stPipeInfo.enMastPipeMode = 0;
    ViCfgSetChn(&g_aicMediaInfo.viCfg, 0, -1, -1, -1);
    g_aicMediaInfo.viCfg.astViInfo[0].stChnInfo.enCompressMode = 1;
}

static HI_VOID StVbParamCfg(VbCfg *self)
{
    memset_s(&g_aicMediaInfo.vbCfg, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
    // 2: The number of buffer pools that can be accommodated in the entire system
    //self->u32MaxPoolCnt              = 2;
    self->u32MaxPoolCnt              = 8;

    /*
     * 获取一帧图片的buffer大小
     * Get picture buffer size
     */
    g_aicMediaInfo.u32BlkSize = COMMON_GetPicBufferSize(g_aicMediaInfo.stSize.u32Width, g_aicMediaInfo.stSize.u32Height,
        SAMPLE_PIXEL_FORMAT, DATA_BITWIDTH_8, COMPRESS_MODE_SEG, DEFAULT_ALIGN);
    self->astCommPool[0].u64BlkSize  = g_aicMediaInfo.u32BlkSize;
    // 10: Number of cache blocks per cache pool. Value range: (0, 10240]
    //self->astCommPool[0].u32BlkCnt   = 10;
    self->astCommPool[0].u32BlkCnt   = 30;

    /*
     * 获取raw buffer的大小
     * Get raw buffer size
     */
    g_aicMediaInfo.u32BlkSize = VI_GetRawBufferSize(g_aicMediaInfo.stSize.u32Width, g_aicMediaInfo.stSize.u32Height,
        PIXEL_FORMAT_RGB_BAYER_16BPP, COMPRESS_MODE_NONE, DEFAULT_ALIGN);
    self->astCommPool[1].u64BlkSize  = g_aicMediaInfo.u32BlkSize;
    // 4: Number of cache blocks per cache pool. Value range: (0, 10240]
    //self->astCommPool[1].u32BlkCnt   = 4;
    self->astCommPool[1].u32BlkCnt   = 10;
}

static HI_VOID StVoParamCfg(VoCfg *self)
{
    SAMPLE_COMM_VO_GetDefConfig(self);
    self->enDstDynamicRange = DYNAMIC_RANGE_SDR8;

    self->enVoIntfType = VO_INTF_MIPI; /* set VO int type */
    self->enIntfSync = VO_OUTPUT_USER; /* set VO output information */

    self->enPicSize = g_aicMediaInfo.enPicSize;
}

static HI_VOID VpssParamCfg(HI_VOID)
{
    VpssCfgInit(&g_aicMediaInfo.vpssCfg);
    VpssCfgSetGrp(&g_aicMediaInfo.vpssCfg, AIC_VPSS_GRP, NULL,
        g_aicMediaInfo.stSize.u32Width, g_aicMediaInfo.stSize.u32Width);
    g_aicMediaInfo.vpssCfg.grpAttr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    VpssCfgAddChn(&g_aicMediaInfo.vpssCfg, AIC_VPSS_ZIN_CHN, NULL, AICSTART_VI_OUTWIDTH, AICSTART_VI_OUTHEIGHT);
    VpssCfgAddChn(&g_aicMediaInfo.vpssCfg, AIC_VPSS_ZOUT_CHN, NULL, DRONE_FRM_WIDTH, DRONE_FRM_HEIGHT); //Healer:新增一个通道
    HI_ASSERT(!g_aicMediaInfo.viSess);
}

HI_VOID SAMPLE_VOU_SYS_Exit(void)
{
    HI_MPI_SYS_Exit();
    HI_MPI_VB_Exit();
}

HI_VOID SAMPLE_VO_GetUserLayerAttr(VO_VIDEO_LAYER_ATTR_S *pstLayerAttr, SIZE_S *pstDevSize)
{
    pstLayerAttr->bClusterMode = HI_FALSE;
    pstLayerAttr->bDoubleFrame = HI_FALSE;
    pstLayerAttr->enDstDynamicRange = DYNAMIC_RANGE_SDR8;
    pstLayerAttr->enPixFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;

    pstLayerAttr->stDispRect.s32X = 0;
    pstLayerAttr->stDispRect.s32Y = 0;
    pstLayerAttr->stDispRect.u32Height = pstDevSize->u32Height;
    pstLayerAttr->stDispRect.u32Width  = pstDevSize->u32Width;

    pstLayerAttr->stImageSize.u32Height = pstDevSize->u32Height;
    pstLayerAttr->stImageSize.u32Width = pstDevSize->u32Width;

    return;
}

HI_VOID SAMPLE_VO_GetUserChnAttr(VO_CHN_ATTR_S *pstChnAttr, SIZE_S *pstDevSize, HI_S32 VoChnNum)
{
    HI_S32 i;
    for (i = 0; i < VoChnNum; i++) {
        pstChnAttr[i].bDeflicker = HI_FALSE;
        pstChnAttr[i].u32Priority = 0;
        pstChnAttr[i].stRect.s32X = 0;
        pstChnAttr[i].stRect.s32Y = 0;
        pstChnAttr[i].stRect.u32Height = pstDevSize->u32Height;
        pstChnAttr[i].stRect.u32Width = pstDevSize->u32Width;
        }

    return;
}

/*
 * 打开MIPI Tx设备
 * Open MIPI Tx device
 */
HI_S32 SampleOpenMipiTxFd(HI_VOID)
{
    HI_S32 fd;

    fd = open("/dev/hi_mipi_tx", O_RDWR);
    if (fd < 0) {
        printf("open hi_mipi_tx dev failed\n");
    }
    return fd;
}

/*
 * 关闭MIPI Tx设备
 * Close MIPI Tx device
 */
HI_VOID SampleCloseMipiTxFd(HI_S32 fd)
{
    close(fd);
    return;
}

/*
 * 获取MIPI Tx配置信息
 * Get MIPI Tx config information
 */
HI_VOID SAMPLE_GetMipiTxConfig(combo_dev_cfg_t *pstMipiTxConfig)
{
    /*
     * 用户需要设置MIPI设备配置
     * User need set MIPI device config
     */
    pstMipiTxConfig->devno = 0;
    pstMipiTxConfig->lane_id[LANE_ID_SUBSCRIPT_0] = 0;
    pstMipiTxConfig->lane_id[LANE_ID_SUBSCRIPT_1] = 1;
    // -1: 2 lane mode configuration,lane_id[4] = {0, 1, -1, -1}
    pstMipiTxConfig->lane_id[LANE_ID_SUBSCRIPT_2] = -1;
    // -1: 2 lane mode configuration,lane_id[4] = {0, 1, -1, -1}
    pstMipiTxConfig->lane_id[LANE_ID_SUBSCRIPT_3] = -1;
    pstMipiTxConfig->output_mode = OUTPUT_MODE_DSI_VIDEO;
    pstMipiTxConfig->output_format = OUT_FORMAT_RGB_24_BIT;
    pstMipiTxConfig->video_mode = BURST_MODE;
    pstMipiTxConfig->sync_info.vid_pkt_size = 480; // 480: received packet size
    pstMipiTxConfig->sync_info.vid_hsa_pixels = 10; // 10: The number of pixels in the input line sync pulse area
    pstMipiTxConfig->sync_info.vid_hbp_pixels = 50; // 50: Number of pixels in blanking area after input
    pstMipiTxConfig->sync_info.vid_hline_pixels = 590; // 590: The total number of pixels detected per line
    pstMipiTxConfig->sync_info.vid_vsa_lines = 4; // 4: Number of frame sync pulse lines detected
    pstMipiTxConfig->sync_info.vid_vbp_lines = 20; // 20: Number of blanking area lines after frame sync pulse
    pstMipiTxConfig->sync_info.vid_vfp_lines = 20; // 20: Number of blanking area lines before frame sync pulse
    pstMipiTxConfig->sync_info.vid_active_lines = 800; // 800: VACTIVE rows
    pstMipiTxConfig->sync_info.edpi_cmd_size = 0; // 0: Write memory command bytes
    pstMipiTxConfig->phy_data_rate = 359; // 359: MIPI Tx output rate
    pstMipiTxConfig->pixel_clk = 29878; // 29878: pixel clock. The unit is KHz

    return;
}

/*
 * 设置MIPI Tx配置信息
 * Set MIPI Tx config information
 */
HI_S32 SAMPLE_SetMipiTxConfig(HI_S32 fd, combo_dev_cfg_t *pstMipiTxConfig)
{
    HI_S32 s32Ret = ioctl(fd, HI_MIPI_TX_SET_DEV_CFG, pstMipiTxConfig);
    if (s32Ret != HI_SUCCESS) {
        printf("MIPI_TX SET_DEV_CONFIG failed\n");
        SampleCloseMipiTxFd(fd);
        return s32Ret;
    }
    return s32Ret;
}

/*
 * 设置MIPI Tx设备属性
 * Set MIPI Tx device attr
 */
HI_S32 SampleSetMipiTxDevAttr(HI_S32 fd)
{
    HI_S32 s32Ret;
    combo_dev_cfg_t stMipiTxConfig;

    SAMPLE_GetMipiTxConfig(&stMipiTxConfig);
    s32Ret = SAMPLE_SetMipiTxConfig(fd, &stMipiTxConfig);

    return s32Ret;
}

/*
 * 初始化MIPI Tx设备
 * Init MIPI Tx device
 */
HI_S32 SAMPLE_USER_INIT_MIPITx(HI_S32 fd, cmd_info_t *pcmd_info)
{
    HI_S32 s32Ret = ioctl(fd, HI_MIPI_TX_SET_CMD, pcmd_info);
    if (s32Ret !=  HI_SUCCESS) {
        printf("MIPI_TX SET CMD failed\n");
        SampleCloseMipiTxFd(fd);
        return s32Ret;
    }

    return HI_SUCCESS;
}

/*
 * 配置MIPI Tx初始化序列
 * Config MIPI Tx initialization sequence
 */
HI_S32 SampleVoInitMipiTxScreen(HI_S32 fd)
{
    HI_S32 s32Ret;
    cmd_info_t cmd_info;
    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x77;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x01;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x13;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 6; // 6: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x08ef;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x77;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x01;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x10;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 6; // 6: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xC0;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x63;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x00;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 3; // 3: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xC1;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x10;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x02;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 3; // 3: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xC2;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x01;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x08;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 3; // 3: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x18CC;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xB0;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x40;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0xC9;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x8F;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x0D;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x11;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_6] = 0x07;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_7] = 0x02;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_8] = 0x09;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_9] = 0x09;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_10] = 0x1F;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_11] = 0x04;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_12] = 0x50;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_13] = 0x0F;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_14] = 0xE4;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_15] = 0x29;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_16] = 0xDF;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 17; // 17: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xB1;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x40;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0xCB;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0xD3;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x11;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x8F;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_6] = 0x04;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_7] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_8] = 0x08;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_9] = 0x07;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_10] = 0x1C;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_11] = 0x06;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_12] = 0x53;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_13] = 0x12;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_14] = 0x63;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_15] = 0xEB;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_16] = 0xDF;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 17; // 17: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x77;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x01;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x11;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 6; // 6: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x65b0;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x34b1;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x87b2;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x80b3;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x49b5;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x85b7;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x20b8;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x10b9;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x78c1;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x78c2;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x88d0;
    cmd_info.data_type = 0x23;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);
    usleep(100000);  // 100000: The process hangs for a period of time, in microseconds

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE0;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x19;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x02;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 4; // 4: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE1;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x05;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0xA0;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x07;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0xA0;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x04;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_6] = 0xA0;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_7] = 0x06;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_8] = 0xA0;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_9] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_10] = 0x44;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_11] = 0x44;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 12; // 12: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE2;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_6] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_7] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_8] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_9] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_10] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_11] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_12] = 0x00;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 13; // 13: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE3;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x33;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x33;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 5; // 5: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE4;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x44;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x44;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 3; // 3: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE5;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x0D;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x31;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0xC8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0xAF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x0F;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_6] = 0x33;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_7] = 0xC8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_8] = 0xAF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_9] = 0x09;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_10] = 0x2D;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_11] = 0xC8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_12] = 0xAF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_13] = 0x0B;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_14] = 0x2F;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_15] = 0xC8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_16] = 0xAF;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 17; // 17: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE6;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x33;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x33;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 5; // 5: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE7;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x44;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x44;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 3; // 3: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x0C;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x30;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0xC8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0xAF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x0E;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_6] = 0x32;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_7] = 0xC8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_8] = 0xAF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_9] = 0x08;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_10] = 0x2C;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_11] = 0xC8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_12] = 0xAF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_13] = 0x0A;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_14] = 0x2E;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_15] = 0xC8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_16] = 0xAF;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 17; // 17: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xEB;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x02;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0xE4;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0xE4;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x44;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_6] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_7] = 0x40;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 8; // 8: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xEC;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x3C;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x00;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 3; // 3: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xED;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0xAB;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x89;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x76;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x54;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x01;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_6] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_7] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_8] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_9] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_10] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_11] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_12] = 0x10;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_13] = 0x45;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_14] = 0x67;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_15] = 0x98;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_16] = 0xBA;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 17; // 17: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xEF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x08;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x08;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x08;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x45;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x3F;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_6] = 0x54;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 7; // 7: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x77;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x01;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x00;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 6; // 6: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x77;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x01;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x13;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 6; // 6: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x0E;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x11;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 4; // 4: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);
    usleep(120000); // 120000: The process hangs for a period of time, in microseconds

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x0C;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 3; // 3: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);
    usleep(10000); // 10000: The process hangs for a period of time, in microseconds

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xE8;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x00;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 3; // 3: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);
    usleep(10000); // 10000: The process hangs for a period of time, in microseconds

    memset_s(g_mBuf, G_MBUF_LENGTH, 0, G_MBUF_LENGTH);
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_0] = 0xFF;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_1] = 0x77;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_2] = 0x01;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_3] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_4] = 0x00;
    g_mBuf[G_MBUF_ARRAY_SUBSCRIPT_5] = 0x00;
    cmd_info.devno = 0;
    cmd_info.cmd_size = 6; // 6: command data size
    cmd_info.data_type = 0x29;
    cmd_info.cmd = g_mBuf;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);
    usleep(10000); // 10000: The process hangs for a period of time, in microseconds

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x11;
    cmd_info.data_type = 0x05;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);
    usleep(150000); // 150000: The process hangs for a period of time, in microseconds

    cmd_info.devno = 0;
    cmd_info.cmd_size = 0x29;
    cmd_info.data_type = 0x05;
    cmd_info.cmd = NULL;
    s32Ret = SAMPLE_USER_INIT_MIPITx(fd, &cmd_info);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }
    usleep(USLEEP_TIME);
    usleep(50000); // 50000: The process hangs for a period of time, in microseconds

    return HI_SUCCESS;
}

/*
 * 启用MIPI Tx设备
 * Enable MIPI Tx device
 */
HI_S32 SAMPLE_VO_ENABLE_MIPITx(HI_S32 fd)
{
    HI_S32 s32Ret = ioctl(fd, HI_MIPI_TX_ENABLE);
    if (s32Ret != HI_SUCCESS) {
        printf("MIPI_TX enable failed\n");
        return s32Ret;
    }

    return s32Ret;
}

/*
 * 禁用MIPI Tx设备
 * Disable MIPI Tx device
 */
HI_S32 SAMPLE_VO_DISABLE_MIPITx(HI_S32 fd)
{
    HI_S32 s32Ret = ioctl(fd, HI_MIPI_TX_DISABLE);
    if (s32Ret != HI_SUCCESS) {
        printf("MIPI_TX disable failed\n");
        return s32Ret;
    }

    return s32Ret;
}

/*
 * 设置VO至MIPI通路，获取MIPI设备
 * Set VO config to MIPI, get MIPI device
 */
HI_S32 SAMPLE_VO_CONFIG_MIPI(HI_S32* mipiFD)
{
    HI_S32 s32Ret;
    HI_S32  fd;

    /*
     * 打开MIPI FD
     * Open MIPI FD
     */
    fd = SampleOpenMipiTxFd();
    if (fd < 0) {
        return HI_FAILURE;
    }
	*mipiFD = fd;

    /*
     * 设置MIPI Tx设备属性
     * Set MIPI Tx device attribution
     */
    s32Ret = SampleSetMipiTxDevAttr(fd);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }

    usleep(10000); // 10000: The process hangs for a period of time, in microseconds
    system("cd /sys/class/gpio/;echo 5 > export;echo out > gpio5/direction;echo 1 > gpio5/value");
    usleep(200000); // 200000: The process hangs for a period of time, in microseconds
    system("echo 0 > /sys/class/gpio/gpio5/value");
    usleep(200000); // 200000: The process hangs for a period of time, in microseconds
    system("echo 1 > /sys/class/gpio/gpio5/value");
    usleep(20000); // 20000: The process hangs for a period of time, in microseconds

    /*
     * 配置MIPI Tx初始化序列
     * Config MIPI Tx initialization sequence
     */
    s32Ret = SampleVoInitMipiTxScreen(fd);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }

    /*
     * 启用MIPI Tx设备
     * Enable MIPI Tx device
     */
    s32Ret = SAMPLE_VO_ENABLE_MIPITx(fd);
    if (s32Ret != HI_SUCCESS) {
        return s32Ret;
    }

    return s32Ret;
}

/*
 * 获得mipi设备的宽和高
 * Get mipi device Height and width
 */
HI_S32 SampleCommVoGetWhMipi(VO_INTF_SYNC_E enIntfSync, HI_U32* pu32W, HI_U32* pu32H, HI_U32* pu32Frm)
{
    switch (enIntfSync) {
        case VO_OUTPUT_1080P24:
            *pu32W = 1920; // 1920: VO_OUTPUT_1080P24-Width
            *pu32H = 1080; // 1080: VO_OUTPUT_1080P24-Height
            *pu32Frm = 24; // 24: VO_OUTPUT_1080P24-Frame rate
            break;
        case VO_OUTPUT_1080P25:
            *pu32W = 1920; // 1920: VO_OUTPUT_1080P25-Width
            *pu32H = 1080; // 1080: VO_OUTPUT_1080P25-Height
            *pu32Frm = 25; // 25: VO_OUTPUT_1080P25-Frame rate
            break;
        case VO_OUTPUT_1080P30:
            *pu32W = 1920; // 1920: VO_OUTPUT_1080P30-Width
            *pu32H = 1080; // 1080: VO_OUTPUT_1080P30-Height
            *pu32Frm = 30; // 30: VO_OUTPUT_1080P30-Frame rate
            break;
        case VO_OUTPUT_720P50:
            *pu32W = 1280; // 1280: VO_OUTPUT_720P50-Width
            *pu32H = 720; // 720: VO_OUTPUT_720P50-Height
            *pu32Frm = 50; // 50: VO_OUTPUT_720P50-Frame rate
            break;
        case VO_OUTPUT_720P60:
            *pu32W = 1280; // 1280: VO_OUTPUT_720P60-Width
            *pu32H = 720; // 720: VO_OUTPUT_720P60-Height
            *pu32Frm = 60; // 60: VO_OUTPUT_720P60-Frame rate
            break;
        case VO_OUTPUT_1080P50:
            *pu32W = 1920; // 1920: VO_OUTPUT_1080P50-Width
            *pu32H = 1080; // 1080: VO_OUTPUT_1080P50-Height
            *pu32Frm = 50; // 50: VO_OUTPUT_1080P50-Frame rate
            break;
        case VO_OUTPUT_1080P60:
            *pu32W = 1920; // 1920: VO_OUTPUT_1080P60-Width
            *pu32H = 1080; // 1080: VO_OUTPUT_1080P60-Height
            *pu32Frm = 60; // 60: VO_OUTPUT_1080P60-Frame rate
            break;
        case VO_OUTPUT_USER:
            *pu32W = 800; // 800: VO_OUTPUT_USER-Width
            *pu32H = 480; // 480: VO_OUTPUT_USER-Height
            *pu32Frm = 60; // 60: VO_OUTPUT_USER-Frame rate
            break;
        default:
            SAMPLE_PRT("vo enIntfSync %d not support, please config self!\n", enIntfSync);
            return HI_FAILURE;
    }

    return HI_SUCCESS;
}

HI_S32 SampleCommVoStartDevMipi(VO_DEV VoDev, VO_PUB_ATTR_S* pstPubAttr)
{
    HI_S32 s32Ret;
    VO_USER_INTFSYNC_INFO_S stUserInfo = {0};

    stUserInfo.bClkReverse = HI_TRUE;
    stUserInfo.u32DevDiv = 1;
    stUserInfo.u32PreDiv = 1;
    stUserInfo.stUserIntfSyncAttr.enClkSource = VO_CLK_SOURCE_PLL;
    stUserInfo.stUserIntfSyncAttr.stUserSyncPll.u32Fbdiv = 244; // 244: PLL integer frequency multiplier coefficient
    stUserInfo.stUserIntfSyncAttr.stUserSyncPll.u32Frac = 0x1A36;
    stUserInfo.stUserIntfSyncAttr.stUserSyncPll.u32Refdiv = 4; // 4: PLL reference clock frequency division coefficient
    // 7: PLL first stage output frequency division coefficient
    stUserInfo.stUserIntfSyncAttr.stUserSyncPll.u32Postdiv1 = 7;
    // 7: PLL second stage output frequency division coefficient
    stUserInfo.stUserIntfSyncAttr.stUserSyncPll.u32Postdiv2 = 7;
    HI_U32 u32Framerate = 60; // 60: device frame rate

    /*
     * 配置视频输出设备的公共属性
     * Set the common properties of the video output device
     */
    s32Ret = HI_MPI_VO_SetPubAttr(VoDev, pstPubAttr);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return HI_FAILURE;
    }

    /*
     * 设置设备用户时序下设备帧率
     * Set the device frame rate under the device user timing
     */
    s32Ret = HI_MPI_VO_SetDevFrameRate(VoDev, u32Framerate);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return HI_FAILURE;
    }

    /*
     * 设置用户接口时序信息，用于配置时钟源、时钟大小和时钟分频比
     *
     * Set user interface timing information, used to configure clock source,
     * clock size and clock frequency division ratio
     */
    s32Ret = HI_MPI_VO_SetUserIntfSyncInfo(VoDev, &stUserInfo);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return HI_FAILURE;
    }

    /*
     * 启用视频输出设备
     * Enable video output device
     */
    s32Ret = HI_MPI_VO_Enable(VoDev);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("failed with %#x!\n", s32Ret);
        return HI_FAILURE;
    }

    return s32Ret;
}

HI_S32 SampleCommVoStartChnModeMux(SAMPLE_VO_MODE_E enMode)
{
    int s32Ret;
    switch (enMode) {
        case VO_MODE_1MUX:
            g_sampleVoModeMux.u32WndNum = 1;
            g_sampleVoModeMux.u32Square = 1;
            break;
        case VO_MODE_2MUX:
            g_sampleVoModeMux.u32WndNum = 2; // 2: 2MUX-WndNum
            g_sampleVoModeMux.u32Square = 2; // 2: 2MUX-Square
            break;
        case VO_MODE_4MUX:
            g_sampleVoModeMux.u32WndNum = 4; // 4: 4MUX-WndNum
            g_sampleVoModeMux.u32Square = 2; // 2: 4MUX-Square
            break;
        case VO_MODE_8MUX:
            g_sampleVoModeMux.u32WndNum = 8; // 8: 8MUX-WndNum
            g_sampleVoModeMux.u32Square = 3; // 3: 8MUX-Square
            break;
        case VO_MODE_9MUX:
            g_sampleVoModeMux.u32WndNum = 9; // 9: 9MUX-WndNum
            g_sampleVoModeMux.u32Square = 3; // 3: 9MUX-Square
            break;
        case VO_MODE_16MUX:
            g_sampleVoModeMux.u32WndNum = 16; // 16: 16MUX-WndNum
            g_sampleVoModeMux.u32Square = 4; // 4: 16MUX-Square
            break;
        case VO_MODE_25MUX:
            g_sampleVoModeMux.u32WndNum = 25; // 25: 25MUX-WndNum
            g_sampleVoModeMux.u32Square = 5; // 5: 25MUX-Square
            break;
        case VO_MODE_36MUX:
            g_sampleVoModeMux.u32WndNum = 36; // 36: 36MUX-WndNum
            g_sampleVoModeMux.u32Square = 6; // 6: 36MUX-Square
            break;
        case VO_MODE_49MUX:
            g_sampleVoModeMux.u32WndNum = 49; // 49: 49MUX-WndNum
            g_sampleVoModeMux.u32Square = 7; // 7: 49MUX-Square
            break;
        case VO_MODE_2X4:
            g_sampleVoModeMux.u32WndNum = 8; // 8: 2X4-WndNum
            g_sampleVoModeMux.u32Square = 3; // 3: 2X4-Square
            g_sampleVoModeMux.u32Row    = 4; // 4: 2X4-Row
            g_sampleVoModeMux.u32Col    = 2; // 2: 2X4-Col
            break;
        default:
            SAMPLE_PRT("failed with %#x!\n", s32Ret);
            return HI_FAILURE;
    }

    return HI_SUCCESS;
}

HI_S32 SampleCommVoStartChnMipi(VO_LAYER VoLayer, SAMPLE_VO_MODE_E enMode)
{
    HI_S32 i;
    HI_S32 s32Ret    = HI_SUCCESS;
    HI_U32 u32Width  = 0;
    HI_U32 u32Height = 0;
    VO_CHN_ATTR_S         stChnAttr;
    VO_VIDEO_LAYER_ATTR_S stLayerAttr;

    s32Ret = SampleCommVoStartChnModeMux(enMode);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "for SampleCommVoStartChnModeMux FAIL, s32Ret=%x\n", s32Ret);

    /*
     * 获取视频层属性
     * Get video layer properties
     */
    s32Ret = HI_MPI_VO_GetVideoLayerAttr(VoLayer, &stLayerAttr);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "for HI_MPI_VO_GetVideoLayerAttr FAIL, s32Ret=%x\n", s32Ret);
    u32Width  = stLayerAttr.stImageSize.u32Width;
    u32Height = stLayerAttr.stImageSize.u32Height;
    SAMPLE_PRT("enMode:%d, u32Width:%d, u32Height:%d, u32Square:%d\n", enMode,
        u32Width, u32Height, g_sampleVoModeMux.u32Square);

    for (i = 0; i < g_sampleVoModeMux.u32WndNum; i++) {
        if (enMode == VO_MODE_1MUX  || enMode == VO_MODE_2MUX  || enMode == VO_MODE_4MUX  ||
            enMode == VO_MODE_8MUX  || enMode == VO_MODE_9MUX  || enMode == VO_MODE_16MUX ||
            enMode == VO_MODE_25MUX || enMode == VO_MODE_36MUX || enMode == VO_MODE_49MUX) {
            stChnAttr.stRect.s32X       = HI_ALIGN_DOWN((u32Width / g_sampleVoModeMux.u32Square) *
                (i % g_sampleVoModeMux.u32Square), ALIGN_DOWN_SIZE);
            stChnAttr.stRect.s32Y       = HI_ALIGN_DOWN((u32Height / g_sampleVoModeMux.u32Square) *
                (i / g_sampleVoModeMux.u32Square), ALIGN_DOWN_SIZE);
            stChnAttr.stRect.u32Width   = HI_ALIGN_DOWN(u32Width / g_sampleVoModeMux.u32Square, ALIGN_DOWN_SIZE);
            stChnAttr.stRect.u32Height  = HI_ALIGN_DOWN(u32Height / g_sampleVoModeMux.u32Square, ALIGN_DOWN_SIZE);
            stChnAttr.u32Priority       = 0;
            stChnAttr.bDeflicker        = HI_FALSE;
        } else if (enMode == VO_MODE_2X4) {
            stChnAttr.stRect.s32X       = HI_ALIGN_DOWN((u32Width / g_sampleVoModeMux.u32Col) *
                (i % g_sampleVoModeMux.u32Col), ALIGN_DOWN_SIZE);
            stChnAttr.stRect.s32Y       = HI_ALIGN_DOWN((u32Height / g_sampleVoModeMux.u32Row) *
                (i / g_sampleVoModeMux.u32Col), ALIGN_DOWN_SIZE);
            stChnAttr.stRect.u32Width   = HI_ALIGN_DOWN(u32Width / g_sampleVoModeMux.u32Col, ALIGN_DOWN_SIZE);
            stChnAttr.stRect.u32Height  = HI_ALIGN_DOWN(u32Height / g_sampleVoModeMux.u32Row, ALIGN_DOWN_SIZE);
            stChnAttr.u32Priority       = 0;
            stChnAttr.bDeflicker        = HI_FALSE;
        }

        /*
         * 配置指定视频输出通道的属性
         * Set properties for the specified video output channel
         */
        s32Ret = HI_MPI_VO_SetChnAttr(VoLayer, i, &stChnAttr);
        SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "for HI_MPI_VO_SetChnAttr FAIL, s32Ret=%x\n", s32Ret);

        /*
         * 设置指定视频输出通道的旋转角度
         * Set video output channel rotation angle
         */
        s32Ret = HI_MPI_VO_SetChnRotation(VoLayer, i, ROTATION_90);
        SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "for HI_MPI_VO_SetChnRotation FAIL, s32Ret=%x\n", s32Ret);

        /*
         * 启用指定的视频输出通道
         * Enables the specified video output channel
         */
        s32Ret = HI_MPI_VO_EnableChn(VoLayer, i);
        SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "for HI_MPI_VO_EnableChn FAIL, s32Ret=%x\n", s32Ret);
    }

    return HI_SUCCESS;
}

static HI_VOID StVoPubAttrCfg(SAMPLE_VO_CONFIG_S *pstVoConfig)
{
    HI_ASSERT(pstVoConfig);
    /*
     * 定义视频输出公共属性结构体
     * Define the video output public attribute structure
     */
    stVoPubAttr.enIntfType  = VO_INTF_MIPI;
    stVoPubAttr.enIntfSync  = VO_OUTPUT_USER;
    stVoPubAttr.stSyncInfo.bSynm = 0;
    stVoPubAttr.stSyncInfo.bIop = 1;
    stVoPubAttr.stSyncInfo.u8Intfb = 0;

    stVoPubAttr.stSyncInfo.u16Hmid = 1;
    stVoPubAttr.stSyncInfo.u16Bvact = 1;
    stVoPubAttr.stSyncInfo.u16Bvbb = 1;
    stVoPubAttr.stSyncInfo.u16Bvfb = 1;

    stVoPubAttr.stSyncInfo.bIdv = 0;
    stVoPubAttr.stSyncInfo.bIhs = 0;
    stVoPubAttr.stSyncInfo.bIvs = 0;

    stVoPubAttr.stSyncInfo.u16Hact = 480; // 480: Horizontal effective area. Unit: pixel
    stVoPubAttr.stSyncInfo.u16Hbb = 60; // 60: Horizontal blanking of the rear shoulder. Unit: pixel
    stVoPubAttr.stSyncInfo.u16Hfb = 50; // 50: Horizontal blanking of the front shoulder. Unit: pixel
    stVoPubAttr.stSyncInfo.u16Hpw = 10; // 10: The width of the horizontal sync signal. Unit: pixel
    stVoPubAttr.stSyncInfo.u16Vact = 800; // 800: Vertical effective area. Unit: line
    stVoPubAttr.stSyncInfo.u16Vbb = 24; // 24: Vertical blanking of the rear shoulder.  Unit: line
    stVoPubAttr.stSyncInfo.u16Vfb = 20; // 20: Vertical blanking of the front shoulder.  Unit: line
    stVoPubAttr.stSyncInfo.u16Vpw = 4; // 4: The width of the vertical sync signal. Unit: line
    stVoPubAttr.u32BgColor  = pstVoConfig->u32BgColor;
}

static HI_VOID StLayerAttrCfg(SAMPLE_VO_CONFIG_S *pstVoConfig)
{
    HI_ASSERT(pstVoConfig);
    stLayerAttr.bClusterMode     = HI_FALSE;
    stLayerAttr.bDoubleFrame    = HI_FALSE;
    stLayerAttr.enPixFormat       = pstVoConfig->enPixFormat;

    stLayerAttr.stDispRect.s32X = 0;
    stLayerAttr.stDispRect.s32Y = 0;
    stLayerAttr.enDstDynamicRange     = pstVoConfig->enDstDynamicRange;
}

/*
 * 启动VO到MIPI lcd通路
 * Start VO to MIPI lcd
 */
HI_S32 SampleCommVoStartMipi(SAMPLE_VO_CONFIG_S *pstVoConfig)
{
    HI_S32 s32Ret;

    HI_ASSERT(pstVoConfig);
    StVoPubAttrCfg(pstVoConfig);
    s32Ret = SampleCommVoStartDevMipi(pstVoConfig->VoDev, &stVoPubAttr);
    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "StartDevMipi FAIL, ret=%x\n", s32Ret);
    /*
     * 获得MIPI设备的宽和高
     * Get MIPI device Height and width
     */
    s32Ret = SampleCommVoGetWhMipi(stVoPubAttr.enIntfSync,
        &stLayerAttr.stDispRect.u32Width, &stLayerAttr.stDispRect.u32Height, &stLayerAttr.u32DispFrmRt);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL, "VoGetWhMipi fail, err(%#x)\n", s32Ret);

    StLayerAttrCfg(pstVoConfig);

    /*
     * 如果存在变化，设置显示矩形框
     * Set display rectangle if changed
     */
    if (memcmp(&pstVoConfig->stDispRect, &stDefDispRect, sizeof(RECT_S)) != 0) {
        memcpy_s(&stLayerAttr.stDispRect, sizeof(stLayerAttr.stDispRect),
            &pstVoConfig->stDispRect, sizeof(RECT_S));
    }

    /*
     * 如果存在变化，设置图片大小
     * Set image size if changed
     */
    if (memcmp(&pstVoConfig->stImageSize, &stDefImageSize, sizeof(SIZE_S)) != 0) {
        memcpy_s(&stLayerAttr.stImageSize, sizeof(stLayerAttr.stImageSize),
            &pstVoConfig->stImageSize, sizeof(SIZE_S));
    }
    stLayerAttr.stImageSize.u32Width  = stLayerAttr.stDispRect.u32Width = 480; // 480: video layer canvas Width
    stLayerAttr.stImageSize.u32Height = stLayerAttr.stDispRect.u32Height = 800; // 800: video layer canvas Height

    if (pstVoConfig->u32DisBufLen) {
        /*
         * 设置显示缓冲的长度
         * Set buffer length
         */
        s32Ret = HI_MPI_VO_SetDisplayBufLen(pstVoConfig->VoDev, pstVoConfig->u32DisBufLen);
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL, "HI_MPI_VO_SetDisplayBufLen fail, err(%#x)\n", s32Ret);
    }
    if (VO_PART_MODE_MULTI == pstVoConfig->enVoPartMode) {
        /*
         * 设置视频层的分割模式
         * Set the segmentation mode of the video layer
         */
        s32Ret = HI_MPI_VO_SetVideoLayerPartitionMode(pstVoConfig->VoDev, pstVoConfig->enVoPartMode);
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL, "SetVideoLayerMode fail, err(%#x)\n", s32Ret);
    }

    s32Ret = SAMPLE_COMM_VO_StartLayer(pstVoConfig->VoDev, &stLayerAttr); // start layer
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL, "VO_StartLayer fail, err(%#x)\n", s32Ret);

    if (VO_INTF_MIPI == pstVoConfig->enVoIntfType) {
        s32Ret = HI_MPI_VO_GetVideoLayerCSC(pstVoConfig->VoDev, &stVideoCSC); // get video layerCSC
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL, "GetVideoLayerCSC fail, err(%#x)\n", s32Ret);
        stVideoCSC.enCscMatrix = VO_CSC_MATRIX_BT709_TO_RGB_PC;
        s32Ret = HI_MPI_VO_SetVideoLayerCSC(pstVoConfig->VoDev, &stVideoCSC); // Set video layer CSC
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL, "SetVideoLayerCSC fail, err(%#x)\n", s32Ret);
    }

    s32Ret = SampleCommVoStartChnMipi(pstVoConfig->VoDev, pstVoConfig->enVoMode); // start vo channels
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL1, "VoStartChnMipi fail, err(%#x)\n", s32Ret);
    return HI_SUCCESS;

FAIL1:
    SAMPLE_COMM_VO_StopLayer(pstVoConfig->VoDev);
FAIL:
    SAMPLE_COMM_VO_StopDev(pstVoConfig->VoDev);
    return s32Ret;
}

/*
 * 初始化vi配置
 * Init ViCfg
 */
void ViCfgInit(ViCfg* self)
{
    HI_ASSERT(self);
    if (memset_s(self, sizeof(*self), 0, sizeof(*self)) != EOK) {
        HI_ASSERT(0);
    }

    SAMPLE_COMM_VI_GetSensorInfo(self);
    self->s32WorkingViNum = 1;
    self->as32WorkingViId[0] = 0;

    self->astViInfo[0].stSnsInfo.MipiDev =
        SAMPLE_COMM_VI_GetComboDevBySensor(self->astViInfo[0].stSnsInfo.enSnsType, 0);
    self->astViInfo[0].stSnsInfo.s32BusId = 0;
}

/*
 * 设置VI设备信息
 * Set VI device information
 */
void ViCfgSetDev(ViCfg* self, int devId, WDR_MODE_E wdrMode)
{
    HI_ASSERT(self);
    HI_ASSERT((int)wdrMode < WDR_MODE_BUTT);

    self->astViInfo[0].stDevInfo.ViDev = devId;
    self->astViInfo[0].stDevInfo.enWDRMode = (int)wdrMode < 0 ? WDR_MODE_NONE : wdrMode;
}

/*
 * 设置VI的PIPE信息
 * Set the PIPE information of the VI
 */
void ViCfgSetPipe(ViCfg* self, int pipe0Id, int pipe1Id, int pipe2Id, int pipe3Id)
{
    HI_ASSERT(self);

    self->astViInfo[0].stPipeInfo.aPipe[APIPE0] = pipe0Id;
    self->astViInfo[0].stPipeInfo.aPipe[APIPE1] = pipe1Id;
    self->astViInfo[0].stPipeInfo.aPipe[APIPE2] = pipe2Id;
    self->astViInfo[0].stPipeInfo.aPipe[APIPE3] = pipe3Id;
}

/*
 * 设置VI通道
 * Set up the VI channel
 */
void ViCfgSetChn(ViCfg* self, int chnId, PIXEL_FORMAT_E pixFormat,
    VIDEO_FORMAT_E videoFormat, DYNAMIC_RANGE_E dynamicRange)
{
    HI_ASSERT(self);
    HI_ASSERT((int)pixFormat < PIXEL_FORMAT_BUTT);
    HI_ASSERT((int)videoFormat < VIDEO_FORMAT_BUTT);
    HI_ASSERT((int)dynamicRange < DYNAMIC_RANGE_BUTT);

    self->astViInfo[0].stChnInfo.ViChn = chnId;
    self->astViInfo[0].stChnInfo.enPixFormat =
        (int)pixFormat < 0 ? PIXEL_FORMAT_YVU_SEMIPLANAR_420 : pixFormat;
    self->astViInfo[0].stChnInfo.enVideoFormat =
        (int)videoFormat < 0 ? VIDEO_FORMAT_LINEAR : videoFormat;
    self->astViInfo[0].stChnInfo.enDynamicRange =
        (int)dynamicRange < 0 ? DYNAMIC_RANGE_SDR8 : dynamicRange;
}

/*
 * 初始化VPSS配置
 * Init VpssCfg
 */
void VpssCfgInit(VpssCfg* self)
{
    HI_ASSERT(self);
    if (memset_s(self, sizeof(*self), 0, sizeof(*self)) != EOK) {
        HI_ASSERT(0);
    }
    self->grpId = -1;
    self->chnNum = 0;
}

/*
 * 设置VPSS组
 * Set up VPSS Group
 */
void VpssCfgSetGrp(VpssCfg* self,
    int grpId, const VPSS_GRP_ATTR_S* grpAttr, int maxWidth, int maxHeight)
{
    HI_ASSERT(self);
    HI_ASSERT(grpId >= 0);

    self->grpId = grpId;

    if (grpAttr) {
        self->grpAttr = *grpAttr;
    } else { // Set as default
        self->grpAttr.u32MaxW = maxWidth < 0 ? 0 : maxWidth;
        self->grpAttr.u32MaxH = maxHeight < 0 ? 0 : maxHeight;
        self->grpAttr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        self->grpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
        self->grpAttr.stFrameRate.s32SrcFrameRate = -1;
        self->grpAttr.stFrameRate.s32DstFrameRate = -1;
        self->grpAttr.bNrEn = HI_TRUE;
    }
}

/*
 * 增加一个VPSS通道
 * Add a VPSS channel
 */
VPSS_CHN_ATTR_S* VpssCfgAddChn(VpssCfg* self,
    int chnId, const VPSS_CHN_ATTR_S* chnAttr, int width, int height)
{
    HI_ASSERT(self);
    HI_ASSERT(self->chnNum < (sizeof(self->chnCfgs) / sizeof((self->chnCfgs)[0])));
    static const uint32_t depthDef = 2;//2;
    VpssChnCfg *chnCfg = &self->chnCfgs[self->chnNum];

    if (chnAttr) {
        chnCfg->attr = *chnAttr;
    } else { // Set as default
        chnCfg->attr.u32Width = width < 0 ? 0 : width;
        chnCfg->attr.u32Height = height < 0 ? 0 : height;
        chnCfg->attr.enChnMode = VPSS_CHN_MODE_USER;
        chnCfg->attr.enVideoFormat = VIDEO_FORMAT_LINEAR;
        chnCfg->attr.enPixelFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
        chnCfg->attr.enDynamicRange = DYNAMIC_RANGE_SDR8;
        chnCfg->attr.enCompressMode = COMPRESS_MODE_NONE;
        chnCfg->attr.stFrameRate.s32SrcFrameRate = -1;
        chnCfg->attr.stFrameRate.s32DstFrameRate = -1;
        chnCfg->attr.u32Depth = depthDef;
        chnCfg->attr.bMirror = HI_FALSE;
        chnCfg->attr.bFlip = HI_FALSE;
        chnCfg->attr.stAspectRatio.enMode = ASPECT_RATIO_NONE;
    }
    chnCfg->id = chnId;

    self->chnNum++;
    return &chnCfg->attr;
}

/*
 * 根据VPSS配置来启动VPSS
 * Start VPSS according to VPSS config
 */
int VpssStart(const VpssCfg* cfg)
{
    HI_ASSERT(cfg);
    VPSS_GRP grpId = cfg->grpId;
    HI_S32 ret;

    /*
     * 创建一个VPSS GROUP
     * Create a VPSS GROUP
     */
    ret = HI_MPI_VPSS_CreateGrp(grpId, &cfg->grpAttr);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_VPSS_CreateGrp(%d) FAIL, ret=%#x\n", grpId, ret);
        return ret;
    }

    for (int i = 0; i < cfg->chnNum; i++) {
        /*
         * 设置VPSS通道属性
         * Set VPSS channel properties
         */
        ret = HI_MPI_VPSS_SetChnAttr(grpId, cfg->chnCfgs[i].id, &cfg->chnCfgs[i].attr);
        if (ret != 0) {
            SAMPLE_PRT("HI_MPI_VPSS_SetChnAttr(%d) FAIL, ret=%#x\n", cfg->chnCfgs[i].id, ret);
            return ret;
        }

        /*
         * 启用VPSS通道
         * Enable VPSS channel
         */
        ret = HI_MPI_VPSS_EnableChn(grpId, cfg->chnCfgs[i].id);
        if (ret != 0) {
            SAMPLE_PRT("HI_MPI_VPSS_EnableChn(%d) FAIL, ret=%#x\n", cfg->chnCfgs[i].id, ret);
            return ret;
        }
    }

    /*
     * 启用VPSS GROUP
     * Enable VPSS GROUP
     */
    ret = HI_MPI_VPSS_StartGrp(grpId);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_VPSS_StartGrp(%d) FAIL, ret=%#x\n", grpId, ret);
        return ret;
    }
    return HI_SUCCESS;
}

/*
 * 终止使用ViCfg启动的VI
 * Terminate VI started with ViCfg
 */
int ViStop(const ViCfg* viCfg)
{
    return SAMPLE_COMM_VI_StopVi((ViCfg*)viCfg);
}

/*
 * 停止使用VpssCfg启动的VPSS
 * Terminate VPSS started with VpssCfg
 */
int VpssStop(const VpssCfg* cfg)
{
    HI_ASSERT(cfg);
    VPSS_GRP grpId = cfg->grpId;
    HI_S32 ret;

    for (int i = 0; i < cfg->chnNum; i++) {
        /*
         * 禁用VPSS通道
         * Disable VPSS channel
         */
        ret = HI_MPI_VPSS_DisableChn(grpId, cfg->chnCfgs[i].id);
        if (ret != 0) {
            SAMPLE_PRT("HI_MPI_VPSS_DisableChn(%d, %d) FAIL, ret=%#x\n", grpId, cfg->chnCfgs[i].id, ret);
            return ret;
        }
    }

    /*
     * 禁用VPSS GROUP
     * Stop VPSS GROUP
     */
    ret = HI_MPI_VPSS_StopGrp(grpId);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_VPSS_StopGrp(%d) FAIL, ret=%#x\n", grpId, ret);
        return ret;
    }

    /*
     * 销毁一个VPSS GROUP
     * Destroy a VPSS GROUP
     */
    ret = HI_MPI_VPSS_DestroyGrp(grpId);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_VPSS_DestroyGrp(%d) FAIL, ret=%#x\n", grpId, ret);
        return ret;
    }
    return HI_SUCCESS;
}

/*
 * 根据VI配置来启动VI
 * Start VI according to ViCfg
 */
int ViStart(const ViCfg* viCfg)
{
    static const uint32_t frmRateDef = 30;
    SAMPLE_SNS_TYPE_E snsType = viCfg->astViInfo[0].stSnsInfo.enSnsType;
    ISP_CTRL_PARAM_S ispCtrlParam;
    HI_U32 frmRate;
    HI_S32 ret;

    ret = SAMPLE_COMM_VI_SetParam((ViCfg*)viCfg);
    if (ret != 0) {
        SAMPLE_PRT("SAMPLE_COMM_VI_SetParam FAIL, ret=%#x\n", ret);
        return ret;
    }

    /*
     * 通过Sensor型号来获取帧率
     * Get the frame rate through the Sensor model
     */
    SAMPLE_COMM_VI_GetFrameRateBySensor(snsType, &frmRate);
    ret = HI_MPI_ISP_GetCtrlParam(viCfg->astViInfo[0].stPipeInfo.aPipe[0], &ispCtrlParam);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_ISP_GetCtrlParam FAIL, ret=%#x\n", ret);
        return ret;
    }

    ispCtrlParam.u32StatIntvl = frmRate / frmRateDef;
    ret = HI_MPI_ISP_SetCtrlParam(viCfg->astViInfo[0].stPipeInfo.aPipe[0], &ispCtrlParam);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_ISP_SetCtrlParam FAIL, ret=%#x\n", ret);
        return ret;
    }

    ret = SAMPLE_COMM_VI_StartVi((ViCfg*)viCfg);
    if (ret != 0) {
        SAMPLE_PRT("SAMPLE_COMM_VI_StartVi FAIL, ret=%#x\n", ret);
        return ret;
    }

    return HI_SUCCESS;
}

/*
 * 将VI绑定到VPSS
 * Bind VI to VPSS
 */
int ViBindVpss(VI_PIPE viPipe, VI_CHN viChn, VPSS_GRP vpssGrp)
{
    MPP_CHN_S srcChn;
    MPP_CHN_S dstChn;

    srcChn.enModId = HI_ID_VI;
    srcChn.s32DevId = viPipe;
    srcChn.s32ChnId = viChn;

    dstChn.enModId = HI_ID_VPSS;
    dstChn.s32DevId = vpssGrp;
    dstChn.s32ChnId = 0;

    int ret = HI_MPI_SYS_Bind(&srcChn, &dstChn);
    if (ret != 0) {
        SAMPLE_PRT("HI_MPI_SYS_Bind(VI:%d, VPSS:%d) FAIL, ret=%#x\n", viChn, vpssGrp, ret);
        return ret;
    }

    return ret;
}

/*
 * 新的MppSess
 * New MppSess
 */
static MppSess* MppSessNew(void)
{
    MppSess *sess = (MppSess*)malloc(sizeof(*sess));
    if (sess == NULL) {
        SAMPLE_PRT("%s: malloc failed!\n", __FUNCTION__);
        HI_ASSERT(sess);
    }

    if (memset_s(sess, sizeof(*sess), 0, sizeof(*sess)) != EOK) {
        HI_ASSERT(0);
    }

    sess->vpssGrp = -1;
    sess->vpssChn0 = -1;
    sess->vpssChn1 = -1;

    return sess;
}

/*
 * 创建并启动{VI->VPSS}MppSess
 * Create and start {VI->VPSS}MppSess
 */
int ViVpssCreate(MppSess** sess, const ViCfg* viCfg, const VpssCfg* vpssCfg)
{
    HI_ASSERT(sess && viCfg && vpssCfg);
    *sess = NULL;
    int res;
    int ret;

    ret = ViStart(viCfg);
    SAMPLE_CHECK_EXPR_GOTO(ret != HI_SUCCESS, FAIL1,
        "vi start fail, err(%#x)\n", ret);

    ret = VpssStart(vpssCfg);
    SAMPLE_CHECK_EXPR_GOTO(ret != HI_SUCCESS, FAIL2,
        "vpss start fail, err(%#x)\n", ret);

    VI_PIPE pipeId = viCfg->astViInfo[0].stPipeInfo.aPipe[0];
    VI_CHN chnId = viCfg->astViInfo[0].stChnInfo.ViChn;
    ret = ViBindVpss(pipeId, chnId, vpssCfg->grpId);
    SAMPLE_CHECK_EXPR_GOTO(ret != HI_SUCCESS, FAIL3,
        "vi bind vpss fail, err(%#x)\n", ret);

    MppSess *self = MppSessNew(); // todo:realease malloc
    *sess = self;
    self->viCfg = *viCfg;
    self->vpssCfg = *vpssCfg;
    self->used |= MPP_VI;
    self->used |= MPP_VPSS;
    self->vpssGrp = vpssCfg->grpId;
    self->vpssChn0 = vpssCfg->chnCfgs[0].id;
    self->vpssChn1 = vpssCfg->chnNum > 1 ? vpssCfg->chnCfgs[1].id : -1;
    return 0;

    FAIL3:
        res = VpssStop(vpssCfg);
        SAMPLE_PRT("ViVpssCreate\n");
        if (res != 0) {
            SAMPLE_PRT("VpssStop FAIL, ret=%#x\n", res);
        }
    FAIL2:
        ViStop(viCfg);
    FAIL1:
        return ret;
}

static HI_FLOAT IVE_QuickExp(HI_S32 s32Value)
{
    HI_U32 tmp_val;
    /* calculate exp by lookup table */
    if (s32Value < 0) {
        tmp_val = *((HI_U32 *)&s32Value);
        tmp_val = (~tmp_val + 0x00000001);
        return (s_af32ExpCoef[5][tmp_val & 0x0000000F] * s_af32ExpCoef[6][(tmp_val >> 4) & 0x0000000F] *
            s_af32ExpCoef[7][(tmp_val >> 8) & 0x0000000F] * s_af32ExpCoef[8][(tmp_val >> 12) & 0x0000000F] *
            s_af32ExpCoef[9][(tmp_val >> 16) & 0x0000000F]);
    } else {
        tmp_val = (HI_U32)s32Value;
        return (s_af32ExpCoef[0][tmp_val & 0x0000000F] * s_af32ExpCoef[1][(tmp_val >> 4) & 0x0000000F] *
            s_af32ExpCoef[2][(tmp_val >> 8) & 0x0000000F] * s_af32ExpCoef[3][(tmp_val >> 12) & 0x0000000F] *
            s_af32ExpCoef[4][(tmp_val >> 16) & 0x0000000F]);
    }
}

static HI_S32 IVE_SoftMax(HI_FLOAT *pf32Src, HI_U32 u32Num)
{
    HI_FLOAT f32Max = 0;
    HI_FLOAT f32Sum = 0;
    HI_U32 i;

    for (i = 0; i < u32Num; ++i) {
        if (f32Max < pf32Src[i]) {
            f32Max = pf32Src[i];
        }
    }

    for (i = 0; i < u32Num; ++i) {
        pf32Src[i] = (HI_FLOAT)IVE_QuickExp((HI_S32)((pf32Src[i] - f32Max) * SAMPLE_IVE_QUANT_BASE));
        f32Sum += pf32Src[i];
    }

    for (i = 0; i < u32Num; ++i) {
        pf32Src[i] /= f32Sum;
    }
    return HI_SUCCESS;
}

static void IVE_Argswap(HI_S32 *ps32Src1, HI_S32 *ps32Src2)
{
    HI_U32 i = 0;
    HI_S32 u32Tmp = 0;
    for (i = 0; i < SAMPLE_IVE_PROPOSAL_WIDTH; i++) {
        u32Tmp = ps32Src1[i];
        ps32Src1[i] = ps32Src2[i];
        ps32Src2[i] = u32Tmp;
    }
}

static HI_S32 IVE_NonRecursiveArgQuickSort(HI_S32 *ps32Array, HI_S32 s32Low, HI_S32 s32High,
    SAMPLE_IVE_STACK_S *pstStack, HI_U32 u32MaxNum)
{
    HI_S32 i = s32Low;
    HI_S32 j = s32High;
    HI_S32 s32Top = 0;
    HI_S32 offset = SAMPLE_IVE_SCORE_OFFSET;
    HI_S32 s32KeyConfidence = ps32Array[SAMPLE_IVE_PROPOSAL_WIDTH * s32Low + offset];
    pstStack[s32Top].s32Min = s32Low;
    pstStack[s32Top].s32Max = s32High;

    while (s32Top > -1) {
        s32Low = pstStack[s32Top].s32Min;
        s32High = pstStack[s32Top].s32Max;
        i = s32Low;
        j = s32High;
        s32Top--;

        s32KeyConfidence = ps32Array[SAMPLE_IVE_PROPOSAL_WIDTH * s32Low + offset];

        while (i < j) {
            while ((i < j) && (s32KeyConfidence > ps32Array[j * SAMPLE_IVE_PROPOSAL_WIDTH + offset])) {
                j--;
            }
            if (i < j) {
                IVE_Argswap(&ps32Array[i * SAMPLE_IVE_PROPOSAL_WIDTH], &ps32Array[j * SAMPLE_IVE_PROPOSAL_WIDTH]);
                i++;
            }

            while ((i < j) && (s32KeyConfidence < ps32Array[i * SAMPLE_IVE_PROPOSAL_WIDTH + offset])) {
                i++;
            }
            if (i < j) {
                IVE_Argswap(&ps32Array[i * SAMPLE_IVE_PROPOSAL_WIDTH], &ps32Array[j * SAMPLE_IVE_PROPOSAL_WIDTH]);
                j--;
            }
        }

        if (s32Low <= (HI_S32)u32MaxNum) {
            if (s32Low < i - 1) {
                s32Top++;
                pstStack[s32Top].s32Min = s32Low;
                pstStack[s32Top].s32Max = i - 1;
            }

            if (s32High > i + 1) {
                s32Top++;
                pstStack[s32Top].s32Min = i + 1;
                pstStack[s32Top].s32Max = s32High;
            }
        }
    }
    return HI_SUCCESS;
}

static HI_S32 IVE_Overlap(HI_S32 s32XMin1, HI_S32 s32YMin1, HI_S32 s32XMax1, HI_S32 s32YMax1, HI_S32 s32XMin2,
    HI_S32 s32YMin2, HI_S32 s32XMax2, HI_S32 s32YMax2, HI_S32 *s32AreaSum, HI_S32 *s32AreaInter)
{
    HI_S32 s32Inter = 0;
    HI_S32 s32Total = 0;
    HI_S32 s32XMin = 0;
    HI_S32 s32YMin = 0;
    HI_S32 s32XMax = 0;
    HI_S32 s32YMax = 0;
    HI_S32 s32Area1 = 0;
    HI_S32 s32Area2 = 0;
    HI_S32 s32InterWidth = 0;
    HI_S32 s32InterHeight = 0;

    s32XMin = SAMPLE_IVE_MAX(s32XMin1, s32XMin2);
    s32YMin = SAMPLE_IVE_MAX(s32YMin1, s32YMin2);
    s32XMax = SAMPLE_IVE_MIN(s32XMax1, s32XMax2);
    s32YMax = SAMPLE_IVE_MIN(s32YMax1, s32YMax2);

    s32InterWidth = s32XMax - s32XMin + 1;
    s32InterHeight = s32YMax - s32YMin + 1;

    s32InterWidth = (s32InterWidth >= 0) ? s32InterWidth : 0;
    s32InterHeight = (s32InterHeight >= 0) ? s32InterHeight : 0;

    s32Inter = s32InterWidth * s32InterHeight;
    s32Area1 = (s32XMax1 - s32XMin1 + 1) * (s32YMax1 - s32YMin1 + 1);
    s32Area2 = (s32XMax2 - s32XMin2 + 1) * (s32YMax2 - s32YMin2 + 1);

    s32Total = s32Area1 + s32Area2 - s32Inter;

    *s32AreaSum = s32Total;
    *s32AreaInter = s32Inter;
    return HI_SUCCESS;
}

static HI_S32 IVE_FilterLowScoreBbox(HI_S32 *ps32Proposals, HI_U32 u32AnchorsNum, HI_U32 u32FilterThresh,
    HI_U32 *u32NumAfterFilter)
{
    HI_U32 u32ProposalCnt = u32AnchorsNum;
    HI_U32 i = 0;

    if (u32FilterThresh > 0) {
        for (i = 0; i < u32AnchorsNum; i++) {
            if (ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_SCORE_OFFSET] < (HI_S32)u32FilterThresh) {
                ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET ] = 1;
            }
        }

        u32ProposalCnt = 0;
        for (i = 0; i < u32AnchorsNum; i++) {
            if (ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET ] == 0) {
                ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * u32ProposalCnt] =
                    ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i];
                ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * u32ProposalCnt + SAMPLE_IVE_Y_MIN_OFFSET] =
                    ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_Y_MIN_OFFSET];
                ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * u32ProposalCnt + SAMPLE_IVE_X_MAX_OFFSET] =
                    ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_X_MAX_OFFSET];
                ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * u32ProposalCnt + SAMPLE_IVE_Y_MAX_OFFSET] =
                    ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_Y_MAX_OFFSET];
                ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * u32ProposalCnt + SAMPLE_IVE_SCORE_OFFSET] =
                    ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_SCORE_OFFSET];
                ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * u32ProposalCnt + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET ] =
                    ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET ];
                u32ProposalCnt++;
            }
        }
    }
    *u32NumAfterFilter = u32ProposalCnt;
    return HI_SUCCESS;
}

static HI_S32 IVE_NonMaxSuppression(HI_S32 *ps32Proposals, HI_U32 u32AnchorsNum, HI_U32 u32NmsThresh,
    HI_U32 u32MaxRoiNum)
{
    HI_S32 s32XMin1 = 0;
    HI_S32 s32YMin1 = 0;
    HI_S32 s32XMax1 = 0;
    HI_S32 s32YMax1 = 0;
    HI_S32 s32XMin2 = 0;
    HI_S32 s32YMin2 = 0;
    HI_S32 s32XMax2 = 0;
    HI_S32 s32YMax2 = 0;
    HI_S32 s32AreaTotal = 0;
    HI_S32 s32AreaInter = 0;
    HI_U32 i, j;
    HI_U32 u32Num = 0;
    HI_BOOL bNoOverlap = HI_TRUE;

    for (i = 0; i < u32AnchorsNum && u32Num < u32MaxRoiNum; i++) {
        if (ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET ] == 0) {
            u32Num++;
            s32XMin1 = ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i];
            s32YMin1 = ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_Y_MIN_OFFSET];
            s32XMax1 = ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_X_MAX_OFFSET];
            s32YMax1 = ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_Y_MAX_OFFSET];
            for (j = i + 1; j < u32AnchorsNum; j++) {
                if (ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * j + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET ] == 0) {
                    s32XMin2 = ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * j];
                    s32YMin2 = ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * j + SAMPLE_IVE_Y_MIN_OFFSET];
                    s32XMax2 = ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * j + SAMPLE_IVE_X_MAX_OFFSET];
                    s32YMax2 = ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * j + SAMPLE_IVE_Y_MAX_OFFSET];
                    bNoOverlap = (s32XMin2 > s32XMax1) || (s32XMax2 < s32XMin1) || (s32YMin2 > s32YMax1) ||
                        (s32YMax2 < s32YMin1);
                    if (bNoOverlap) {
                        continue;
                    }
                    (void)IVE_Overlap(s32XMin1, s32YMin1, s32XMax1, s32YMax1, s32XMin2, s32YMin2, s32XMax2, s32YMax2,
                        &s32AreaTotal, &s32AreaInter);
                    if (s32AreaInter * SAMPLE_IVE_QUANT_BASE > ((HI_S32)u32NmsThresh * s32AreaTotal)) {
                        if (ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_SCORE_OFFSET] >=
                            ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * j + SAMPLE_IVE_SCORE_OFFSET]) {
                            ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * j + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET ] = 1;
                        } else {
                            ps32Proposals[SAMPLE_IVE_PROPOSAL_WIDTH * i + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET ] = 1;
                        }
                    }
                }
            }
        }
    }
    return HI_SUCCESS;
}

static HI_S32 IVE_Rpn(HI_S32 **pps32Src, HI_U32 u32NumRatioAnchors, HI_U32 u32NumScaleAnchors, HI_U32 *au32Scales,
    HI_U32 *au32Ratios, HI_U32 u32OriImHeight, HI_U32 u32OriImWidth, HI_U32 *pu32ConvHeight, HI_U32 *pu32ConvWidth,
    HI_U32 *pu32ConvChannel, HI_U32 u32ConvStride, HI_U32 u32MaxRois, HI_U32 u32MinSize, HI_U32 u32SpatialScale,
    HI_U32 u32NmsThresh, HI_U32 u32FilterThresh, HI_U32 u32NumBeforeNms, HI_U32 *pu32MemPool,
    HI_S32 *ps32ProposalResult, HI_U32 *pu32NumRois)
{
    HI_U32 u32Size = 0;
    HI_S32 *ps32Anchors = NULL;
    HI_S32 *ps32BboxDelta = NULL;
    HI_S32 *ps32Proposals = NULL;
    HI_U32 *pu32Ptr = NULL;
    HI_S32 *ps32Ptr = NULL;
    HI_U32 u32NumAfterFilter = 0;
    HI_U32 u32NumAnchors = 0;
    HI_FLOAT f32BaseW = 0;
    HI_FLOAT f32BaseH = 0;
    HI_FLOAT f32BaseXCtr = 0;
    HI_FLOAT f32BaseYCtr = 0;
    HI_FLOAT f32SizeRatios = 0;
    HI_FLOAT *pf32RatioAnchors = NULL;
    HI_FLOAT *pf32Ptr = NULL;
    HI_FLOAT *pf32Ptr2 = NULL;
    HI_FLOAT *pf32ScaleAnchors = NULL;
    HI_FLOAT *pf32Scores = NULL;
    HI_FLOAT f32Ratios = 0;
    HI_FLOAT f32Size = 0;
    HI_U32 u32PixelInterval = 0;
    HI_U32 u32SrcBboxIndex = 0;
    HI_U32 u32SrcFgProbIndex = 0;
    HI_U32 u32SrcBgProbIndex = 0;
    HI_U32 u32SrcBboxBias = 0;
    HI_U32 u32SrcProbBias = 0;
    HI_U32 u32DesBox = 0;
    HI_U32 u32BgBlobSize = 0;
    HI_U32 u32AnchorsPerPixel = 0;
    HI_U32 u32MapSize = 0;
    HI_U32 u32LineSize = 0;
    HI_S32 *ps32Ptr2 = NULL;
    HI_S32 *ps32Ptr3 = NULL;
    HI_S32 s32ProposalWidth = 0;
    HI_S32 s32ProposalHeight = 0;
    HI_S32 s32ProposalCenterX = 0;
    HI_S32 s32ProposalCenterY = 0;
    HI_S32 s32PredW = 0;
    HI_S32 s32PredH = 0;
    HI_S32 s32PredCenterX = 0;
    HI_S32 s32PredCenterY = 0;
    HI_U32 u32DesBboxDeltaIndex = 0;
    HI_U32 u32DesScoreIndex = 0;
    HI_U32 u32RoiCount = 0;
    SAMPLE_IVE_STACK_S *pstStack = NULL;
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U32 c = 0;
    HI_U32 h = 0;
    HI_U32 w = 0;
    HI_U32 i = 0;
    HI_U32 j = 0;
    HI_U32 p = 0;
    HI_U32 q = 0;
    HI_U32 z = 0;
    HI_U32 au32BaseAnchor[SAMPLE_IVE_KCF_BASE_ANCHOR_ARR_NUM] = {0, 0, (u32MinSize -1), (u32MinSize -1)};

    /* Faster RCNN  */
    /* calculate the start pointer of each part in MemPool */
    pu32Ptr = (HI_U32 *)pu32MemPool;
    ps32Anchors = (HI_S32 *)pu32Ptr;
    u32NumAnchors = u32NumRatioAnchors * u32NumScaleAnchors * (pu32ConvHeight[0] * pu32ConvWidth[0]);
    u32Size = SAMPLE_IVE_COORDI_NUM * u32NumAnchors;
    pu32Ptr += u32Size;

    ps32BboxDelta = (HI_S32 *)pu32Ptr;
    pu32Ptr += u32Size;

    ps32Proposals = (HI_S32 *)pu32Ptr;
    u32Size = SAMPLE_IVE_PROPOSAL_WIDTH * u32NumAnchors;
    pu32Ptr += u32Size;

    pf32RatioAnchors = (HI_FLOAT *)pu32Ptr;
    pf32Ptr = (HI_FLOAT *)pu32Ptr;
    u32Size = u32NumRatioAnchors * SAMPLE_IVE_COORDI_NUM;
    pf32Ptr = pf32Ptr + u32Size;

    pf32ScaleAnchors = pf32Ptr;
    u32Size = u32NumScaleAnchors * u32NumRatioAnchors * SAMPLE_IVE_COORDI_NUM;
    pf32Ptr = pf32Ptr + u32Size;

    pf32Scores = pf32Ptr;
    u32Size = u32NumAnchors * SAMPLE_IVE_SCORE_NUM;
    pf32Ptr = pf32Ptr + u32Size;

    pstStack = (SAMPLE_IVE_STACK_S *)pf32Ptr;

    /* Generate the base anchor */
    f32BaseW = (HI_FLOAT)(au32BaseAnchor[SAMPLE_IVE_KCF_IDX_2] - au32BaseAnchor[SAMPLE_IVE_KCF_IDX_0] + 1);
    f32BaseH = (HI_FLOAT)(au32BaseAnchor[SAMPLE_IVE_KCF_IDX_3] - au32BaseAnchor[SAMPLE_IVE_KCF_IDX_1] + 1);
    f32BaseXCtr = (HI_FLOAT)(au32BaseAnchor[SAMPLE_IVE_KCF_IDX_0] + ((f32BaseW - 1) * SAMPLE_IVE_HALF));
    f32BaseYCtr = (HI_FLOAT)(au32BaseAnchor[SAMPLE_IVE_KCF_IDX_1] + ((f32BaseH - 1) * SAMPLE_IVE_HALF));

    /* Generate Ratio Anchors for the base anchor */
    pf32Ptr = pf32RatioAnchors;
    f32Size = f32BaseW * f32BaseH;
    for (i = 0; i < u32NumRatioAnchors; i++) {
        f32Ratios = (HI_FLOAT)au32Ratios[i] / SAMPLE_IVE_QUANT_BASE;
        f32SizeRatios = f32Size / f32Ratios;
        f32BaseW = sqrt(f32SizeRatios);
        f32BaseW = (HI_FLOAT)(1.0 *
            ((f32BaseW) >= 0 ? (HI_S32)(f32BaseW + SAMPLE_IVE_HALF) : (HI_S32)(f32BaseW - SAMPLE_IVE_HALF)));
        f32BaseH = f32BaseW * f32Ratios;
        f32BaseH = (HI_FLOAT)(1.0 *
            ((f32BaseH) >= 0 ? (HI_S32)(f32BaseH + SAMPLE_IVE_HALF) : (HI_S32)(f32BaseH - SAMPLE_IVE_HALF)));

        *pf32Ptr++ = (HI_FLOAT)(f32BaseXCtr - ((f32BaseW - 1) * SAMPLE_IVE_HALF));
        *(pf32Ptr++) = (HI_FLOAT)(f32BaseYCtr - ((f32BaseH - 1) * SAMPLE_IVE_HALF));
        *(pf32Ptr++) = (HI_FLOAT)(f32BaseXCtr + ((f32BaseW - 1) * SAMPLE_IVE_HALF));
        *(pf32Ptr++) = (HI_FLOAT)(f32BaseYCtr + ((f32BaseH - 1) * SAMPLE_IVE_HALF));
    }

    /* Generate Scale Anchors for each Ratio Anchor */
    pf32Ptr = pf32RatioAnchors;
    pf32Ptr2 = pf32ScaleAnchors;
    /* Generate Scale Anchors for one pixel */
    for (i = 0; i < u32NumRatioAnchors; i++) {
        for (j = 0; j < u32NumScaleAnchors; j++) {
            f32BaseW = *(pf32Ptr + SAMPLE_IVE_X_MAX_OFFSET) - *(pf32Ptr) + 1;
            f32BaseH = *(pf32Ptr + SAMPLE_IVE_Y_MAX_OFFSET) - *(pf32Ptr + SAMPLE_IVE_Y_MIN_OFFSET) + 1;
            f32BaseXCtr = (HI_FLOAT)(*(pf32Ptr) + ((f32BaseW - 1) * SAMPLE_IVE_HALF));
            f32BaseYCtr = (HI_FLOAT)(*(pf32Ptr + 1) + ((f32BaseH - 1) * SAMPLE_IVE_HALF));

            *(pf32Ptr2++) = (HI_FLOAT)(f32BaseXCtr -
                ((f32BaseW * ((HI_FLOAT)au32Scales[j] / SAMPLE_IVE_QUANT_BASE) - 1) * SAMPLE_IVE_HALF));
            *(pf32Ptr2++) = (HI_FLOAT)(f32BaseYCtr -
                ((f32BaseH * ((HI_FLOAT)au32Scales[j] / SAMPLE_IVE_QUANT_BASE) - 1) * SAMPLE_IVE_HALF));
            *(pf32Ptr2++) = (HI_FLOAT)(f32BaseXCtr +
                ((f32BaseW * ((HI_FLOAT)au32Scales[j] / SAMPLE_IVE_QUANT_BASE) - 1) * SAMPLE_IVE_HALF));
            *(pf32Ptr2++) = (HI_FLOAT)(f32BaseYCtr +
                ((f32BaseH * ((HI_FLOAT)au32Scales[j] / SAMPLE_IVE_QUANT_BASE) - 1) * SAMPLE_IVE_HALF));
        }
        pf32Ptr += SAMPLE_IVE_COORDI_NUM;
    }

    /* Copy the anchors to every pixel in the feature map */
    ps32Ptr = ps32Anchors;
    if (u32SpatialScale == 0) {
        printf("Divisor u32SpatialScale cannot be 0!\n");
        return HI_FAILURE;
    }
    u32PixelInterval = SAMPLE_IVE_QUANT_BASE / u32SpatialScale;

    for (p = 0; p < pu32ConvHeight[0]; p++) {
        for (q = 0; q < pu32ConvWidth[0]; q++) {
            pf32Ptr2 = pf32ScaleAnchors;
            for (z = 0; z < u32NumScaleAnchors * u32NumRatioAnchors; z++) {
                *(ps32Ptr++) = (HI_S32)(q * u32PixelInterval + *(pf32Ptr2++));
                *(ps32Ptr++) = (HI_S32)(p * u32PixelInterval + *(pf32Ptr2++));
                *(ps32Ptr++) = (HI_S32)(q * u32PixelInterval + *(pf32Ptr2++));
                *(ps32Ptr++) = (HI_S32)(p * u32PixelInterval + *(pf32Ptr2++));
            }
        }
    }

    /* do transpose, convert the blob from (M,C,H,W) to (M,H,W,C) */
    u32MapSize = pu32ConvHeight[1] * u32ConvStride / sizeof(HI_U32);
    u32AnchorsPerPixel = u32NumRatioAnchors * u32NumScaleAnchors;
    u32BgBlobSize = u32AnchorsPerPixel * u32MapSize;
    u32LineSize = u32ConvStride / sizeof(HI_U32);
    u32SrcProbBias = 0;
    u32SrcBboxBias = 0;

    for (c = 0; c < pu32ConvChannel[1]; c++) {
        for (h = 0; h < pu32ConvHeight[1]; h++) {
            for (w = 0; w < pu32ConvWidth[1]; w++) {
                u32SrcBboxIndex = u32SrcBboxBias + c * u32MapSize + h * u32LineSize + w;
                u32SrcBgProbIndex = u32SrcProbBias + (c / SAMPLE_IVE_COORDI_NUM) * u32MapSize + h * u32LineSize + w;
                u32SrcFgProbIndex = u32BgBlobSize + u32SrcBgProbIndex;

                u32DesBox = (u32AnchorsPerPixel) * (h * pu32ConvWidth[1] + w) + c / SAMPLE_IVE_COORDI_NUM;

                u32DesBboxDeltaIndex = SAMPLE_IVE_COORDI_NUM * u32DesBox + c % SAMPLE_IVE_COORDI_NUM;
                ps32BboxDelta[u32DesBboxDeltaIndex] = (HI_S32)pps32Src[1][u32SrcBboxIndex];

                u32DesScoreIndex = (SAMPLE_IVE_SCORE_NUM)*u32DesBox;
                pf32Scores[u32DesScoreIndex] =
                    (HI_FLOAT)((HI_S32)pps32Src[0][u32SrcBgProbIndex]) / SAMPLE_IVE_QUANT_BASE;
                pf32Scores[u32DesScoreIndex + 1] =
                    (HI_FLOAT)((HI_S32)pps32Src[0][u32SrcFgProbIndex]) / SAMPLE_IVE_QUANT_BASE;
            }
        }
    }

    /* do softmax */
    pf32Ptr = pf32Scores;
    for (i = 0; i < u32NumAnchors; i++) {
        s32Ret = IVE_SoftMax(pf32Ptr, SAMPLE_IVE_SCORE_NUM);
        pf32Ptr += SAMPLE_IVE_SCORE_NUM;
    }

    /* BBox Transform */
    /* use parameters from Conv3 to adjust the coordinates of anchors */
    ps32Ptr = ps32Anchors;
    ps32Ptr2 = ps32Proposals;
    ps32Ptr3 = ps32BboxDelta;
    for (i = 0; i < u32NumAnchors; i++) {
        ps32Ptr = ps32Anchors;
        ps32Ptr = ps32Ptr + SAMPLE_IVE_COORDI_NUM * i;
        ps32Ptr2 = ps32Proposals;
        ps32Ptr2 = ps32Ptr2 + SAMPLE_IVE_PROPOSAL_WIDTH * i;
        ps32Ptr3 = ps32BboxDelta;
        ps32Ptr3 = ps32Ptr3 + SAMPLE_IVE_COORDI_NUM * i;
        pf32Ptr = pf32Scores;
        pf32Ptr = pf32Ptr + i * (SAMPLE_IVE_SCORE_NUM);

        s32ProposalWidth = *(ps32Ptr + SAMPLE_IVE_X_MAX_OFFSET) - *(ps32Ptr) + 1;
        s32ProposalHeight = *(ps32Ptr + SAMPLE_IVE_Y_MAX_OFFSET) - *(ps32Ptr + SAMPLE_IVE_Y_MIN_OFFSET) + 1;
        s32ProposalCenterX = *(ps32Ptr) + (HI_S32)(s32ProposalWidth * SAMPLE_IVE_HALF);
        s32ProposalCenterY = *(ps32Ptr + 1) + (HI_S32)(s32ProposalHeight * SAMPLE_IVE_HALF);
        s32PredCenterX =
            (HI_S32)(((HI_FLOAT)(*(ps32Ptr3)) / SAMPLE_IVE_QUANT_BASE) * s32ProposalWidth + s32ProposalCenterX);
        s32PredCenterY =
            (HI_S32)(((HI_FLOAT)(*(ps32Ptr3 + 1)) / SAMPLE_IVE_QUANT_BASE) * s32ProposalHeight + s32ProposalCenterY);

        s32PredW = (HI_S32)(s32ProposalWidth * IVE_QuickExp((HI_S32)(*(ps32Ptr3 + SAMPLE_IVE_X_MAX_OFFSET))));
        s32PredH = (HI_S32)(s32ProposalHeight * IVE_QuickExp((HI_S32)(*(ps32Ptr3 + SAMPLE_IVE_Y_MAX_OFFSET))));
        *(ps32Ptr2) = (HI_S32)(s32PredCenterX - SAMPLE_IVE_HALF * s32PredW);
        *(ps32Ptr2 + SAMPLE_IVE_Y_MIN_OFFSET) = (HI_S32)(s32PredCenterY - SAMPLE_IVE_HALF * s32PredH);
        *(ps32Ptr2 + SAMPLE_IVE_X_MAX_OFFSET) = (HI_S32)(s32PredCenterX + SAMPLE_IVE_HALF * s32PredW);
        *(ps32Ptr2 + SAMPLE_IVE_Y_MAX_OFFSET) = (HI_S32)(s32PredCenterY + SAMPLE_IVE_HALF * s32PredH);
        *(ps32Ptr2 + SAMPLE_IVE_SCORE_OFFSET) = (HI_S32)(*(pf32Ptr + 1) * SAMPLE_IVE_QUANT_BASE);
        *(ps32Ptr2 + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET) = 0;
    }

    /* clip bbox */
    for (i = 0; i < u32NumAnchors; i++) {
        ps32Ptr = ps32Proposals;
        ps32Ptr = ps32Ptr + SAMPLE_IVE_PROPOSAL_WIDTH * i;
        *ps32Ptr = SAMPLE_IVE_MAX(SAMPLE_IVE_MIN(*ps32Ptr, (HI_S32)u32OriImWidth - 1), 0);
        *(ps32Ptr + SAMPLE_IVE_Y_MIN_OFFSET) =
            SAMPLE_IVE_MAX(SAMPLE_IVE_MIN(*(ps32Ptr + SAMPLE_IVE_Y_MIN_OFFSET), (HI_S32)u32OriImHeight - 1), 0);
        *(ps32Ptr + SAMPLE_IVE_X_MAX_OFFSET) =
            SAMPLE_IVE_MAX(SAMPLE_IVE_MIN(*(ps32Ptr + SAMPLE_IVE_X_MAX_OFFSET), (HI_S32)u32OriImWidth - 1), 0);
        *(ps32Ptr + SAMPLE_IVE_Y_MAX_OFFSET) =
            SAMPLE_IVE_MAX(SAMPLE_IVE_MIN(*(ps32Ptr + SAMPLE_IVE_Y_MAX_OFFSET), (HI_S32)u32OriImHeight - 1), 0);
    }

    /* remove the bboxes which are too small */
    for (i = 0; i < u32NumAnchors; i++) {
        ps32Ptr = ps32Proposals;
        ps32Ptr = ps32Ptr + SAMPLE_IVE_PROPOSAL_WIDTH * i;
        s32ProposalWidth = *(ps32Ptr + SAMPLE_IVE_X_MAX_OFFSET) - *(ps32Ptr) + 1;
        s32ProposalHeight = *(ps32Ptr + SAMPLE_IVE_Y_MAX_OFFSET) - *(ps32Ptr + SAMPLE_IVE_Y_MIN_OFFSET) + 1;
        if (s32ProposalWidth < (HI_S32)u32MinSize || s32ProposalHeight < (HI_S32)u32MinSize) {
            *(ps32Ptr + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET) = 1;
        }
    }

    /* remove low score bboxes */
    (void)IVE_FilterLowScoreBbox(ps32Proposals, u32NumAnchors, u32FilterThresh, &u32NumAfterFilter);
    if (u32NumAfterFilter >= 1) {
        (void)IVE_NonRecursiveArgQuickSort(ps32Proposals, 0, u32NumAfterFilter - 1, pstStack, u32NumBeforeNms);
    }
    u32NumAfterFilter = (u32NumAfterFilter < u32NumBeforeNms) ? u32NumAfterFilter : u32NumBeforeNms;

    /* do nms to remove highly overlapped bbox */
    (void)IVE_NonMaxSuppression(ps32Proposals, u32NumAfterFilter, u32NmsThresh, u32MaxRois); /* function NMS */

    /* write the final result to output */
    u32RoiCount = 0;
    for (i = 0; i < u32NumAfterFilter; i++) {
        ps32Ptr = ps32Proposals;
        ps32Ptr = ps32Ptr + SAMPLE_IVE_PROPOSAL_WIDTH * i;
        if (*(ps32Ptr + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET) == 0) {
            /* In this sample,the output Roi coordinates will be input in hardware,
            so the type coordinates are convert to HI_S20Q12 */
            ps32ProposalResult[SAMPLE_IVE_COORDI_NUM * u32RoiCount] = *ps32Ptr * SAMPLE_IVE_QUANT_BASE;
            ps32ProposalResult[SAMPLE_IVE_COORDI_NUM * u32RoiCount + SAMPLE_IVE_Y_MIN_OFFSET] =
                *(ps32Ptr + SAMPLE_IVE_Y_MIN_OFFSET) * SAMPLE_IVE_QUANT_BASE;
            ps32ProposalResult[SAMPLE_IVE_COORDI_NUM * u32RoiCount + SAMPLE_IVE_X_MAX_OFFSET] =
                *(ps32Ptr + SAMPLE_IVE_X_MAX_OFFSET) * SAMPLE_IVE_QUANT_BASE;
            ps32ProposalResult[SAMPLE_IVE_COORDI_NUM * u32RoiCount + SAMPLE_IVE_Y_MAX_OFFSET] =
                *(ps32Ptr + SAMPLE_IVE_Y_MAX_OFFSET) * SAMPLE_IVE_QUANT_BASE;
            u32RoiCount++;
        }
        if (u32RoiCount >= u32MaxRois) {
            break;
        }
    }

    *pu32NumRois = u32RoiCount;

    return s32Ret;
}

static HI_S32 IVE_Rfcn_GetResult(HI_S32 *ps32FcScore, HI_U32 u32FcScoreStride, HI_S32 *ps32FcBbox,
    HI_U32 u32FcBboxStride, HI_S32 *ps32Proposals, HI_U32 u32RoiCnt, HI_U32 *pu32ConfThresh, HI_U32 u32MaxRoi,
    HI_U32 u32ClassNum, HI_U32 u32OriImWidth, HI_U32 u32OriImHeight, HI_U32 u32NmsThresh, HI_U32 *pu32MemPool,
    HI_S32 *ps32DstScores, HI_S32 *ps32DstRoi, HI_S32 *ps32ClassRoiNum)
{
    HI_U32 u32Size = 0;
    HI_U32 u32ClsScoreChannels = 0;
    HI_U32 u32FcScoreWidth = 0;
    HI_FLOAT f32ProposalWidth = 0.0;
    HI_FLOAT f32ProposalHeight = 0.0;
    HI_FLOAT f32ProposalCenterX = 0.0;
    HI_FLOAT f32ProposalCenterY = 0.0;
    HI_FLOAT f32PredW = 0.0;
    HI_FLOAT f32PredH = 0.0;
    HI_FLOAT f32PredCenterX = 0.0;
    HI_FLOAT f32PredCenterY = 0.0;
    HI_FLOAT *pf32FcScoresMemPool = NULL;
    HI_S32 *ps32FcBboxMemPool = NULL;
    HI_S32 *ps32ProposalMemPool = NULL;
    HI_S32 *ps32ProposalTmp = NULL;
    HI_U32 u32FcBboxIndex = 0;
    HI_U32 u32ProposalMemPoolIndex = 0;
    HI_FLOAT *pf32Ptr = NULL;
    HI_S32 *ps32Ptr = NULL;
    HI_S32 *ps32DstScore = NULL;
    HI_S32 *ps32DstBbox = NULL;
    HI_U32 u32RoiOutCnt = 0;
    HI_U32 u32SrcIndex = 0;
    HI_U32 u32DstIndex = 0;
    HI_U32 i = 0;
    HI_U32 j = 0;
    HI_U32 u32OffSet = 0;
    SAMPLE_IVE_STACK_S *pstStack = NULL;
    HI_S32 s32Ret = HI_SUCCESS;

    /* Get or calculate parameters */
    u32ClsScoreChannels = u32ClassNum; /* channel num is equal to class size, cls_score class */
    u32FcScoreWidth = u32ClsScoreChannels;

    /* Get Start Pointer of MemPool */
    pf32FcScoresMemPool = (HI_FLOAT *)(pu32MemPool);
    pf32Ptr = pf32FcScoresMemPool;
    u32Size = u32MaxRoi * u32ClsScoreChannels;
    pf32Ptr += u32Size;

    ps32FcBboxMemPool = (HI_S32 *)pf32Ptr;
    ps32Ptr = (HI_S32 *)pf32Ptr;
    u32Size = u32MaxRoi * SAMPLE_IVE_COORDI_NUM;
    ps32Ptr += u32Size;

    ps32ProposalMemPool = (HI_S32 *)ps32Ptr;
    ps32Ptr = ps32ProposalMemPool;
    u32Size = u32MaxRoi * SAMPLE_IVE_PROPOSAL_WIDTH;
    ps32Ptr += u32Size;
    pstStack = (SAMPLE_IVE_STACK_S *)ps32Ptr;

    // prepare input data
    for (i = 0; i < u32RoiCnt; i++) {
        for (j = 0; j < u32ClsScoreChannels; j++) {
            u32DstIndex = u32FcScoreWidth * i + j;
            u32SrcIndex = u32FcScoreStride / sizeof(HI_U32) * i + j;
            pf32FcScoresMemPool[u32DstIndex] = (HI_FLOAT)(ps32FcScore[u32SrcIndex]) / SAMPLE_IVE_QUANT_BASE;
        }
    }

    for (i = 0; i < u32RoiCnt; i++) {
        for (j = 0; j < SAMPLE_IVE_COORDI_NUM; j++) {
            u32SrcIndex = u32FcBboxStride / sizeof(HI_U32) * i + SAMPLE_IVE_COORDI_NUM + j;
            u32DstIndex = SAMPLE_IVE_COORDI_NUM * i + j;
            ps32FcBboxMemPool[u32DstIndex] = ps32FcBbox[u32SrcIndex];
        }
    }
    /*
     * bbox transform
     * change the fc output to Proposal temp MemPool.
     * Each Line of the Proposal has 6 bits.
     * The Format of the Proposal is:
     * 0-3: The four coordinate of the bbox, x1,y1,x2, y2
     * 4: The Confidence Score of the bbox
     * 5: The suprressed flag
     */
    for (j = 0; j < u32ClsScoreChannels; j++) {
        for (i = 0; i < u32RoiCnt; i++) {
            f32ProposalWidth = ps32Proposals[SAMPLE_IVE_COORDI_NUM * i + SAMPLE_IVE_X_MAX_OFFSET] -
                ps32Proposals[SAMPLE_IVE_COORDI_NUM * i] + 1;
            f32ProposalHeight = ps32Proposals[SAMPLE_IVE_COORDI_NUM * i + SAMPLE_IVE_Y_MAX_OFFSET] -
                ps32Proposals[SAMPLE_IVE_COORDI_NUM * i + SAMPLE_IVE_Y_MIN_OFFSET] + 1;
            f32ProposalCenterX = ps32Proposals[SAMPLE_IVE_COORDI_NUM * i] + SAMPLE_IVE_HALF * f32ProposalWidth;
            f32ProposalCenterY = ps32Proposals[SAMPLE_IVE_COORDI_NUM * i + SAMPLE_IVE_Y_MIN_OFFSET] +
                SAMPLE_IVE_HALF * f32ProposalHeight;

            u32FcBboxIndex = SAMPLE_IVE_COORDI_NUM * i;
            f32PredCenterX = ((HI_FLOAT)ps32FcBboxMemPool[u32FcBboxIndex] / SAMPLE_IVE_QUANT_BASE) * f32ProposalWidth +
                f32ProposalCenterX;
            f32PredCenterY = ((HI_FLOAT)ps32FcBboxMemPool[u32FcBboxIndex + 1] / SAMPLE_IVE_QUANT_BASE) *
                f32ProposalHeight + f32ProposalCenterY;
            f32PredW = f32ProposalWidth * IVE_QuickExp(ps32FcBboxMemPool[u32FcBboxIndex + SAMPLE_IVE_X_MAX_OFFSET]);
            f32PredH = f32ProposalHeight * IVE_QuickExp(ps32FcBboxMemPool[u32FcBboxIndex + SAMPLE_IVE_Y_MAX_OFFSET]);

            u32ProposalMemPoolIndex = SAMPLE_IVE_PROPOSAL_WIDTH * i;
            ps32ProposalMemPool[u32ProposalMemPoolIndex] = (HI_S32)(f32PredCenterX - SAMPLE_IVE_HALF * f32PredW);
            ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MIN_OFFSET] =
                (HI_S32)(f32PredCenterY - SAMPLE_IVE_HALF * f32PredH);
            ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_X_MAX_OFFSET] =
                (HI_S32)(f32PredCenterX + SAMPLE_IVE_HALF * f32PredW);
            ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MAX_OFFSET] =
                (HI_S32)(f32PredCenterY + SAMPLE_IVE_HALF * f32PredH);
            ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_SCORE_OFFSET] =
                (HI_S32)(pf32FcScoresMemPool[u32ClsScoreChannels * i + j] * SAMPLE_IVE_QUANT_BASE);
            ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET ] = 0; /* suprressed flag */
        }

        /* clip bbox */
        for (i = 0; i < u32RoiCnt; i++) {
            u32ProposalMemPoolIndex = SAMPLE_IVE_PROPOSAL_WIDTH * i;
            ps32ProposalMemPool[u32ProposalMemPoolIndex] =
                ((ps32ProposalMemPool[u32ProposalMemPoolIndex]) > ((HI_S32)u32OriImWidth - 1) ?
                ((HI_S32)u32OriImWidth - 1) : (ps32ProposalMemPool[u32ProposalMemPoolIndex])) > 0 ?
                ((ps32ProposalMemPool[u32ProposalMemPoolIndex]) > ((HI_S32)u32OriImWidth) ?
                (HI_S32)(u32OriImWidth - 1) : (ps32ProposalMemPool[u32ProposalMemPoolIndex])) : 0;
            ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MIN_OFFSET] =
                ((ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MIN_OFFSET]) >
                ((HI_S32)u32OriImHeight - 1) ? ((HI_S32)u32OriImHeight - 1) :
                (ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MIN_OFFSET])) > 0 ?
                ((ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MIN_OFFSET]) > ((HI_S32)u32OriImHeight) ?
                (HI_S32)(u32OriImHeight - 1) : (ps32ProposalMemPool[u32ProposalMemPoolIndex +
                    SAMPLE_IVE_Y_MIN_OFFSET])) : 0;
            ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_X_MAX_OFFSET] =
                ((ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_X_MAX_OFFSET]) >
                ((HI_S32)u32OriImWidth - 1) ? ((HI_S32)u32OriImWidth - 1) :
                (ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_X_MAX_OFFSET])) > 0 ?
                ((ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_X_MAX_OFFSET]) > ((HI_S32)u32OriImWidth) ?
                (HI_S32)(u32OriImWidth - 1) : (ps32ProposalMemPool[u32ProposalMemPoolIndex +
                SAMPLE_IVE_X_MAX_OFFSET])) : 0;
            ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MAX_OFFSET] =
                ((ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MAX_OFFSET]) >
                ((HI_S32)u32OriImHeight - 1) ? ((HI_S32)u32OriImHeight - 1) :
                (ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MAX_OFFSET])) > 0 ?
                ((ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MAX_OFFSET]) > ((HI_S32)u32OriImHeight) ?
                (HI_S32)(u32OriImHeight - 1) :
                (ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MAX_OFFSET])) : 0;
        }

        ps32ProposalTmp = ps32ProposalMemPool;
        if (u32RoiCnt >= 1) {
            (hi_void)IVE_NonRecursiveArgQuickSort(ps32ProposalTmp, 0, u32RoiCnt - 1, pstStack, u32RoiCnt);
        }
        s32Ret = IVE_NonMaxSuppression(ps32ProposalTmp, u32RoiCnt, u32NmsThresh, u32RoiCnt);
        u32RoiOutCnt = 0;

        ps32DstScore = (HI_S32 *)ps32DstScores;
        ps32DstBbox = (HI_S32 *)ps32DstRoi;

        ps32DstScore += (HI_S32)u32OffSet;
        ps32DstBbox += (HI_S32)(SAMPLE_IVE_COORDI_NUM * u32OffSet);
        for (i = 0; i < u32RoiCnt; i++) {
            u32ProposalMemPoolIndex = SAMPLE_IVE_PROPOSAL_WIDTH * i;
            if ((ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_SUPPRESS_FLAG_OFFSET] == 0) &&
                (ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_SCORE_OFFSET] > (HI_S32)pu32ConfThresh[j])) {
                ps32DstScore[u32RoiOutCnt] = ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_SCORE_OFFSET];
                ps32DstBbox[u32RoiOutCnt * SAMPLE_IVE_COORDI_NUM] = ps32ProposalMemPool[u32ProposalMemPoolIndex];
                ps32DstBbox[u32RoiOutCnt * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_Y_MIN_OFFSET] =
                    ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MIN_OFFSET];
                ps32DstBbox[u32RoiOutCnt * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_X_MAX_OFFSET] =
                    ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_X_MAX_OFFSET];
                ps32DstBbox[u32RoiOutCnt * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_Y_MAX_OFFSET] =
                    ps32ProposalMemPool[u32ProposalMemPoolIndex + SAMPLE_IVE_Y_MAX_OFFSET];
                u32RoiOutCnt++;
            }
            if (u32RoiOutCnt >= u32RoiCnt) {
                break;
            }
        }
        ps32ClassRoiNum[j] = (HI_S32)u32RoiOutCnt;
        u32OffSet = u32OffSet + u32RoiOutCnt;
    }

    return s32Ret;
}

static HI_U32 SAMPLE_IVE_RpnTmpBufSize(HI_U32 u32NumRatioAnchors, HI_U32 u32NumScaleAnchors, HI_U32 u32ConvHeight,
    HI_U32 u32ConvWidth)
{
    HI_U32 u32AnchorsNum = u32NumRatioAnchors * u32NumScaleAnchors * u32ConvHeight * u32ConvWidth;
    HI_U32 u32AnchorsSize = sizeof(HI_U32) * SAMPLE_IVE_COORDI_NUM * u32AnchorsNum;
    HI_U32 u32BboxDeltaSize = u32AnchorsSize;
    HI_U32 u32ProposalSize = sizeof(HI_U32) * SAMPLE_IVE_PROPOSAL_WIDTH * u32AnchorsNum;
    HI_U32 u32RatioAnchorsSize = sizeof(HI_FLOAT) * u32NumRatioAnchors * SAMPLE_IVE_COORDI_NUM;
    HI_U32 u32ScaleAnchorsSize = sizeof(HI_FLOAT) * u32NumRatioAnchors * u32NumScaleAnchors * SAMPLE_IVE_COORDI_NUM;
    HI_U32 u32ScoreSize = sizeof(HI_FLOAT) * u32AnchorsNum * 2;
    HI_U32 u32StackSize = sizeof(SAMPLE_IVE_STACK_S) * u32AnchorsNum;
    HI_U32 u32TotalSize = u32AnchorsSize + u32BboxDeltaSize + u32ProposalSize + u32RatioAnchorsSize +
        u32ScaleAnchorsSize + u32ScoreSize + u32StackSize;
    return u32TotalSize;
}

static HI_U32 SAMPLE_IVE_Rfcn_GetResultTmpBuf(HI_U32 u32MaxRoiNum, HI_U32 u32ClassNum)
{
    HI_U32 u32ScoreSize = sizeof(HI_FLOAT) * u32MaxRoiNum * u32ClassNum;
    HI_U32 u32ProposalSize = sizeof(HI_U32) * u32MaxRoiNum * SAMPLE_IVE_PROPOSAL_WIDTH;
    HI_U32 u32BboxSize = sizeof(HI_U32) * u32MaxRoiNum * SAMPLE_IVE_COORDI_NUM;
    HI_U32 u32StackSize = sizeof(SAMPLE_IVE_STACK_S) * u32MaxRoiNum;
    HI_U32 u32TotalSize = u32ScoreSize + u32ProposalSize + u32BboxSize + u32StackSize;
    return u32TotalSize;
}

static HI_S32 SAMPLE_IVE_Rfcn_Rpn(SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSoftwareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;

    s32Ret = IVE_Rpn(pstSoftwareParam->aps32Conv, pstSoftwareParam->u32NumRatioAnchors,
        pstSoftwareParam->u32NumScaleAnchors, pstSoftwareParam->au32Scales, pstSoftwareParam->au32Ratios,
        pstSoftwareParam->u32OriImHeight, pstSoftwareParam->u32OriImWidth, pstSoftwareParam->au32ConvHeight,
        pstSoftwareParam->au32ConvWidth, pstSoftwareParam->au32ConvChannel, pstSoftwareParam->u32ConvStride,
        pstSoftwareParam->u32MaxRoiNum, pstSoftwareParam->u32MinSize, pstSoftwareParam->u32SpatialScale,
        pstSoftwareParam->u32NmsThresh, pstSoftwareParam->u32FilterThresh, pstSoftwareParam->u32NumBeforeNms,
        SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32, pstSoftwareParam->stRpnTmpBuf.u64VirAddr),
        SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stRpnBbox.u64VirAddr),
        &pstSoftwareParam->stRpnBbox.unShape.stWhc.u32Height);

    SAMPLE_COMM_SVP_FlushCache(pstSoftwareParam->stRpnBbox.u64PhyAddr,
        SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID, pstSoftwareParam->stRpnBbox.u64VirAddr),
        pstSoftwareParam->stRpnBbox.u32Num * pstSoftwareParam->stRpnBbox.unShape.stWhc.u32Chn *
        pstSoftwareParam->stRpnBbox.unShape.stWhc.u32Height * pstSoftwareParam->stRpnBbox.u32Stride);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR, "Error,IVE_Rpn failed!\n");

    return s32Ret;
}

static HI_S32 SAMPLE_IVE_Rfcn_GetResult(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSoftwareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U32 i = 0;
    HI_S32 *ps32Proposal = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stRpnBbox.u64VirAddr);

    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftwareParam->stRpnBbox.u64VirAddr == 0, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,pstSoftwareParam->stRpnBbox.u64VirAddr can't be 0!\n");
    for (i = 0; i < pstSoftwareParam->stRpnBbox.unShape.stWhc.u32Height; i++) {
        *(ps32Proposal + SAMPLE_IVE_COORDI_NUM * i) /= SAMPLE_IVE_QUANT_BASE;
        *(ps32Proposal + SAMPLE_IVE_COORDI_NUM * i + SAMPLE_IVE_Y_MIN_OFFSET) /= SAMPLE_IVE_QUANT_BASE;
        *(ps32Proposal + SAMPLE_IVE_COORDI_NUM * i + SAMPLE_IVE_X_MAX_OFFSET) /= SAMPLE_IVE_QUANT_BASE;
        *(ps32Proposal + SAMPLE_IVE_COORDI_NUM * i + SAMPLE_IVE_Y_MAX_OFFSET) /= SAMPLE_IVE_QUANT_BASE;
    }
    s32Ret =
        IVE_Rfcn_GetResult(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32,
            pstNnieParam->astSegData[SAMPLE_IVE_KCF_SEG_1].astDst[0].u64VirAddr),
            pstNnieParam->astSegData[SAMPLE_IVE_KCF_SEG_1].astDst[0].u32Stride,
            SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32,
            pstNnieParam->astSegData[SAMPLE_IVE_KCF_SEG_2].astDst[0].u64VirAddr),
            pstNnieParam->astSegData[SAMPLE_IVE_KCF_SEG_2].astDst[0].u32Stride,
            SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stRpnBbox.u64VirAddr),
            pstSoftwareParam->stRpnBbox.unShape.stWhc.u32Height, pstSoftwareParam->au32ConfThresh,
            pstSoftwareParam->u32MaxRoiNum, pstSoftwareParam->u32ClassNum, pstSoftwareParam->u32OriImWidth,
            pstSoftwareParam->u32OriImHeight, pstSoftwareParam->u32ValidNmsThresh,
            SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32, pstSoftwareParam->stGetResultTmpBuf.u64VirAddr),
            SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stDstScore.u64VirAddr),
            SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stDstRoi.u64VirAddr),
            SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstSoftwareParam->stClassRoiNum.u64VirAddr));
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,IVE_Rfcn_GetResult failed!\n");
    return s32Ret;
}

static HI_S32 SAMPLE_IVE_Rfcn_SoftwareDeinit(SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftWareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstSoftWareParam can't be NULL!\n");
    if ((pstSoftWareParam->stRpnTmpBuf.u64PhyAddr != 0) && (pstSoftWareParam->stRpnTmpBuf.u64VirAddr != 0)) {
        SAMPLE_SVP_MMZ_FREE(pstSoftWareParam->stRpnTmpBuf.u64PhyAddr, pstSoftWareParam->stRpnTmpBuf.u64VirAddr);
        pstSoftWareParam->stRpnTmpBuf.u64PhyAddr = 0;
        pstSoftWareParam->stRpnTmpBuf.u64VirAddr = 0;
    }
    return s32Ret;
}

static HI_S32 SAMPLE_IVE_RfcnDeinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
{
    HI_S32 s32Ret = HI_SUCCESS;
    /* hardware deinit */
    if (pstNnieParam != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
    }
    /* software deinit */
    if (pstSoftWareParam != NULL) {
        s32Ret = SAMPLE_IVE_Rfcn_SoftwareDeinit(pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_SVP_NNIE_Rfcn_SoftwareDeinit failed!\n");
    }
    /* model deinit */
    if (pstNnieModel != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_UnloadModel(pstNnieModel);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_UnloadModel failed!\n");
    }
    return s32Ret;
}

/* function : Rfcn software para init */
static HI_S32 SAMPLE_IVE_Rfcn_SoftwareInit(SAMPLE_SVP_NNIE_CFG_S *pstCfg, SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSoftWareParam)
{
    HI_U32 i = 0, j = 0;
    HI_U32 u32RpnTmpBufSize = 0;
    HI_U32 u32RpnBboxBufSize = 0;
    HI_U32 u32GetResultTmpBufSize = 0;
    HI_U32 u32DstRoiSize = 0;
    HI_U32 u32DstScoreSize = 0;
    HI_U32 u32ClassRoiNumSize = 0;
    HI_U32 u32ClassNum = 0;
    HI_U32 u32TotalSize = 0;
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U64 u64PhyAddr = 0;
    HI_U8 *pu8VirAddr = NULL;

    /* init Rpn para */
    pstSoftWareParam->u32MaxRoiNum = pstCfg->u32MaxRoiNum;
    pstSoftWareParam->u32ClassNum = SAMPLE_IVE_KCF_CLASS_NUM;
    pstSoftWareParam->u32NumRatioAnchors = SAMPLE_IVE_KCF_RATIO_ANCHOR_NUM;
    pstSoftWareParam->u32NumScaleAnchors = SAMPLE_IVE_KCF_RATIO_ANCHOR_NUM;
    pstSoftWareParam->au32Scales[SAMPLE_IVE_KCF_IDX_0] = SAMPLE_IVE_KCF_SCALE_0;
    pstSoftWareParam->au32Scales[SAMPLE_IVE_KCF_IDX_1] = SAMPLE_IVE_KCF_SCALE_1;
    pstSoftWareParam->au32Scales[SAMPLE_IVE_KCF_IDX_2] = SAMPLE_IVE_KCF_SCALE_2;
    pstSoftWareParam->au32Ratios[SAMPLE_IVE_KCF_IDX_0] = SAMPLE_IVE_KCF_RATIO_0;
    pstSoftWareParam->au32Ratios[SAMPLE_IVE_KCF_IDX_1] = SAMPLE_IVE_KCF_RATIO_1;
    pstSoftWareParam->au32Ratios[SAMPLE_IVE_KCF_IDX_2] = SAMPLE_IVE_KCF_RATIO_2;
    pstSoftWareParam->u32OriImHeight = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Height;
    pstSoftWareParam->u32OriImWidth = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Width;
    pstSoftWareParam->u32MinSize = SAMPLE_IVE_KCF_MIN_SIZE;
    pstSoftWareParam->u32FilterThresh = SAMPLE_IVE_KCF_FILTER_THR;
    pstSoftWareParam->u32SpatialScale = (HI_U32)SAMPLE_IVE_KCF_SPATIAL_SCALE;
    pstSoftWareParam->u32NmsThresh = (HI_U32)SAMPLE_IVE_KCF_NMS_THR;
    pstSoftWareParam->u32NumBeforeNms = SAMPLE_IVE_KCF_NUM_BEFORE_NMS;
    for (i = 0; i < pstSoftWareParam->u32ClassNum; i++) {
        pstSoftWareParam->au32ConfThresh[i] = 1;
        pstSoftWareParam->af32ScoreThr[i] = SAMPLE_IVE_KCF_SCORE_THR;
    }
    pstSoftWareParam->u32ValidNmsThresh = (HI_U32)SAMPLE_IVE_KCF_VALID_NMS_THR;

    /* set rpn input data info, the input info is set according to RPN data layers' name */
    for (i = 0; i < SAMPLE_IVE_KCF_CONV_OUT_NUM; i++) {
        for (j = 0; j < pstNnieParam->pstModel->astSeg[0].u16DstNum; j++) {
            if (strncmp(pstNnieParam->pstModel->astSeg[0].astDstNode[j].szName,
                pstSoftWareParam->apcRpnDataLayerName[i], SVP_NNIE_NODE_NAME_LEN) == 0) {
                pstSoftWareParam->aps32Conv[i] =
                    SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstNnieParam->astSegData[0].astDst[j].u64VirAddr);
                pstSoftWareParam->au32ConvHeight[i] =
                    pstNnieParam->pstModel->astSeg[0].astDstNode[j].unShape.stWhc.u32Height;
                pstSoftWareParam->au32ConvWidth[i] =
                    pstNnieParam->pstModel->astSeg[0].astDstNode[j].unShape.stWhc.u32Width;
                pstSoftWareParam->au32ConvChannel[i] =
                    pstNnieParam->pstModel->astSeg[0].astDstNode[j].unShape.stWhc.u32Chn;
                break;
            }
        }
        SAMPLE_SVP_CHECK_EXPR_RET((j == pstNnieParam->pstModel->astSeg[0].u16DstNum), HI_FAILURE,
            SAMPLE_SVP_ERR_LEVEL_ERROR, "Error,failed to find report node %s!\n",
            pstSoftWareParam->apcRpnDataLayerName[i]);
        if (i == 0) {
            pstSoftWareParam->u32ConvStride = pstNnieParam->astSegData[0].astDst[j].u32Stride;
        }
    }

    pstSoftWareParam->stRpnBbox.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stRpnBbox.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stRpnBbox.unShape.stWhc.u32Height = pstCfg->u32MaxRoiNum;
    pstSoftWareParam->stRpnBbox.unShape.stWhc.u32Width = SAMPLE_SVP_COORDI_NUM;
    pstSoftWareParam->stRpnBbox.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(SAMPLE_SVP_COORDI_NUM * sizeof(HI_U32));
    pstSoftWareParam->stRpnBbox.u32Num = 1;

    /* malloc software mem */
    u32RpnTmpBufSize = SAMPLE_IVE_RpnTmpBufSize(pstSoftWareParam->u32NumRatioAnchors,
        pstSoftWareParam->u32NumScaleAnchors, pstSoftWareParam->au32ConvHeight[0], pstSoftWareParam->au32ConvWidth[0]);
    u32RpnTmpBufSize = SAMPLE_SVP_NNIE_ALIGN16(u32RpnTmpBufSize);
    u32RpnBboxBufSize = pstSoftWareParam->stRpnBbox.u32Num * pstSoftWareParam->stRpnBbox.unShape.stWhc.u32Height *
        pstSoftWareParam->stRpnBbox.u32Stride;
    u32GetResultTmpBufSize = SAMPLE_IVE_Rfcn_GetResultTmpBuf(pstCfg->u32MaxRoiNum, pstSoftWareParam->u32ClassNum);
    u32GetResultTmpBufSize = SAMPLE_SVP_NNIE_ALIGN16(u32GetResultTmpBufSize);
    u32ClassNum = pstSoftWareParam->u32ClassNum;
    u32DstRoiSize =
        SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstCfg->u32MaxRoiNum * sizeof(HI_U32) * SAMPLE_IVE_COORDI_NUM);
    u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstCfg->u32MaxRoiNum * sizeof(HI_U32));
    u32ClassRoiNumSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    u32TotalSize = u32RpnTmpBufSize + u32RpnBboxBufSize + u32GetResultTmpBufSize + u32DstRoiSize + u32DstScoreSize +
        u32ClassRoiNumSize;

    s32Ret = SAMPLE_COMM_SVP_MallocCached("SAMPLE_RFCN_INIT", NULL, (HI_U64 *)&u64PhyAddr, (void **)&pu8VirAddr,
        u32TotalSize);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,Malloc memory failed!\n");
    (HI_VOID)memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);
    SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void *)pu8VirAddr, u32TotalSize);

    pstSoftWareParam->stRpnTmpBuf.u64PhyAddr = u64PhyAddr;
    pstSoftWareParam->stRpnTmpBuf.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr);
    pstSoftWareParam->stRpnTmpBuf.u32Size = u32RpnTmpBufSize;

    pstSoftWareParam->stRpnBbox.u64PhyAddr = u64PhyAddr + u32RpnTmpBufSize;
    pstSoftWareParam->stRpnBbox.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr) + u32RpnTmpBufSize;

    pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr + u32RpnTmpBufSize + u32RpnBboxBufSize;
    pstSoftWareParam->stGetResultTmpBuf.u64VirAddr =
        (HI_U64)((HI_UINTPTR_T)pu8VirAddr + u32RpnTmpBufSize + u32RpnBboxBufSize);
    pstSoftWareParam->stGetResultTmpBuf.u32Size = u32GetResultTmpBufSize;

    pstSoftWareParam->stDstRoi.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstRoi.u64PhyAddr = u64PhyAddr + u32RpnTmpBufSize + u32RpnBboxBufSize + u32GetResultTmpBufSize;
    pstSoftWareParam->stDstRoi.u64VirAddr =
        (HI_U64)((HI_UINTPTR_T)pu8VirAddr + u32RpnTmpBufSize + u32RpnBboxBufSize + u32GetResultTmpBufSize);
    pstSoftWareParam->stDstRoi.u32Stride =
        SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum * sizeof(HI_U32) * SAMPLE_IVE_COORDI_NUM);
    pstSoftWareParam->stDstRoi.u32Num = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Width =
        u32ClassNum * pstSoftWareParam->u32MaxRoiNum * SAMPLE_IVE_COORDI_NUM;

    pstSoftWareParam->stDstScore.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstScore.u64PhyAddr =
        u64PhyAddr + u32RpnTmpBufSize + u32RpnBboxBufSize + u32GetResultTmpBufSize + u32DstRoiSize;
    pstSoftWareParam->stDstScore.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr + u32RpnTmpBufSize + u32RpnBboxBufSize +
        u32GetResultTmpBufSize + u32DstRoiSize);
    pstSoftWareParam->stDstScore.u32Stride =
        SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum * sizeof(HI_U32));
    pstSoftWareParam->stDstScore.u32Num = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Width = u32ClassNum * pstSoftWareParam->u32MaxRoiNum;

    pstSoftWareParam->stClassRoiNum.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stClassRoiNum.u64PhyAddr =
        u64PhyAddr + u32RpnTmpBufSize + u32RpnBboxBufSize + u32GetResultTmpBufSize + u32DstRoiSize + u32DstScoreSize;
    pstSoftWareParam->stClassRoiNum.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr + u32RpnTmpBufSize +
        u32RpnBboxBufSize + u32GetResultTmpBufSize + u32DstRoiSize + u32DstScoreSize);
    pstSoftWareParam->stClassRoiNum.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    pstSoftWareParam->stClassRoiNum.u32Num = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Width = u32ClassNum;
    return s32Ret;
}


static HI_S32 SAMPLE_IVE_Rfcn_ParamInit(SAMPLE_SVP_NNIE_CFG_S *pstCfg, SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    /* init hardware para */
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstCfg, pstNnieParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_COMM_SVP_NNIE_ParamInit failed!\n", s32Ret);

    /* init software para */
    s32Ret = SAMPLE_IVE_Rfcn_SoftwareInit(pstCfg, pstNnieParam, pstSoftWareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_SVP_NNIE_Rfcn_SoftwareInit failed!\n", s32Ret);

    return s32Ret;
INIT_FAIL_0:
    s32Ret = SAMPLE_IVE_RfcnDeinit(pstNnieParam, pstSoftWareParam, NULL);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_SVP_NNIE_Rfcn_Deinit failed!\n", s32Ret);
    return HI_FAILURE;
}



/* function : Yolov2 software deinit */
static HI_S32 SAMPLE_SVP_NNIE_Yolov2_SoftwareDeinit(SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftWareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstSoftWareParam can't be NULL!\n");
    if ((pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr != 0) &&
        (pstSoftWareParam->stGetResultTmpBuf.u64VirAddr != 0)) {
        SAMPLE_SVP_MMZ_FREE(pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr,
            pstSoftWareParam->stGetResultTmpBuf.u64VirAddr);
        pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = 0;
        pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = 0;
        pstSoftWareParam->stDstRoi.u64PhyAddr = 0;
        pstSoftWareParam->stDstRoi.u64VirAddr = 0;
        pstSoftWareParam->stDstScore.u64PhyAddr = 0;
        pstSoftWareParam->stDstScore.u64VirAddr = 0;
        pstSoftWareParam->stClassRoiNum.u64PhyAddr = 0;
        pstSoftWareParam->stClassRoiNum.u64VirAddr = 0;
    }
    return s32Ret;
}

/* function : Yolov2 Deinit */
static HI_S32 SAMPLE_SVP_NNIE_Yolov2_Deinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
{
    HI_S32 s32Ret = HI_SUCCESS;
    /* hardware deinit */
    if (pstNnieParam != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
    }
    /* software deinit */
    if (pstSoftWareParam != NULL) {
        s32Ret = SAMPLE_SVP_NNIE_Yolov2_SoftwareDeinit(pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_SVP_NNIE_Yolov2_SoftwareDeinit failed!\n");
    }
    /* model deinit */
    if (pstNnieModel != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_UnloadModel(pstNnieModel);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_UnloadModel failed!\n");
    }
    return s32Ret;
}

/* function : Yolov2 software para init */
static HI_S32 SAMPLE_SVP_NNIE_Yolov2_SoftwareInit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U32 u32ClassNum = 0;
    HI_U32 u32BboxNum = 0;
    HI_U32 u32TotalSize = 0;
    HI_U32 u32DstRoiSize = 0;
    HI_U32 u32DstScoreSize = 0;
    HI_U32 u32ClassRoiNumSize = 0;
    HI_U32 u32TmpBufTotalSize = 0;
    HI_U64 u64PhyAddr = 0;
    HI_U8 *pu8VirAddr = NULL;

    /* The values of the following parameters are related to algorithm principles.
        For details, see related algorithms. */
    pstSoftWareParam->u32OriImHeight = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Height;
    pstSoftWareParam->u32OriImWidth = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Width;
    pstSoftWareParam->u32BboxNumEachGrid = 5;
    pstSoftWareParam->u32ClassNum = 1;
    pstSoftWareParam->u32GridNumHeight = 12;//13;
    pstSoftWareParam->u32GridNumWidth = 20;//13;
    pstSoftWareParam->u32NmsThresh = (HI_U32)(0.3f * SAMPLE_SVP_NNIE_QUANT_BASE);//消除冗余框阈值：0.3
    pstSoftWareParam->u32ConfThresh = (HI_U32)(0.25f * SAMPLE_SVP_NNIE_QUANT_BASE);
    pstSoftWareParam->u32MaxRoiNum = 10;
    // pstSoftWareParam->af32Bias[0] = 1.08;
    // pstSoftWareParam->af32Bias[1] = 1.19;
    // pstSoftWareParam->af32Bias[2] = 3.42;
    // pstSoftWareParam->af32Bias[3] = 4.41;
    // pstSoftWareParam->af32Bias[4] = 6.63;
    // pstSoftWareParam->af32Bias[5] = 11.38;
    // pstSoftWareParam->af32Bias[6] = 9.42;
    // pstSoftWareParam->af32Bias[7] = 5.11;
    // pstSoftWareParam->af32Bias[8] = 16.62;
    // pstSoftWareParam->af32Bias[9] = 10.52;
    pstSoftWareParam->af32Bias[0] = 0.52; // 0.52: af32Bias[0] value
    pstSoftWareParam->af32Bias[1] = 0.61; // 0.61: af32Bias[1] value
    pstSoftWareParam->af32Bias[2] = 1.05; // 1.05: af32Bias[ARRAY_SUBSCRIPT_2] value
    pstSoftWareParam->af32Bias[3] = 1.12; // 1.12: af32Bias[ARRAY_SUBSCRIPT_3] value
    pstSoftWareParam->af32Bias[4] = 1.85; // 1.85: af32Bias[ARRAY_SUBSCRIPT_4] value
    pstSoftWareParam->af32Bias[5] = 2.05; // 2.05: af32Bias[ARRAY_SUBSCRIPT_5] value
    pstSoftWareParam->af32Bias[6] = 4.63; // 4.63: af32Bias[ARRAY_SUBSCRIPT_6] value
    pstSoftWareParam->af32Bias[7] = 4.49; // 4.49: af32Bias[ARRAY_SUBSCRIPT_7] value
    pstSoftWareParam->af32Bias[8] = 7.15; // 7.15: af32Bias[ARRAY_SUBSCRIPT_8] value
    pstSoftWareParam->af32Bias[9] = 7.56; // 7.56: af32Bias[ARRAY_SUBSCRIPT_9] value

    //
    HI_U32 i = 0, j = 0;
    for (i = 0; i < pstSoftWareParam->u32ClassNum; i++) {
        pstSoftWareParam->af32ScoreThr[i] = SAMPLE_IVE_KCF_SCORE_THR;
    }

    /* Malloc assist buffer memory */
    u32ClassNum = pstSoftWareParam->u32ClassNum + 1;
    u32BboxNum =
        pstSoftWareParam->u32BboxNumEachGrid * pstSoftWareParam->u32GridNumHeight * pstSoftWareParam->u32GridNumWidth;
    u32TmpBufTotalSize = SAMPLE_SVP_NNIE_Yolov2_GetResultTmpBuf(pstSoftWareParam);
    SAMPLE_SVP_CHECK_EXPR_RET(u32TmpBufTotalSize == 0, HI_ERR_SVP_NNIE_ILLEGAL_PARAM, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, SAMPLE_SVP_NNIE_Yolov2_GetResultTmpBuf failed!\n");
    u32DstRoiSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32));
    u32ClassRoiNumSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    u32TotalSize = u32TotalSize + u32DstRoiSize + u32DstScoreSize + u32ClassRoiNumSize + u32TmpBufTotalSize;
    s32Ret = SAMPLE_COMM_SVP_MallocCached("SAMPLE_YOLOV2_INIT", NULL, (HI_U64 *)&u64PhyAddr, (void **)&pu8VirAddr,
        u32TotalSize);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,Malloc memory failed!\n");
    (HI_VOID)memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);
    SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void *)pu8VirAddr, u32TotalSize);

    /* set each tmp buffer addr */
    pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr;
    pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr);

    /* set result blob */
    pstSoftWareParam->stDstRoi.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstRoi.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
    pstSoftWareParam->stDstRoi.u64VirAddr = (HI_U64)((HI_UINTPTR_T)pu8VirAddr + u32TmpBufTotalSize);
    pstSoftWareParam->stDstRoi.u32Stride =
        SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    pstSoftWareParam->stDstRoi.u32Num = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Width = u32ClassNum * u32BboxNum * SAMPLE_SVP_NNIE_COORDI_NUM;

    pstSoftWareParam->stDstScore.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstScore.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize;
    pstSoftWareParam->stDstScore.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr) + u32TmpBufTotalSize + u32DstRoiSize;
    pstSoftWareParam->stDstScore.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * u32BboxNum * sizeof(HI_U32));
    pstSoftWareParam->stDstScore.u32Num = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Width = u32ClassNum * u32BboxNum;

    pstSoftWareParam->stClassRoiNum.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stClassRoiNum.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize;
    pstSoftWareParam->stClassRoiNum.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr) + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize;
    pstSoftWareParam->stClassRoiNum.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    pstSoftWareParam->stClassRoiNum.u32Num = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Width = u32ClassNum;

    return s32Ret;
}

/* function : Yolov1 init */
static HI_S32 SAMPLE_SVP_NNIE_Yolov2_ParamInit(SAMPLE_SVP_NNIE_CFG_S *pstCfg, SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    /* init hardware para */
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstCfg, pstNnieParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_COMM_SVP_NNIE_ParamInit failed!\n", s32Ret);
    
    SAMPLE_PRT("model.base={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u, virAddr=%lld }\n", // model.base={ enType=2, u32Num=1, u32Chn=3, u32Width=640, u32Height=384, u32Stride=640 }
        s_stYolov2NnieParam.astSegData[0].astSrc[0].enType,
        s_stYolov2NnieParam.astSegData[0].astSrc[0].u32Num,
        s_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
        s_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
        s_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
        s_stYolov2NnieParam.astSegData[0].astSrc[0].u32Stride,
        s_stYolov2NnieParam.astSegData[0].astSrc[0].u64VirAddr);

    /* init software para */
    s32Ret = SAMPLE_SVP_NNIE_Yolov2_SoftwareInit(pstNnieParam, pstSoftWareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_SVP_NNIE_Yolov2_SoftwareInit failed!\n", s32Ret);

    return s32Ret;
INIT_FAIL_0:
    s32Ret = SAMPLE_SVP_NNIE_Yolov2_Deinit(pstNnieParam, pstSoftWareParam, NULL);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_SVP_NNIE_Yolov2_Deinit failed!\n", s32Ret);
    return HI_FAILURE;
}

static void SAMPLE_SVP_NNIE_Yolov2_Stop(void)
{
    SAMPLE_SVP_NNIE_Yolov2_Deinit(&s_stYolov2NnieParam, &s_stYolov2SoftwareParam, &s_stYolov2Model);
    (HI_VOID)memset_s(&s_stYolov2NnieParam, sizeof(SAMPLE_SVP_NNIE_PARAM_S), 0, sizeof(SAMPLE_SVP_NNIE_PARAM_S));
    (HI_VOID)memset_s(&s_stYolov2SoftwareParam, sizeof(SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S), 0,
        sizeof(SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S));
    (HI_VOID)memset_s(&s_stYolov2Model, sizeof(SAMPLE_SVP_NNIE_MODEL_S), 0, sizeof(SAMPLE_SVP_NNIE_MODEL_S));
    SAMPLE_COMM_SVP_CheckSysExit();
    printf("\033[0;31mprogram termination abnormally!\033[0;39m\n");
}

/* function : Yolov2 sample signal handle */
void SAMPLE_SVP_NNIE_Yolov2_HandleSig(void)
{
    g_stop_signal = HI_TRUE;
}





/* function : Yolov3 software deinit */
static HI_S32 SAMPLE_SVP_NNIE_Yolov3_SoftwareDeinit(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    SAMPLE_SVP_CHECK_EXPR_RET(pstSoftWareParam == NULL, HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstSoftWareParam can't be NULL!\n");
    if ((pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr != 0) &&
        (pstSoftWareParam->stGetResultTmpBuf.u64VirAddr != 0)) {
        SAMPLE_SVP_MMZ_FREE(pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr,
            pstSoftWareParam->stGetResultTmpBuf.u64VirAddr);
        pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = 0;
        pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = 0;
        pstSoftWareParam->stDstRoi.u64PhyAddr = 0;
        pstSoftWareParam->stDstRoi.u64VirAddr = 0;
        pstSoftWareParam->stDstScore.u64PhyAddr = 0;
        pstSoftWareParam->stDstScore.u64VirAddr = 0;
        pstSoftWareParam->stClassRoiNum.u64PhyAddr = 0;
        pstSoftWareParam->stClassRoiNum.u64VirAddr = 0;
    }
    return s32Ret;
}

/* function : Yolov3 Deinit */
static HI_S32 SAMPLE_SVP_NNIE_Yolov3_Deinit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftWareParam, SAMPLE_SVP_NNIE_MODEL_S *pstNnieModel)
{
    HI_S32 s32Ret = HI_SUCCESS;
    /* hardware deinit */
    if (pstNnieParam != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_ParamDeinit(pstNnieParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_ParamDeinit failed!\n");
    }
    /* software deinit */
    if (pstSoftWareParam != NULL) {
        s32Ret = SAMPLE_SVP_NNIE_Yolov3_SoftwareDeinit(pstSoftWareParam);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_SVP_NNIE_Yolov3_SoftwareDeinit failed!\n");
    }
    /* model deinit */
    if (pstNnieModel != NULL) {
        s32Ret = SAMPLE_COMM_SVP_NNIE_UnloadModel(pstNnieModel);
        SAMPLE_SVP_CHECK_EXPR_TRACE(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
            "Error,SAMPLE_COMM_SVP_NNIE_UnloadModel failed!\n");
    }
    return s32Ret;
}

/* function : Yolov3 software para init */
static HI_S32 SAMPLE_SVP_NNIE_Yolov3_SoftwareInit(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U32 u32ClassNum = 0;
    HI_U32 u32TotalSize = 0;
    HI_U32 u32DstRoiSize = 0;
    HI_U32 u32DstScoreSize = 0;
    HI_U32 u32ClassRoiNumSize = 0;
    HI_U32 u32TmpBufTotalSize = 0;
    HI_U64 u64PhyAddr = 0;
    HI_U8 *pu8VirAddr = NULL;

    /* The values of the following parameters are related to algorithm principles.
        For details, see related algorithms. */
    pstSoftWareParam->u32OriImHeight = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Height;
    pstSoftWareParam->u32OriImWidth = pstNnieParam->astSegData[0].astSrc[0].unShape.stWhc.u32Width;
    pstSoftWareParam->u32BboxNumEachGrid = 3;
    pstSoftWareParam->u32ClassNum = 2;
    pstSoftWareParam->au32GridNumHeight[0] = 13;
    pstSoftWareParam->au32GridNumHeight[1] = 26;
    pstSoftWareParam->au32GridNumHeight[2] = 52;
    pstSoftWareParam->au32GridNumWidth[0] = 13;
    pstSoftWareParam->au32GridNumWidth[1] = 26;
    pstSoftWareParam->au32GridNumWidth[2] = 52;
    pstSoftWareParam->u32NmsThresh = (HI_U32)(0.3f * SAMPLE_SVP_NNIE_QUANT_BASE);
    pstSoftWareParam->u32ConfThresh = (HI_U32)(0.5f * SAMPLE_SVP_NNIE_QUANT_BASE);
    pstSoftWareParam->u32MaxRoiNum = 10;
    pstSoftWareParam->af32Bias[0][0] = 116;
    pstSoftWareParam->af32Bias[0][1] = 90;
    pstSoftWareParam->af32Bias[0][2] = 156;
    pstSoftWareParam->af32Bias[0][3] = 198;
    pstSoftWareParam->af32Bias[0][4] = 373;
    pstSoftWareParam->af32Bias[0][5] = 326;
    pstSoftWareParam->af32Bias[1][0] = 30;
    pstSoftWareParam->af32Bias[1][1] = 61;
    pstSoftWareParam->af32Bias[1][2] = 62;
    pstSoftWareParam->af32Bias[1][3] = 45;
    pstSoftWareParam->af32Bias[1][4] = 59;
    pstSoftWareParam->af32Bias[1][5] = 119;
    pstSoftWareParam->af32Bias[2][0] = 10;
    pstSoftWareParam->af32Bias[2][1] = 13;
    pstSoftWareParam->af32Bias[2][2] = 16;
    pstSoftWareParam->af32Bias[2][3] = 30;
    pstSoftWareParam->af32Bias[2][4] = 33;
    pstSoftWareParam->af32Bias[2][5] = 23;


    //
    HI_U32 i = 0, j = 0;
    for (i = 0; i < pstSoftWareParam->u32ClassNum; i++) {
        pstSoftWareParam->af32ScoreThr[i] = SAMPLE_IVE_KCF_SCORE_THR;
    }

    /* Malloc assist buffer memory */
    u32ClassNum = pstSoftWareParam->u32ClassNum + 1;

    SAMPLE_SVP_CHECK_EXPR_RET(SAMPLE_SVP_NNIE_YOLOV3_REPORT_BLOB_NUM != pstNnieParam->pstModel->astSeg[0].u16DstNum,
        HI_FAILURE, SAMPLE_SVP_ERR_LEVEL_ERROR, "Error,pstNnieParam->pstModel->astSeg[0].u16DstNum(%d) should be %d!\n",
        pstNnieParam->pstModel->astSeg[0].u16DstNum, SAMPLE_SVP_NNIE_YOLOV3_REPORT_BLOB_NUM);
    u32TmpBufTotalSize = SAMPLE_SVP_NNIE_Yolov3_GetResultTmpBuf(pstNnieParam, pstSoftWareParam);
    SAMPLE_SVP_CHECK_EXPR_RET(u32TmpBufTotalSize == 0, HI_ERR_SVP_NNIE_ILLEGAL_PARAM, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, SAMPLE_SVP_NNIE_Yolov3_GetResultTmpBuf failed!\n");
    u32DstRoiSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum * sizeof(HI_U32) *
        SAMPLE_SVP_NNIE_COORDI_NUM);
    u32DstScoreSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum * sizeof(HI_U32));
    u32ClassRoiNumSize = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    u32TotalSize = u32TotalSize + u32DstRoiSize + u32DstScoreSize + u32ClassRoiNumSize + u32TmpBufTotalSize;
    s32Ret = SAMPLE_COMM_SVP_MallocCached("SAMPLE_YOLOV3_INIT", NULL, (HI_U64 *)&u64PhyAddr, (void **)&pu8VirAddr,
        u32TotalSize);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,Malloc memory failed!\n");
    (HI_VOID)memset_s(pu8VirAddr, u32TotalSize, 0, u32TotalSize);
    SAMPLE_COMM_SVP_FlushCache(u64PhyAddr, (void *)pu8VirAddr, u32TotalSize);

    /* set each tmp buffer addr */
    pstSoftWareParam->stGetResultTmpBuf.u64PhyAddr = u64PhyAddr;
    pstSoftWareParam->stGetResultTmpBuf.u64VirAddr = SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr);

    /* set result blob */
    pstSoftWareParam->stDstRoi.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstRoi.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize;
    pstSoftWareParam->stDstRoi.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr + u32TmpBufTotalSize);
    pstSoftWareParam->stDstRoi.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum *sizeof(HI_U32) * SAMPLE_SVP_NNIE_COORDI_NUM);
    pstSoftWareParam->stDstRoi.u32Num = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstRoi.unShape.stWhc.u32Width =
        u32ClassNum * pstSoftWareParam->u32MaxRoiNum * SAMPLE_SVP_NNIE_COORDI_NUM;

    pstSoftWareParam->stDstScore.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stDstScore.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize;
    pstSoftWareParam->stDstScore.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize);
    pstSoftWareParam->stDstScore.u32Stride =
        SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * pstSoftWareParam->u32MaxRoiNum * sizeof(HI_U32));
    pstSoftWareParam->stDstScore.u32Num = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stDstScore.unShape.stWhc.u32Width = u32ClassNum * pstSoftWareParam->u32MaxRoiNum;

    pstSoftWareParam->stClassRoiNum.enType = SVP_BLOB_TYPE_S32;
    pstSoftWareParam->stClassRoiNum.u64PhyAddr = u64PhyAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize;
    pstSoftWareParam->stClassRoiNum.u64VirAddr =
        SAMPLE_SVP_NNIE_CONVERT_PTR_TO_ADDR(HI_U64, pu8VirAddr + u32TmpBufTotalSize + u32DstRoiSize + u32DstScoreSize);
    pstSoftWareParam->stClassRoiNum.u32Stride = SAMPLE_SVP_NNIE_ALIGN16(u32ClassNum * sizeof(HI_U32));
    pstSoftWareParam->stClassRoiNum.u32Num = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Chn = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Height = 1;
    pstSoftWareParam->stClassRoiNum.unShape.stWhc.u32Width = u32ClassNum;

    return s32Ret;
}

/* function : Yolov3 init */
static HI_S32 SAMPLE_SVP_NNIE_Yolov3_ParamInit(SAMPLE_SVP_NNIE_CFG_S *pstCfg, SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSoftWareParam)
{
    HI_S32 s32Ret = HI_SUCCESS;
    /* init hardware para */
    s32Ret = SAMPLE_COMM_SVP_NNIE_ParamInit(pstCfg, pstNnieParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_COMM_SVP_NNIE_ParamInit failed!\n", s32Ret);

    /* init software para */
    s32Ret = SAMPLE_SVP_NNIE_Yolov3_SoftwareInit(pstNnieParam, pstSoftWareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, INIT_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_SVP_NNIE_Yolov3_SoftwareInit failed!\n", s32Ret);

    return s32Ret;
INIT_FAIL_0:
    s32Ret = SAMPLE_SVP_NNIE_Yolov3_Deinit(pstNnieParam, pstSoftWareParam, NULL);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_SVP_NNIE_Yolov3_Deinit failed!\n", s32Ret);
    return HI_FAILURE;
}

static hi_void SAMPLE_SVP_NNIE_Yolov3_Stop(hi_void)
{
    SAMPLE_SVP_NNIE_Yolov3_Deinit(&s_stYolov3NnieParam, &s_stYolov3SoftwareParam, &s_stYolov3Model);
    (HI_VOID)memset_s(&s_stYolov3NnieParam, sizeof(SAMPLE_SVP_NNIE_PARAM_S), 0, sizeof(SAMPLE_SVP_NNIE_PARAM_S));
    (HI_VOID)memset_s(&s_stYolov3SoftwareParam, sizeof(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S), 0,
        sizeof(SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S));
    (HI_VOID)memset_s(&s_stYolov3Model, sizeof(SAMPLE_SVP_NNIE_MODEL_S), 0, sizeof(SAMPLE_SVP_NNIE_MODEL_S));
    SAMPLE_COMM_SVP_CheckSysExit();
    printf("\033[0;31mprogram termination abnormally!\033[0;39m\n");
}

/* function : show YOLOV3 sample(image 416x416 U8_C3) */
// void SAMPLE_SVP_NNIE_Yolov3(void)
// {
//     const HI_CHAR *pcSrcFile = "./data/nnie_image/rgb_planar/dog_bike_car_416x416.bgr";
//     const HI_CHAR *pcModelName = "./data/nnie_model/detection/inst_yolov3_cycle.wk";
//     const HI_U32 u32PicNum = 1;
//     HI_FLOAT f32PrintResultThresh = 0.0f;
//     HI_S32 s32Ret = HI_SUCCESS;
//     SAMPLE_SVP_NNIE_CFG_S stNnieCfg = { 0 };
//     SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = { 0 };
//     SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = { 0 };

//     /* Set configuration parameter */
//     f32PrintResultThresh = 0.8f;
//     stNnieCfg.pszPic = pcSrcFile;
//     stNnieCfg.u32MaxInputNum = u32PicNum; // max input image num in each batch
//     stNnieCfg.u32MaxRoiNum = 0;
//     stNnieCfg.aenNnieCoreId[0] = SVP_NNIE_ID_0; // set NNIE core
//     g_stop_signal = HI_FALSE;

//     /* Sys init */
//     s32Ret = SAMPLE_COMM_SVP_CheckSysInit();
//     SAMPLE_SVP_CHECK_EXPR_RET_VOID(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR,
//         "Error,SAMPLE_COMM_SVP_CheckSysInit failed!\n");
//     if (g_stop_signal == HI_TRUE) {
//         SAMPLE_SVP_NNIE_Yolov3_Stop();
//         return;
//     }

//     /* Yolov3 Load model */
//     SAMPLE_SVP_TRACE_INFO("Yolov3 Load model!\n");
//     s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel(pcModelName, &s_stYolov3Model);
//     SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
//         "Error,SAMPLE_COMM_SVP_NNIE_LoadModel failed!\n");

//     /* Yolov3 parameter initialization */
//     /* Yolov3 software parameters are set in SAMPLE_SVP_NNIE_Yolov3_SoftwareInit,
//       if user has changed net struct, please make sure the parameter settings in
//       SAMPLE_SVP_NNIE_Yolov3_SoftwareInit function are correct */
//     SAMPLE_SVP_TRACE_INFO("Yolov3 parameter initialization!\n");
//     if (g_stop_signal == HI_TRUE) {
//         SAMPLE_SVP_NNIE_Yolov3_Stop();
//         return;
//     }
//     s_stYolov3NnieParam.pstModel = &s_stYolov3Model.stModel;
//     s32Ret = SAMPLE_SVP_NNIE_Yolov3_ParamInit(&stNnieCfg, &s_stYolov3NnieParam, &s_stYolov3SoftwareParam);
//     SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
//         "Error,SAMPLE_SVP_NNIE_Yolov3_ParamInit failed!\n");

//     /* Fill src data */
//     SAMPLE_SVP_TRACE_INFO("Yolov3 start!\n");
//     stInputDataIdx.u32SegIdx = 0;
//     stInputDataIdx.u32NodeIdx = 0;
//     if (g_stop_signal == HI_TRUE) {
//         SAMPLE_SVP_NNIE_Yolov3_Stop();
//         return;
//     }
//     s32Ret = SAMPLE_SVP_NNIE_FillSrcData(&stNnieCfg, &s_stYolov3NnieParam, &stInputDataIdx);
//     SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
//         "Error,SAMPLE_SVP_NNIE_FillSrcData failed!\n");

//     /* NNIE process(process the 0-th segment) */
//     stProcSegIdx.u32SegIdx = 0;
//     if (g_stop_signal == HI_TRUE) {
//         SAMPLE_SVP_NNIE_Yolov3_Stop();
//         return;
//     }
//     s32Ret = SAMPLE_SVP_NNIE_Forward(&s_stYolov3NnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
//     SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
//         "Error,SAMPLE_SVP_NNIE_Forward failed!\n");

//     /* Software process */
//     /* if user has changed net struct, please make sure SAMPLE_SVP_NNIE_Yolov3_GetResult
//      function input data are correct */
//     if (g_stop_signal == HI_TRUE) {
//         SAMPLE_SVP_NNIE_Yolov3_Stop();
//         return;
//     }
//     s32Ret = SAMPLE_SVP_NNIE_Yolov3_GetResult(&s_stYolov3NnieParam, &s_stYolov3SoftwareParam);
//     SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
//         "Error,SAMPLE_SVP_NNIE_Yolov3_GetResult failed!\n");

//     /* print result, this sample has 81 classes:
//      class 0:background      class 1:person       class 2:bicycle         class 3:car            class 4:motorbike class
//      5:aeroplane class 6:bus             class 7:train        class 8:truck           class 9:boat           class
//      10:traffic light class 11:fire hydrant   class 12:stop sign   class 13:parking meter  class 14:bench         class
//      15:bird class 16:cat            class 17:dog         class 18:horse          class 19:sheep         class 20:cow
//      class 21:elephant       class 22:bear        class 23:zebra          class 24:giraffe       class 25:backpack
//      class 26:umbrella       class 27:handbag     class 28:tie            class 29:suitcase      class 30:frisbee
//      class 31:skis           class 32:snowboard   class 33:sports ball    class 34:kite          class 35:baseball bat
//      class 36:baseball glove class 37:skateboard  class 38:surfboard      class 39:tennis racket class 40bottle
//      class 41:wine glass     class 42:cup         class 43:fork           class 44:knife         class 45:spoon
//      class 46:bowl           class 47:banana      class 48:apple          class 49:sandwich      class 50orange
//      class 51:broccoli       class 52:carrot      class 53:hot dog        class 54:pizza         class 55:donut
//      class 56:cake           class 57:chair       class 58:sofa           class 59:pottedplant   class 60bed
//      class 61:diningtable    class 62:toilet      class 63:vmonitor       class 64:laptop        class 65:mouse
//      class 66:remote         class 67:keyboard    class 68:cell phone     class 69:microwave     class 70:oven
//      class 71:toaster        class 72:sink        class 73:refrigerator   class 74:book          class 75:clock
//      class 76:vase           class 77:scissors    class 78:teddy bear     class 79:hair drier    class 80:toothbrush */
//     SAMPLE_SVP_TRACE_INFO("Yolov3 result:\n");
//     (void)SAMPLE_SVP_NNIE_Detection_PrintResult(&s_stYolov3SoftwareParam.stDstScore, &s_stYolov3SoftwareParam.stDstRoi,
//         &s_stYolov3SoftwareParam.stClassRoiNum, f32PrintResultThresh);

// YOLOV3_FAIL_0:
//     SAMPLE_SVP_NNIE_Yolov3_Deinit(&s_stYolov3NnieParam, &s_stYolov3SoftwareParam, &s_stYolov3Model);
//     SAMPLE_COMM_SVP_CheckSysExit();
// }

/* function : Yolov3 sample signal handle */
void SAMPLE_SVP_NNIE_Yolov3_HandleSig(void)
{
    g_stop_signal = HI_TRUE;
}

static HI_S32 SAMPLE_IVE_RoiToRect_M(SVP_BLOB_S *pstDstScore, SVP_BLOB_S *pstDstRoi, SVP_BLOB_S *pstClassRoiNum,
    HI_FLOAT *paf32ScoreThr, HI_BOOL bRmBg, SAMPLE_SVP_NNIE_RECT_ARRAY_S *pstRect, HI_U32 u32SrcWidth,
    HI_U32 u32SrcHeight, HI_U32 u32DstWidth, HI_U32 u32DstHeight)
{
    HI_U32 i = 0, j = 0;
    HI_U32 u32RoiNumBias = 0;
    HI_U32 u32ScoreBias = 0;
    HI_U32 u32BboxBias = 0;
    HI_FLOAT f32Score = 0.0f;
    HI_S32 *ps32Score = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstScore->u64VirAddr);
    HI_S32 *ps32Roi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstRoi->u64VirAddr);
    HI_S32 *ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstClassRoiNum->u64VirAddr);
    HI_U32 u32ClassNum = pstClassRoiNum->unShape.stWhc.u32Width;
    HI_U32 u32RoiNumTmp = 0;

    SAMPLE_SVP_CHECK_EXPR_RET(u32ClassNum > SAMPLE_SVP_NNIE_MAX_CLASS_NUM, HI_ERR_SVP_NNIE_ILLEGAL_PARAM,
        SAMPLE_SVP_ERR_LEVEL_ERROR, "Error(%#x),u32ClassNum(%u) must be less than or equal %u to!\n",
        HI_ERR_SVP_NNIE_ILLEGAL_PARAM, u32ClassNum, SAMPLE_SVP_NNIE_MAX_CLASS_NUM);
    pstRect->u32TotalNum = 0;
    pstRect->u32ClsNum = u32ClassNum;
    if (bRmBg) {
        pstRect->au32RoiNum[0] = 0;
        u32RoiNumBias += ps32ClassRoiNum[0];
        for (i = 1; i < u32ClassNum; i++) {
            u32ScoreBias = u32RoiNumBias;
            u32BboxBias = u32RoiNumBias * SAMPLE_IVE_COORDI_NUM;
            u32RoiNumTmp = 0;
            printf("Score: %f\n",(HI_FLOAT)ps32Score[u32ScoreBias]/ SAMPLE_IVE_QUANT_BASE);
            printf("ClassRoiNum[i]: %d\n",ps32ClassRoiNum[i]);
            printf("paf32ScoreThr[i]: %f\n",paf32ScoreThr[i]);
            /* if the confidence score greater than result thresh, the result will be drawed */
            if (((HI_FLOAT)ps32Score[u32ScoreBias] / SAMPLE_IVE_QUANT_BASE >= paf32ScoreThr[i]) &&
                (ps32ClassRoiNum[i] != 0)) {
                for (j = 0; j < (HI_U32)ps32ClassRoiNum[i]; j++) {
                    /* Score is descend order */
                    f32Score = (HI_FLOAT)ps32Score[u32ScoreBias + j] / SAMPLE_IVE_QUANT_BASE;
                    printf("f32Score: %f\n",f32Score);
                    if ((f32Score < paf32ScoreThr[i]) || (u32RoiNumTmp >= SAMPLE_SVP_NNIE_MAX_ROI_NUM_OF_CLASS)) {
                        break;
                    }


                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32X =
                        (HI_U32)((HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM] / (HI_FLOAT)u32SrcWidth *
                        (HI_FLOAT)u32DstWidth) &
                        (~1);
                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32Y =
                        (HI_U32)((HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_Y_MIN_OFFSET] /
                        (HI_FLOAT)u32SrcHeight * (HI_FLOAT)u32DstHeight) &
                        (~1);

                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_1].s32X =
                        (HI_U32)((HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_X_MAX_OFFSET] /
                        (HI_FLOAT)u32SrcWidth * (HI_FLOAT)u32DstWidth) &
                        (~1);
                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_1].s32Y =
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32Y;

                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_2].s32X =
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_1].s32X;
                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_2].s32Y =
                        (HI_U32)((HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_Y_MAX_OFFSET] /
                        (HI_FLOAT)u32SrcHeight * (HI_FLOAT)u32DstHeight) &
                        (~1);

                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_3].s32X =
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32X;
                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_3].s32Y =
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_2].s32Y;

                    printf("yolo5_out: {%d, %d, %d, %d} ,score:%f \n",
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32X,
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32Y,
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_1].s32X,
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_2].s32Y,
                        f32Score 
                     );
                    // printf("yolo5_out: {%f, %f, %f, %f} ,score:%f \n",
                    //     (HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM],
                    //     (HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_Y_MIN_OFFSET],
                    //     (HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_X_MAX_OFFSET],
                    //     (HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_Y_MAX_OFFSET],
                    //     f32Score 
                    //  );
                    u32RoiNumTmp++;
                    
                }
            }

            pstRect->au32RoiNum[i] = u32RoiNumTmp;
            pstRect->u32TotalNum += u32RoiNumTmp;
            u32RoiNumBias += ps32ClassRoiNum[i];
        }
    }
    return HI_SUCCESS;
}

static HI_S32 SAMPLE_IVE_RoiToRect(SVP_BLOB_S *pstDstScore, SVP_BLOB_S *pstDstRoi, SVP_BLOB_S *pstClassRoiNum,
    HI_FLOAT *paf32ScoreThr, HI_BOOL bRmBg, SAMPLE_SVP_NNIE_RECT_ARRAY_S *pstRect, HI_U32 u32SrcWidth,
    HI_U32 u32SrcHeight, HI_U32 u32DstWidth, HI_U32 u32DstHeight)
{
    HI_U32 i = 0, j = 0;
    HI_U32 u32RoiNumBias = 0;
    HI_U32 u32ScoreBias = 0;
    HI_U32 u32BboxBias = 0;
    HI_FLOAT f32Score = 0.0f;
    HI_S32 *ps32Score = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstScore->u64VirAddr);
    HI_S32 *ps32Roi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstRoi->u64VirAddr);
    HI_S32 *ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstClassRoiNum->u64VirAddr);
    HI_U32 u32ClassNum = pstClassRoiNum->unShape.stWhc.u32Width;
    HI_U32 u32RoiNumTmp = 0;

    SAMPLE_SVP_CHECK_EXPR_RET(u32ClassNum > SAMPLE_SVP_NNIE_MAX_CLASS_NUM, HI_ERR_SVP_NNIE_ILLEGAL_PARAM,
        SAMPLE_SVP_ERR_LEVEL_ERROR, "Error(%#x),u32ClassNum(%u) must be less than or equal %u to!\n",
        HI_ERR_SVP_NNIE_ILLEGAL_PARAM, u32ClassNum, SAMPLE_SVP_NNIE_MAX_CLASS_NUM);
    pstRect->u32TotalNum = 0;
    pstRect->u32ClsNum = u32ClassNum;
    if (bRmBg) {
        pstRect->au32RoiNum[0] = 0;
        u32RoiNumBias += ps32ClassRoiNum[0];
        for (i = 1; i < u32ClassNum; i++) {
            u32ScoreBias = u32RoiNumBias;
            u32BboxBias = u32RoiNumBias * SAMPLE_IVE_COORDI_NUM;
            u32RoiNumTmp = 0;
            printf("Score: %f\n",(HI_FLOAT)ps32Score[u32ScoreBias]/ SAMPLE_IVE_QUANT_BASE);
            printf("ClassRoiNum[i]: %d\n",ps32ClassRoiNum[i]);
            printf("paf32ScoreThr[i]: %f\n",paf32ScoreThr[i]);
            /* if the confidence score greater than result thresh, the result will be drawed */
            if (((HI_FLOAT)ps32Score[u32ScoreBias] / SAMPLE_IVE_QUANT_BASE >= paf32ScoreThr[i]) &&
                (ps32ClassRoiNum[i] != 0)) {
                for (j = 0; j < (HI_U32)ps32ClassRoiNum[i]; j++) {
                    /* Score is descend order */
                    f32Score = (HI_FLOAT)ps32Score[u32ScoreBias + j] / SAMPLE_IVE_QUANT_BASE;
                    printf("f32Score: %f\n",f32Score);
                    if ((f32Score < paf32ScoreThr[i]) || (u32RoiNumTmp >= SAMPLE_SVP_NNIE_MAX_ROI_NUM_OF_CLASS)) {
                        break;
                    }


                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32X =
                        (HI_U32)((HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM] / (HI_FLOAT)u32SrcWidth *
                        (HI_FLOAT)u32DstWidth) &
                        (~1);
                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32Y =
                        (HI_U32)((HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_Y_MIN_OFFSET] /
                        (HI_FLOAT)u32SrcHeight * (HI_FLOAT)u32DstHeight) &
                        (~1);

                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_1].s32X =
                        (HI_U32)((HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_X_MAX_OFFSET] /
                        (HI_FLOAT)u32SrcWidth * (HI_FLOAT)u32DstWidth) &
                        (~1);
                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_1].s32Y =
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32Y;

                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_2].s32X =
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_1].s32X;
                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_2].s32Y =
                        (HI_U32)((HI_FLOAT)ps32Roi[u32BboxBias + j * SAMPLE_IVE_COORDI_NUM + SAMPLE_IVE_Y_MAX_OFFSET] /
                        (HI_FLOAT)u32SrcHeight * (HI_FLOAT)u32DstHeight) &
                        (~1);

                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_3].s32X =
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32X;
                    pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_3].s32Y =
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_2].s32Y;

                    SAMPLE_PRT("yolo5_out: {%d, %d, %d, %d} ,score:%f \n",
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32X,
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_0].s32Y,
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_1].s32X,
                        pstRect->astRect[i][u32RoiNumTmp].astPoint[SAMPLE_IVE_KCF_IDX_2].s32Y,
                        f32Score 
                     );
                    u32RoiNumTmp++;
                    
                }
            }

            pstRect->au32RoiNum[i] = u32RoiNumTmp;
            pstRect->u32TotalNum += u32RoiNumTmp;
            u32RoiNumBias += ps32ClassRoiNum[i];
        }
    }
    return HI_SUCCESS;
}

static HI_S32 SAMPLE_IVE_Forward(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S *pstInputDataIdx, SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S *pstProcSegIdx,
    HI_BOOL bInstant)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U32 i = 0, j = 0;
    HI_BOOL bFinish = HI_FALSE;
    SVP_NNIE_HANDLE hSvpNnieHandle = 0;
    HI_U32 u32TotalStepNum = 0;

    SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u64PhyAddr,
        SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
        pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u64VirAddr),
        pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u32Size);

    for (i = 0; i < pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++) {
        if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType) {
            for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++) {
                u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) +
                    j);
            }
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                u32TotalStepNum * pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        } else {
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        }
    }

    /* set input blob according to node name */
    if (pstInputDataIdx->u32SegIdx != pstProcSegIdx->u32SegIdx) {
        for (i = 0; i < pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].u16SrcNum; i++) {
            for (j = 0; j < pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].u16DstNum; j++) {
                if (strncmp(pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].astDstNode[j].szName,
                    pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].astSrcNode[i].szName,
                    SVP_NNIE_NODE_NAME_LEN) == 0) {
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc[i] =
                        pstNnieParam->astSegData[pstInputDataIdx->u32SegIdx].astDst[j];
                    break;
                }
            }
            SAMPLE_SVP_CHECK_EXPR_RET((j == pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].u16DstNum),
                HI_FAILURE, SAMPLE_SVP_ERR_LEVEL_ERROR, "Error,can't find %d-th seg's %d-th src blob!\n",
                pstProcSegIdx->u32SegIdx, i);
        }
    }

    /* NNIE_Forward */
    s32Ret = HI_MPI_SVP_NNIE_Forward(&hSvpNnieHandle, pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc,
        pstNnieParam->pstModel, pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst,
        &pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx], bInstant);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_Forward failed!\n");

    if (bInstant) {
        /* Wait NNIE finish */
        while (HI_ERR_SVP_NNIE_QUERY_TIMEOUT == (s32Ret = HI_MPI_SVP_NNIE_Query(
            pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].enNnieId, hSvpNnieHandle, &bFinish, HI_TRUE))) {
            usleep(IVE_QUERY_SLEEP_TIME);
            SAMPLE_SVP_TRACE(SAMPLE_SVP_ERR_LEVEL_INFO, "HI_MPI_SVP_NNIE_Query Query timeout!\n");
        }
    }
    u32TotalStepNum = 0;

    for (i = 0; i < pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++) {
        if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType) {
            for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++) {
                u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) +
                    j);
            }
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                u32TotalStepNum * pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        } else {
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        }
    }

    return s32Ret;
}

static HI_S32 SAMPLE_IVE_ForwardWithBbox(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S *pstInputDataIdx, SVP_SRC_BLOB_S astBbox[],
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S *pstProcSegIdx, HI_BOOL bInstant)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_BOOL bFinish = HI_FALSE;
    SVP_NNIE_HANDLE hSvpNnieHandle = 0;
    HI_U32 u32TotalStepNum = 0;
    HI_U32 i, j;

    SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astForwardWithBboxCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u64PhyAddr,
        SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
        pstNnieParam->astForwardWithBboxCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u64VirAddr),
        pstNnieParam->astForwardWithBboxCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u32Size);

    for (i = 0; i < pstNnieParam->astForwardWithBboxCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++) {
        if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType) {
            for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++) {
                u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) +
                    j);
            }
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                u32TotalStepNum * pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        } else {
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        }
    }

    /* set input blob according to node name */
    if (pstInputDataIdx->u32SegIdx != pstProcSegIdx->u32SegIdx) {
        for (i = 0; i < pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].u16SrcNum; i++) {
            for (j = 0; j < pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].u16DstNum; j++) {
                if (strncmp(pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].astDstNode[j].szName,
                    pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].astSrcNode[i].szName,
                    SVP_NNIE_NODE_NAME_LEN) == 0) {
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc[i] =
                        pstNnieParam->astSegData[pstInputDataIdx->u32SegIdx].astDst[j];
                    break;
                }
            }
            SAMPLE_SVP_CHECK_EXPR_RET((j == pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].u16DstNum),
                HI_FAILURE, SAMPLE_SVP_ERR_LEVEL_ERROR, "Error,can't find %d-th seg's %d-th src blob!\n",
                pstProcSegIdx->u32SegIdx, i);
        }
    }
    /* NNIE_ForwardWithBbox */
    s32Ret = HI_MPI_SVP_NNIE_ForwardWithBbox(&hSvpNnieHandle, pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc,
        astBbox, pstNnieParam->pstModel, pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst,
        &pstNnieParam->astForwardWithBboxCtrl[pstProcSegIdx->u32SegIdx], bInstant);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_ForwardWithBbox failed!\n");

    if (bInstant) {
        /* Wait NNIE finish */
        while (HI_ERR_SVP_NNIE_QUERY_TIMEOUT ==
            (s32Ret = HI_MPI_SVP_NNIE_Query(pstNnieParam->astForwardWithBboxCtrl[pstProcSegIdx->u32SegIdx].enNnieId,
            hSvpNnieHandle, &bFinish, HI_TRUE))) {
            usleep(IVE_QUERY_SLEEP_TIME);
            SAMPLE_SVP_TRACE(SAMPLE_SVP_ERR_LEVEL_INFO, "HI_MPI_SVP_NNIE_Query Query timeout!\n");
        }
    }

    u32TotalStepNum = 0;

    for (i = 0; i < pstNnieParam->astForwardWithBboxCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++) {
        if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType) {
            for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++) {
                u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) +
                    j);
            }
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                u32TotalStepNum * pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        } else {
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        }
    }

    return s32Ret;
}

/* function : NNIE Forward */
static HI_S32 SAMPLE_SVP_NNIE_Forward(SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam,
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S *pstInputDataIdx, SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S *pstProcSegIdx,
    HI_BOOL bInstant)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U32 i, j;
    HI_BOOL bFinish = HI_FALSE;
    SVP_NNIE_HANDLE hSvpNnieHandle = 0;
    HI_U32 u32TotalStepNum = 0;

    SAMPLE_SVP_CHECK_EXPR_RET(pstProcSegIdx->u32SegIdx >= pstNnieParam->pstModel->u32NetSegNum ||
        pstInputDataIdx->u32SegIdx >= pstNnieParam->pstModel->u32NetSegNum ||
        pstNnieParam->pstModel->u32NetSegNum > SVP_NNIE_MAX_NET_SEG_NUM,
        HI_INVALID_VALUE, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, pstProcSegIdx->u32SegIdx(%u) and pstInputDataIdx->u32SegIdx(%u) "
        "should be less than %u, pstNnieParam->pstModel->u32NetSegNum(%u) can't be greater than %u!\n",
        pstProcSegIdx->u32SegIdx, pstInputDataIdx->u32SegIdx, pstNnieParam->pstModel->u32NetSegNum,
        pstNnieParam->pstModel->u32NetSegNum, SVP_NNIE_MAX_NET_SEG_NUM);

    SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u64PhyAddr,
        SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
        pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u64VirAddr),
        pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].stTskBuf.u32Size);

    for (i = 0; i < pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++) {
        if (pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType == SVP_BLOB_TYPE_SEQ_S32) {
            for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++) {
                u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) +
                    j);
            }
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                u32TotalStepNum * pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        } else {
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        }
    }

    /* set input blob according to node name */
    if (pstInputDataIdx->u32SegIdx != pstProcSegIdx->u32SegIdx) {
        for (i = 0; i < pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].u16SrcNum; i++) {
            for (j = 0; j < pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].u16DstNum; j++) {
                if (strncmp(pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].astDstNode[j].szName,
                    pstNnieParam->pstModel->astSeg[pstProcSegIdx->u32SegIdx].astSrcNode[i].szName,
                    SVP_NNIE_NODE_NAME_LEN) == 0) {
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc[i] =
                        pstNnieParam->astSegData[pstInputDataIdx->u32SegIdx].astDst[j];
                    break;
                }
            }
            SAMPLE_SVP_CHECK_EXPR_RET((j == pstNnieParam->pstModel->astSeg[pstInputDataIdx->u32SegIdx].u16DstNum),
                HI_FAILURE, SAMPLE_SVP_ERR_LEVEL_ERROR, "Error,can't find %d-th seg's %d-th src blob!\n",
                pstProcSegIdx->u32SegIdx, i);
        }
    }

    /* NNIE_Forward */
    s32Ret = HI_MPI_SVP_NNIE_Forward(&hSvpNnieHandle, pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astSrc,
        pstNnieParam->pstModel, pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst,
        &pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx], bInstant);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,HI_MPI_SVP_NNIE_Forward failed!\n");

    if (bInstant) {
        /* Wait NNIE finish */
        while (HI_ERR_SVP_NNIE_QUERY_TIMEOUT == (s32Ret = HI_MPI_SVP_NNIE_Query(
            pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].enNnieId, hSvpNnieHandle, &bFinish, HI_TRUE))) {
            usleep(100); /* sleep 100 micro_seconds */
            SAMPLE_SVP_TRACE(SAMPLE_SVP_ERR_LEVEL_INFO, "HI_MPI_SVP_NNIE_Query Query timeout!\n");
        }
    }
    u32TotalStepNum = 0;
    for (i = 0; i < pstNnieParam->astForwardCtrl[pstProcSegIdx->u32SegIdx].u32DstNum; i++) {
        if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].enType) {
            for (j = 0; j < pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num; j++) {
                u32TotalStepNum += *(SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U32,
                    pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stSeq.u64VirAddrStep) +
                    j);
            }
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                u32TotalStepNum * pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        } else {
            SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64PhyAddr,
                SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID,
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u64VirAddr),
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Num *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Chn *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].unShape.stWhc.u32Height *
                pstNnieParam->astSegData[pstProcSegIdx->u32SegIdx].astDst[i].u32Stride);
        }
    }

    return s32Ret;
}

/* function : print detection result */
static HI_S32 SAMPLE_SVP_NNIE_Detection_PrintResult(SVP_BLOB_S *pstDstScore, SVP_BLOB_S *pstDstRoi,
    SVP_BLOB_S *pstClassRoiNum, HI_FLOAT f32PrintResultThresh)
{
    HI_U32 i = 0, j = 0;
    HI_U32 u32RoiNumBias = 0;
    HI_U32 u32ScoreBias = 0;
    HI_U32 u32BboxBias = 0;
    HI_FLOAT f32Score = 0.0f;
    HI_S32 *ps32Score = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstScore->u64VirAddr);
    HI_S32 *ps32Roi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstDstRoi->u64VirAddr);
    HI_S32 *ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, pstClassRoiNum->u64VirAddr);
    HI_U32 u32ClassNum = pstClassRoiNum->unShape.stWhc.u32Width;
    HI_S32 s32XMin = 0, s32YMin = 0, s32XMax = 0, s32YMax = 0;

    u32RoiNumBias += ps32ClassRoiNum[0];
    for (i = 1; i < u32ClassNum; i++) {
        u32ScoreBias = u32RoiNumBias;
        u32BboxBias = u32RoiNumBias * SAMPLE_SVP_NNIE_COORDI_NUM;
        /* if the confidence score greater than result threshold, the result will be printed */
        if ((HI_FLOAT)ps32Score[u32ScoreBias] / SAMPLE_SVP_NNIE_QUANT_BASE >= f32PrintResultThresh &&
            ps32ClassRoiNum[i] != 0) {
            SAMPLE_SVP_TRACE_INFO("==== The %dth class box info====\n", i);
        }
        for (j = 0; j < (HI_U32)ps32ClassRoiNum[i]; j++) {
            f32Score = (HI_FLOAT)ps32Score[u32ScoreBias + j] / SAMPLE_SVP_NNIE_QUANT_BASE;
            if (f32Score < f32PrintResultThresh) {
                break;
            }
            s32XMin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM];
            s32YMin = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + 1]; /* to get next element of this array */
            s32XMax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + 2]; /* to get next element of this array */
            s32YMax = ps32Roi[u32BboxBias + j * SAMPLE_SVP_NNIE_COORDI_NUM + 3]; /* to get next element of this array */
            SAMPLE_SVP_TRACE_INFO("%d %d %d %d %f\n", s32XMin, s32YMin, s32XMax, s32YMax, f32Score);
        }
        u32RoiNumBias += ps32ClassRoiNum[i];
    }
    return HI_SUCCESS;
}

static HI_S32 FillNnieByImg(SAMPLE_SVP_NNIE_CFG_S* pstNnieCfg,
    SAMPLE_SVP_NNIE_PARAM_S *pstNnieParam, int segId, int nodeId, const IVE_IMAGE_S *img)
{
//YUV420SP是一种半平面（Semi-Planar）格式，其特点如下：对比rbg少了50%的存储，但是色彩精度降低，H.264、H.265 等视频压缩标准中广泛使用 YUV420SP 格式
// Y 平面：存储亮度信息，每个像素一个字节。
// UV 平面：存储色度信息，每两个像素共享一组 UV 值。
//根据 pstNnieParam->astSegData[segId].astSrc[nodeId].enType 提供的数据类型，将输入图像 img 以该类型读入 NNIE（神经网络推理引擎）中。
    HI_U32 i;
    HI_U32 j;
    HI_U32 n;
    HI_U32 u32Height = 0;
    HI_U32 u32Width = 0;
    HI_U32 u32Chn = 0;
    HI_U32 u32Stride = 0;
    HI_U32 u32VarSize;
    HI_U8 *pu8PicAddr = NULL;

    /*
     * 获取数据大小
     * Get data size
     */
    if (SVP_BLOB_TYPE_U8 <= pstNnieParam->astSegData[segId].astSrc[nodeId].enType &&
        SVP_BLOB_TYPE_YVU422SP >= pstNnieParam->astSegData[segId].astSrc[nodeId].enType) {
        u32VarSize = sizeof(HI_U8);
    } else {
        u32VarSize = sizeof(HI_U32);
    }
    // printf("\r\nRunning FillNnieByImg\r\nsegID = %d,nodeID = %d\r\n",segId,nodeId);// ID都为0
    //SVP_BLOB_TYPE_U8 = 0x01 ,SVP_BLOB_TYPE_YVU422SP = 0x03,SVP_BLOB_TYPE_YVU422SP = 0x05,SVP_BLOB_TYPE_YVU420SP = 0x02
    //SVP_BLOB_TYPE_YVU420SP = 0x02，也就是半平面格式读入img
    // printf("Data type: 0x%02X\n", pstNnieParam->astSegData[segId].astSrc[nodeId].enType);  //02 就是type

    /*
     * 填充源数据
     * Fill src data
     */
    // printf("\r\npstNnieParam->astSegData[segId].astSrc[nodeId].enType = %d",pstNnieParam->astSegData[segId].astSrc[nodeId].enType);
    // return 0;
    // model.base={ enType=2, u32Num=1, u32Chn=3, u32Width=640, u32Height=384, u32Stride=640 }
    if (SVP_BLOB_TYPE_SEQ_S32 == pstNnieParam->astSegData[segId].astSrc[nodeId].enType) {//5
        HI_ASSERT(0);
    } else {
        u32Height = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Height;
        u32Width = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Width;
        u32Chn = pstNnieParam->astSegData[segId].astSrc[nodeId].unShape.stWhc.u32Chn;
        u32Stride = pstNnieParam->astSegData[segId].astSrc[nodeId].u32Stride;
        pu8PicAddr = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_U8,
            pstNnieParam->astSegData[segId].astSrc[nodeId].u64VirAddr);

        if (SVP_BLOB_TYPE_YVU420SP == pstNnieParam->astSegData[segId].astSrc[nodeId].enType) {//2
            HI_ASSERT(pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num == 1);
            for (n = 0; n < pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num; n++) {
                // Y
                const uint8_t *srcData = (const uint8_t*)(uintptr_t)img->au64VirAddr[0];  //问题：img是以什么格式读入的
                HI_ASSERT(srcData);
                for (j = 0; j < u32Height; j++) {  //u32Height=384 ,u32Width=640
                    // if (memcpy_s(pu8PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK) {
                    //     HI_ASSERT(0);
                    // }
                    if (memcpy_s(pu8PicAddr, u32Width*u32VarSize, srcData, u32Width*u32VarSize) != EOK) {
                        HI_ASSERT(0);
                    }
                    pu8PicAddr += u32Stride;
                    srcData += img->au32Stride[0];
                }
                // UV
                srcData = (const uint8_t*)(uintptr_t)img->au64VirAddr[1];//这个地址是字节寻址？还是字寻址？（8位对齐?)
                HI_ASSERT(srcData);
                for (j = 0; j < u32Height / 2; j++) { // 2: 1/2Height
                    // if (memcpy_s(pu8PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK) {
                    //     HI_ASSERT(0);
                    // }
                    if (memcpy_s(pu8PicAddr, u32Width*u32VarSize, srcData, u32Width*u32VarSize) != EOK) {
                        HI_ASSERT(0);
                    }
                    pu8PicAddr += u32Stride;
                    srcData += img->au32Stride[1];
                }
            }
        } else if (SVP_BLOB_TYPE_YVU422SP == pstNnieParam->astSegData[segId].astSrc[nodeId].enType) {//3
            HI_ASSERT(0);
        } else { //1
            for (n = 0; n < pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num; n++) {
                printf("\r\nn = %d",n);
                for (i = 0; i < u32Chn; i++) {
                    printf("\r\ni = %d",i); //=2就没了？
                    const uint8_t *srcData = (const uint8_t*)(uintptr_t)img->au64VirAddr[i];
                    HI_ASSERT(srcData);
                    for (j = 0; j < u32Height; j++) {
                        printf("\r\nj = %d",j);
                        if (memcpy_s(pu8PicAddr, u32Width * u32VarSize, srcData, u32Width * u32VarSize) != EOK) {
                            HI_ASSERT(0);
                        }
                        pu8PicAddr += u32Stride;
                        srcData += img->au32Stride[i];
                    }
                }
            }
        }

        SAMPLE_COMM_SVP_FlushCache(pstNnieParam->astSegData[segId].astSrc[nodeId].u64PhyAddr,
            SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_VOID, pstNnieParam->astSegData[segId].astSrc[nodeId].u64VirAddr),
            pstNnieParam->astSegData[segId].astSrc[nodeId].u32Num*u32Chn*u32Height*u32Stride);
    }

    return HI_SUCCESS;
}

static HI_S32 SAMPLE_IVE_Yolo3_Proc(SAMPLE_SVP_NNIE_PARAM_S *pstParam, SAMPLE_SVP_NNIE_YOLOV3_SOFTWARE_PARAM_S *pstSwParam,const VIDEO_FRAME_INFO_S *srcFrm)
{
    HI_S32 s32Ret = HI_FAILURE;
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = { 0 };
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = { 0 };


    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;

    HI_FLOAT f32PrintResultThresh = 0.48f;

    // VIDEO_FRAME_INFO_S resizeFrm;
    // s32Ret = MppFrmResize(srcFrm, &resizeFrm, DRONE_FRM_WIDTH, DRONE_FRM_HEIGHT);  //(1980,1080)->(640,384)

    s32Ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);


    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", s32Ret);

    // if(1)
    // {
    //     printf("dstAddr: %lld\n",(&s_stYolov2NnieParam)->astSegData[0].astSrc[0].u64VirAddr);
    //     SAMPLE_PRT("model.base={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u, virAddr=%lld }\n", // model.base={ enType=2, u32Num=1, u32Chn=3, u32Width=640, u32Height=384, u32Stride=640 }
    //     s_stYolov2NnieParam.astSegData[0].astSrc[0].enType,
    //     s_stYolov2NnieParam.astSegData[0].astSrc[0].u32Num,
    //     s_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
    //     s_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
    //     s_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
    //     s_stYolov2NnieParam.astSegData[0].astSrc[0].u32Stride,
    //     s_stYolov2NnieParam.astSegData[0].astSrc[0].u64VirAddr);
    //     return 0;
    // }
    // else
    // {
    //     printf("get Image!");
    //     SAMPLE_SVP_NNIE_Yolov2_Stop();
    //     return -1;
    // }
    // while (img.au64VirAddr[0]==0 || img.au64VirAddr[1]==0)
    // {
    //     /* code */
    //     if (g_stop_signal == HI_TRUE) {
    //         SAMPLE_SVP_NNIE_Yolov2_Stop();
    //         return -1;
    //     }
    // }
    

    s32Ret = FillNnieByImg(&stNnieCfg, &s_stYolov3NnieParam, 0, 0, &img); // 主函数11
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, SAMPLE_SVP_NNIE_FillSrcData failed!\n");

    printf("Fill Img Done!");

    /* NNIE process(process the 0-th segment) */
    stProcSegIdx.u32SegIdx = 0;
    if (g_stop_signal == HI_TRUE) {
        SAMPLE_SVP_NNIE_Yolov3_Stop();
        return -1;
    }
    s32Ret = SAMPLE_SVP_NNIE_Forward(&s_stYolov3NnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Forward failed!\n");
    // HI_S32 resLen;
    // DetectObjInfo resBuf[30];

    // yolov5__process(&s_stYolov2NnieParam, resBuf, &resLen);


    // printf("Yolo Detecting......");

    /* Software process */
    /* if user has changed net struct, please make sure SAMPLE_SVP_NNIE_Yolov2_GetResult
     function input data are correct */

    if (g_stop_signal == HI_TRUE) {
        SAMPLE_SVP_NNIE_Yolov3_Stop();
        return -1;
    }
    s32Ret = SAMPLE_SVP_NNIE_Yolov3_GetResult(&s_stYolov3NnieParam, &s_stYolov3SoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Yolov2_GetResult failed!\n");

    /* print result, this sample has 6 classes:
     class 0:background     class 1:Carclass           class 2:Vanclass
     class 3:Truckclass     class 4:Pedestrianclass    class 5:Cyclist */
    if (g_stop_signal == HI_TRUE) {
        SAMPLE_SVP_NNIE_Yolov3_Stop();
        return -1;
    }
    SAMPLE_SVP_TRACE_INFO("Yolov3 result:\n");
    (void)SAMPLE_SVP_NNIE_Detection_PrintResult(&s_stYolov3SoftwareParam.stDstScore, &s_stYolov3SoftwareParam.stDstRoi,
        &s_stYolov3SoftwareParam.stClassRoiNum, f32PrintResultThresh);

    // /* NNIE process(process the 0-th segment) */
    // stProcSegIdx.u32SegIdx = 0;
    // if (g_stop_signal == HI_TRUE) {
    //     SAMPLE_SVP_NNIE_Yolov2_Stop();
    //     return -1;
    // }
    // s32Ret = SAMPLE_SVP_NNIE_Forward(&s_stYolov2NnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
    //     "Error,SAMPLE_SVP_NNIE_Forward failed!\n");
    
    // if(s32Ret)
    // {
    //     printf("--------------nnie forward!---------------");
    // }

    // /* Software process */
    // /* if user has changed net struct, please make sure SAMPLE_SVP_NNIE_Yolov3_GetResult
    //  function input data are correct */
    // if (g_stop_signal == HI_TRUE) {
    //     SAMPLE_SVP_NNIE_Yolov2_Stop();
    //     return -1;
    // }
    // s32Ret = SAMPLE_SVP_NNIE_Yolov2_GetResult(&s_stYolov3NnieParam, &s_stYolov3SoftwareParam);
    // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
    //     "Error,SAMPLE_SVP_NNIE_Yolov3_GetResult failed!\n");

    // if(s32Ret)
    // {
    //     printf("--------------yolo getresult!---------------");
    // }
    // /* print result, this sample has 81 classes:
    //  class 0:background      class 1:person       class 2:bicycle         class 3:car            class 4:motorbike class
    //  5:aeroplane class 6:bus             class 7:train        class 8:truck           class 9:boat           class
    //  10:traffic light class 11:fire hydrant   class 12:stop sign   class 13:parking meter  class 14:bench         class
    //  15:bird class 16:cat            class 17:dog         class 18:horse          class 19:sheep         class 20:cow
    //  class 21:elephant       class 22:bear        class 23:zebra          class 24:giraffe       class 25:backpack
    //  class 26:umbrella       class 27:handbag     class 28:tie            class 29:suitcase      class 30:frisbee
    //  class 31:skis           class 32:snowboard   class 33:sports ball    class 34:kite          class 35:baseball bat
    //  class 36:baseball glove class 37:skateboard  class 38:surfboard      class 39:tennis racket class 40bottle
    //  class 41:wine glass     class 42:cup         class 43:fork           class 44:knife         class 45:spoon
    //  class 46:bowl           class 47:banana      class 48:apple          class 49:sandwich      class 50orange
    //  class 51:broccoli       class 52:carrot      class 53:hot dog        class 54:pizza         class 55:donut
    //  class 56:cake           class 57:chair       class 58:sofa           class 59:pottedplant   class 60bed
    //  class 61:diningtable    class 62:toilet      class 63:vmonitor       class 64:laptop        class 65:mouse
    //  class 66:remote         class 67:keyboard    class 68:cell phone     class 69:microwave     class 70:oven
    //  class 71:toaster        class 72:sink        class 73:refrigerator   class 74:book          class 75:clock
    //  class 76:vase           class 77:scissors    class 78:teddy bear     class 79:hair drier    class 80:toothbrush */
    // SAMPLE_SVP_TRACE_INFO("Yolov2 result:\n");
    // (void)SAMPLE_SVP_NNIE_Detection_PrintResult(&s_stYolov3SoftwareParam.stDstScore, &s_stYolov2SoftwareParam.stDstRoi,
    //     &s_stYolov2SoftwareParam.stClassRoiNum, f32PrintResultThresh);
    
    return s32Ret;

YOLOV3_FAIL_0:
    SAMPLE_SVP_NNIE_Yolov3_Deinit(&s_stYolov3NnieParam, &s_stYolov3SoftwareParam, &s_stYolov3Model);
    SAMPLE_COMM_SVP_CheckSysExit();
YOLOV2_FAIL_0:
    SAMPLE_SVP_NNIE_Yolov2_Deinit(&s_stYolov2NnieParam, &s_stYolov2SoftwareParam, &s_stYolov2Model);
    SAMPLE_COMM_SVP_CheckSysExit();


    
}


static HI_S32 SAMPLE_IVE_Yolo_Proc(SAMPLE_SVP_NNIE_PARAM_S *pstParam, SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSwParam,VIDEO_FRAME_INFO_S srcFrm)
{
    HI_S32 s32Ret = HI_FAILURE;
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = { 0 };
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = { 0 };
    HI_S32 s32MilliSec = SAMPLE_IVE_FRM_TIMEOUT;

    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;

    HI_FLOAT f32PrintResultThresh = 0.25f;

    // VIDEO_FRAME_INFO_S resizeFrm;
    // printf("VirAddr_resize_before: %lld\n",srcFrm.stVFrame.u64VirAddr[0]);
    // s32Ret = MppFrmResize(&srcFrm, &resizeFrm, DRONE_FRM_WIDTH, DRONE_FRM_HEIGHT);  //(1980,1080)->(640,384)
    // printf("VirAddr_resize: %lld\n",resizeFrm.stVFrame.u64VirAddr[0]);
    s32Ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)(&srcFrm), &img);


    SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, "hand detect for YUV Frm to Img FAIL, ret=%#x\n", s32Ret);

    // if(1)
    // {
    //     // printf("dstAddr: %lld\n",(&s_stYolov2NnieParam)->astSegData[0].astSrc[0].u64VirAddr);
    //     // SAMPLE_PRT("model.base={ type=%x, frmNum=%u, chnNum=%u, w=%u, h=%u, stride=%u, virAddr=%lld }\n", // model.base={ enType=2, u32Num=1, u32Chn=3, u32Width=640, u32Height=384, u32Stride=640 }
    //     // s_stYolov2NnieParam.astSegData[0].astSrc[0].enType,
    //     // s_stYolov2NnieParam.astSegData[0].astSrc[0].u32Num,
    //     // s_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Chn,
    //     // s_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Width,
    //     // s_stYolov2NnieParam.astSegData[0].astSrc[0].unShape.stWhc.u32Height,
    //     // s_stYolov2NnieParam.astSegData[0].astSrc[0].u32Stride,
    //     // s_stYolov2NnieParam.astSegData[0].astSrc[0].u64VirAddr);
    //     return 0;
    // }
    // else
    // {
    //     printf("get Image!");
    //     SAMPLE_SVP_NNIE_Yolov2_Stop();
    //     return -1;
    // }
    // while (img.au64VirAddr[0]==0 || img.au64VirAddr[1]==0)
    // {
    //     /* code */
    //     if (g_stop_signal == HI_TRUE) {
    //         SAMPLE_SVP_NNIE_Yolov2_Stop();
    //         return -1;
    //     }
    // }
    

    s32Ret = FillNnieByImg(&stNnieCfg, &s_stYolov2NnieParam, 0, 0, &img); // 主函数11
    SAMPLE_SVP_CHECK_EXPR_GOTO(HI_SUCCESS != s32Ret, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error, SAMPLE_SVP_NNIE_FillSrcData failed!\n");

    printf("Fill Img Done!");

    // if(1)
    // {
    //     return 0;
    // }

    /* NNIE process(process the 0-th segment) */
    stProcSegIdx.u32SegIdx = 0;
    if (g_stop_signal == HI_TRUE) {
        SAMPLE_SVP_NNIE_Yolov2_Stop();
        return -1;
    }
    s32Ret = SAMPLE_SVP_NNIE_Forward(&s_stYolov2NnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Forward failed!\n");
    HI_S32 resLen;
    DetectObjInfo resBuf[60];

    yolov5__process(&s_stYolov2NnieParam, resBuf, &resLen);


    printf("Yolo Detecting......");

    /* Software process */
    /* if user has changed net struct, please make sure SAMPLE_SVP_NNIE_Yolov2_GetResult
     function input data are correct */

    if (g_stop_signal == HI_TRUE) {
        SAMPLE_SVP_NNIE_Yolov2_Stop();
        return -1;
    }
    // s32Ret = SAMPLE_SVP_NNIE_Yolov2_GetResult(&s_stYolov2NnieParam, &s_stYolov2SoftwareParam);
    // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
    //     "Error,SAMPLE_SVP_NNIE_Yolov2_GetResult failed!\n");
    

    HI_S32 *ps32DstRoi = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, (&s_stYolov2SoftwareParam)->stDstRoi.u64VirAddr);
    HI_S32 *ps32ClassRoiNum = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, (&s_stYolov2SoftwareParam)->stClassRoiNum.u64VirAddr);
    HI_S32 *ps32DstScores = SAMPLE_SVP_NNIE_CONVERT_64BIT_ADDR(HI_S32, (&s_stYolov2SoftwareParam)->stDstScore.u64VirAddr);
    //Update the result
    HI_U32 u32ClassNum;
    u32ClassNum = (&s_stYolov2SoftwareParam)->u32ClassNum;
    (HI_VOID)
        memset_s((void *)ps32ClassRoiNum, (u32ClassNum + 1) * sizeof(HI_U32), 0, (u32ClassNum + 1) * sizeof(HI_U32));
    HI_S32 i,n;
    HI_U32 u32BoxResultNum = 0;
    HI_U32 u32SrcWidth = (&s_stYolov2SoftwareParam)->u32OriImWidth;
    HI_U32 u32SrcHeight = (&s_stYolov2SoftwareParam)->u32OriImHeight;
    for (i = 0; i < u32ClassNum + 1; i++) {
        for (n = 0; n < resLen && u32BoxResultNum < (&s_stYolov2SoftwareParam)->u32MaxRoiNum; n++) {
            if (i == resBuf[n].cls) {
                *(ps32DstRoi++) = (HI_S32)SAMPLE_SVP_NNIE_MAX(resBuf[n].box.xmin, 0);
                *(ps32DstRoi++) = (HI_S32)SAMPLE_SVP_NNIE_MAX(resBuf[n].box.ymin, 0);
                *(ps32DstRoi++) = (HI_S32)SAMPLE_SVP_NNIE_MIN(resBuf[n].box.xmax, u32SrcWidth);
                *(ps32DstRoi++) = (HI_S32)SAMPLE_SVP_NNIE_MIN(resBuf[n].box.ymax, u32SrcHeight);
                *(ps32DstScores++) = resBuf[n].score * SAMPLE_SVP_NNIE_QUANT_BASE;
                printf("class: %d, score: %f, rect{%d, %d, %d, %d}\n",resBuf[n].cls,resBuf[n].score,resBuf[n].box.xmin,
                resBuf[n].box.ymin,
                resBuf[n].box.xmax,
                resBuf[n].box.ymax);
                *(ps32ClassRoiNum + resBuf[n].cls+1) = *(ps32ClassRoiNum + resBuf[n].cls + 1) + 1;
                u32BoxResultNum++;
            }
        }
    }

    /* print result, this sample has 6 classes:
     class 0:background     class 1:Carclass           class 2:Vanclass
     class 3:Truckclass     class 4:Pedestrianclass    class 5:Cyclist */
    if (g_stop_signal == HI_TRUE) {
        SAMPLE_SVP_NNIE_Yolov2_Stop();
        return -1;
    }
    // // SAMPLE_SVP_TRACE_INFO("Yolov2 result:\n");
    // (void)SAMPLE_SVP_NNIE_Detection_PrintResult(&s_stYolov2SoftwareParam.stDstScore, &s_stYolov2SoftwareParam.stDstRoi,
    //     &s_stYolov2SoftwareParam.stClassRoiNum, f32PrintResultThresh);

    // /* NNIE process(process the 0-th segment) */
    // stProcSegIdx.u32SegIdx = 0;
    // if (g_stop_signal == HI_TRUE) {
    //     SAMPLE_SVP_NNIE_Yolov2_Stop();
    //     return -1;
    // }
    // s32Ret = SAMPLE_SVP_NNIE_Forward(&s_stYolov2NnieParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
    //     "Error,SAMPLE_SVP_NNIE_Forward failed!\n");
    
    // if(s32Ret)
    // {
    //     printf("--------------nnie forward!---------------");
    // }

    // /* Software process */
    // /* if user has changed net struct, please make sure SAMPLE_SVP_NNIE_Yolov3_GetResult
    //  function input data are correct */
    // if (g_stop_signal == HI_TRUE) {
    //     SAMPLE_SVP_NNIE_Yolov2_Stop();
    //     return -1;
    // }
    // s32Ret = SAMPLE_SVP_NNIE_Yolov2_GetResult(&s_stYolov3NnieParam, &s_stYolov3SoftwareParam);
    // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
    //     "Error,SAMPLE_SVP_NNIE_Yolov3_GetResult failed!\n");

    // if(s32Ret)
    // {
    //     printf("--------------yolo getresult!---------------");
    // }
    // /* print result, this sample has 81 classes:
    //  class 0:background      class 1:person       class 2:bicycle         class 3:car            class 4:motorbike class
    //  5:aeroplane class 6:bus             class 7:train        class 8:truck           class 9:boat           class
    //  10:traffic light class 11:fire hydrant   class 12:stop sign   class 13:parking meter  class 14:bench         class
    //  15:bird class 16:cat            class 17:dog         class 18:horse          class 19:sheep         class 20:cow
    //  class 21:elephant       class 22:bear        class 23:zebra          class 24:giraffe       class 25:backpack
    //  class 26:umbrella       class 27:handbag     class 28:tie            class 29:suitcase      class 30:frisbee
    //  class 31:skis           class 32:snowboard   class 33:sports ball    class 34:kite          class 35:baseball bat
    //  class 36:baseball glove class 37:skateboard  class 38:surfboard      class 39:tennis racket class 40bottle
    //  class 41:wine glass     class 42:cup         class 43:fork           class 44:knife         class 45:spoon
    //  class 46:bowl           class 47:banana      class 48:apple          class 49:sandwich      class 50orange
    //  class 51:broccoli       class 52:carrot      class 53:hot dog        class 54:pizza         class 55:donut
    //  class 56:cake           class 57:chair       class 58:sofa           class 59:pottedplant   class 60bed
    //  class 61:diningtable    class 62:toilet      class 63:vmonitor       class 64:laptop        class 65:mouse
    //  class 66:remote         class 67:keyboard    class 68:cell phone     class 69:microwave     class 70:oven
    //  class 71:toaster        class 72:sink        class 73:refrigerator   class 74:book          class 75:clock
    //  class 76:vase           class 77:scissors    class 78:teddy bear     class 79:hair drier    class 80:toothbrush */
    // SAMPLE_SVP_TRACE_INFO("Yolov2 result:\n");
    // (void)SAMPLE_SVP_NNIE_Detection_PrintResult(&s_stYolov3SoftwareParam.stDstScore, &s_stYolov2SoftwareParam.stDstRoi,
    //     &s_stYolov2SoftwareParam.stClassRoiNum, f32PrintResultThresh);
    
    return s32Ret;

YOLOV3_FAIL_0:
    SAMPLE_SVP_NNIE_Yolov3_Deinit(&s_stYolov3NnieParam, &s_stYolov3SoftwareParam, &s_stYolov3Model);
    SAMPLE_COMM_SVP_CheckSysExit();
YOLOV2_FAIL_0:
    SAMPLE_SVP_NNIE_Yolov2_Deinit(&s_stYolov2NnieParam, &s_stYolov2SoftwareParam, &s_stYolov2Model);
    SAMPLE_COMM_SVP_CheckSysExit();


    
}

static HI_S32 SAMPLE_IVE_Rfcn_Proc(SAMPLE_SVP_NNIE_PARAM_S *pstParam, SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSwParam)
{
    HI_S32 s32Ret = HI_FAILURE;
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = { 0 };
    SAMPLE_SVP_NNIE_PROCESS_SEG_INDEX_S stProcSegIdx = { 0 };

    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;

    /* NNIE process 0-th seg */
    stProcSegIdx.u32SegIdx = 0;
    s32Ret = SAMPLE_IVE_Forward(pstParam, &stInputDataIdx, &stProcSegIdx, HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_IVE_Forward failed!\n");

    /* RPN */
    s32Ret = SAMPLE_IVE_Rfcn_Rpn(pstSwParam);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_IVE_Rfcn_Rpn failed!\n");

    /* NNIE process 1-th seg, the input data comes from 3-rd report node of 0-th seg,
      the input roi comes from RPN results */
    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = SAMPLE_IVE_KCF_IDX_3;
    stProcSegIdx.u32SegIdx = SAMPLE_IVE_KCF_IDX_1;
    s32Ret = SAMPLE_IVE_ForwardWithBbox(pstParam, &stInputDataIdx, &pstSwParam->stRpnBbox, &stProcSegIdx, HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_IVE_ForwardWithBbox failed!\n");

    /* NNIE process 2-nd seg, the input data comes from 4-th report node of 0-th seg
      the input roi comes from RPN results */
    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = SAMPLE_IVE_KCF_IDX_4;
    stProcSegIdx.u32SegIdx = SAMPLE_IVE_KCF_IDX_2;
    s32Ret = SAMPLE_IVE_ForwardWithBbox(pstParam, &stInputDataIdx, &pstSwParam->stRpnBbox, &stProcSegIdx, HI_TRUE);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_IVE_ForwardWithBbox failed!\n");

    /* GetResult */
    /* if user has changed net struct, please make sure SAMPLE_IVE_Rfcn_GetResult
     function's input data are correct */
    s32Ret = SAMPLE_IVE_Rfcn_GetResult(pstParam, pstSwParam);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_IVE_Rfcn_GetResult failed!\n");

    return s32Ret;
}

static HI_S32 SAMPLE_IVE_Yolo_GetRect(SAMPLE_SVP_NNIE_PARAM_S *pstParam,
    SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSwParam, VIDEO_FRAME_INFO_S *pstExtFrmInfo, HI_U32 u32BaseWidth,
    HI_U32 u32BaseHeight)
{
    HI_S32 s32Ret = HI_FAILURE;
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = { 0 };
    HI_FLOAT f32PrintResultThresh = 0.25f;

    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;
    VIDEO_FRAME_INFO_S frm;
    (HI_VOID)memcpy_s(&frm,sizeof(VIDEO_FRAME_INFO_S), pstExtFrmInfo,sizeof(VIDEO_FRAME_INFO_S));
    /* SP420 */
    // pstParam->astSegData[stInputDataIdx.u32SegIdx].astSrc[stInputDataIdx.u32NodeIdx].u64VirAddr =
    //     pstExtFrmInfo->stVFrame.u64VirAddr[0];
    // pstParam->astSegData[stInputDataIdx.u32SegIdx].astSrc[stInputDataIdx.u32NodeIdx].u64PhyAddr =
    //     pstExtFrmInfo->stVFrame.u64PhyAddr[0];
    // pstParam->astSegData[stInputDataIdx.u32SegIdx].astSrc[stInputDataIdx.u32NodeIdx].u32Stride =
    //     pstExtFrmInfo->stVFrame.u32Stride[0];
    
    // printf("%d, %d",(pstExtFrmInfo->stVFrame.u64VirAddr[0],pstExtFrmInfo->stVFrame.u64VirAddr[1]));
    // printf(pstExtFrmInfo->stVFrame.u64PhyAddr[0],pstExtFrmInfo->stVFrame.u64PhyAddr[1]);
    // printf(pstExtFrmInfo->stVFrame.u32Stride[0],pstExtFrmInfo->stVFrame.u32Stride[1]);
    
    printf("VirAddr_yolo_Proc: %lld\n",frm.stVFrame.u64VirAddr[0]);
    s32Ret = SAMPLE_IVE_Yolo_Proc(pstParam, pstSwParam,frm);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Yolo_Proc failed!\n");
    /* draw result, this sample has 21 classes:
     class 0:background     class 1:plane           class 2:bicycle
     class 3:bird           class 4:boat            class 5:bottle
     class 6:bus            class 7:car             class 8:cat
     class 9:chair          class10:cow             class11:diningtable
     class 12:dog           class13:horse           class14:motorbike
     class 15:person        class16:pottedplant     class17:sheep
     class 18:sofa          class19:train           class20:tvmonitor */
    s32Ret = SAMPLE_IVE_RoiToRect_M(&(pstSwParam->stDstScore), &(pstSwParam->stDstRoi), &(pstSwParam->stClassRoiNum),
        pstSwParam->af32ScoreThr, HI_TRUE, &(pstSwParam->stRect), pstExtFrmInfo->stVFrame.u32Width,
        pstExtFrmInfo->stVFrame.u32Height, u32BaseWidth, u32BaseHeight);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_SVP_NNIE_RoiToRect failed!\n", s32Ret);

    return s32Ret;
}

static HI_S32 SAMPLE_IVE_Rfcn_GetRect(SAMPLE_SVP_NNIE_PARAM_S *pstParam,
    SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSwParam, VIDEO_FRAME_INFO_S *pstExtFrmInfo, HI_U32 u32BaseWidth,
    HI_U32 u32BaseHeight)
{
    HI_S32 s32Ret = HI_FAILURE;
    SAMPLE_SVP_NNIE_INPUT_DATA_INDEX_S stInputDataIdx = { 0 };

    stInputDataIdx.u32SegIdx = 0;
    stInputDataIdx.u32NodeIdx = 0;
    /* SP420 */
    pstParam->astSegData[stInputDataIdx.u32SegIdx].astSrc[stInputDataIdx.u32NodeIdx].u64VirAddr =
        pstExtFrmInfo->stVFrame.u64VirAddr[0];
    pstParam->astSegData[stInputDataIdx.u32SegIdx].astSrc[stInputDataIdx.u32NodeIdx].u64PhyAddr =
        pstExtFrmInfo->stVFrame.u64PhyAddr[0];
    pstParam->astSegData[stInputDataIdx.u32SegIdx].astSrc[stInputDataIdx.u32NodeIdx].u32Stride =
        pstExtFrmInfo->stVFrame.u32Stride[0];

    s32Ret = SAMPLE_IVE_Rfcn_Proc(pstParam, pstSwParam);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Rfcn_Proc failed!\n");
    /* draw result, this sample has 21 classes:
     class 0:background     class 1:plane           class 2:bicycle
     class 3:bird           class 4:boat            class 5:bottle
     class 6:bus            class 7:car             class 8:cat
     class 9:chair          class10:cow             class11:diningtable
     class 12:dog           class13:horse           class14:motorbike
     class 15:person        class16:pottedplant     class17:sheep
     class 18:sofa          class19:train           class20:tvmonitor */
    s32Ret = SAMPLE_IVE_RoiToRect(&(pstSwParam->stDstScore), &(pstSwParam->stDstRoi), &(pstSwParam->stClassRoiNum),
        pstSwParam->af32ScoreThr, HI_TRUE, &(pstSwParam->stRect), pstExtFrmInfo->stVFrame.u32Width,
        pstExtFrmInfo->stVFrame.u32Height, u32BaseWidth, u32BaseHeight);
    SAMPLE_SVP_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, s32Ret, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error(%#x),SAMPLE_SVP_NNIE_RoiToRect failed!\n", s32Ret);

    return s32Ret;
}

static HI_VOID SAMPLE_IVE_RectToRoiInfo(SAMPLE_SVP_NNIE_RECT_ARRAY_S *pstRect, HI_U32 u32BaseWidth,
    HI_U32 u32BaseHeight, SAMPLE_IVE_KCF_S *pstKcfInfo)
{
    HI_U32 i, j, k;
    HI_U32 u32PaddW, u32PaddH;

    k = 0;

    for (i = 0; i < pstRect->u32ClsNum; i++) {
        ///改：只看无人机类......
        if (i != SAMPLE_IVE_KCF_DRONE_IDX) {
            continue;
        }
        for (j = 0; j < pstRect->au32RoiNum[i]; j++) {
            pstKcfInfo->astRoiInfo[k].stRoi.s24q8X =
                pstRect->astRect[i][j].astPoint[0].s32X * SAMPLE_IVE_KCF_ROI_FIX_POINT;
            pstKcfInfo->astRoiInfo[k].stRoi.s24q8Y =
                pstRect->astRect[i][j].astPoint[0].s32Y * SAMPLE_IVE_KCF_ROI_FIX_POINT;

            pstKcfInfo->astRoiInfo[k].stRoi.u32Width =
                pstRect->astRect[i][j].astPoint[SAMPLE_IVE_KCF_IDX_2].s32X - pstRect->astRect[i][j].astPoint[0].s32X;
            pstKcfInfo->astRoiInfo[k].stRoi.u32Height =
                pstRect->astRect[i][j].astPoint[SAMPLE_IVE_KCF_IDX_2].s32Y - pstRect->astRect[i][j].astPoint[0].s32Y;

            if ((pstKcfInfo->astRoiInfo[k].stRoi.s24q8X >= (HI_S32)(u32BaseWidth * SAMPLE_IVE_KCF_ROI_FIX_POINT)) ||
                (pstKcfInfo->astRoiInfo[k].stRoi.s24q8Y >= (HI_S32)(u32BaseHeight * SAMPLE_IVE_KCF_ROI_FIX_POINT))) {
                continue;
            }

            u32PaddW = pstKcfInfo->astRoiInfo[k].stRoi.u32Width * pstKcfInfo->u3q5Padding /
                SAMPLE_IVE_KCF_PAD_FIX_POINT;
            if (u32PaddW > SAMPLE_IVE_KCF_ROI_PADDING_MAX_WIDTH) {
                pstKcfInfo->astRoiInfo[k].stRoi.u32Width =
                    SAMPLE_IVE_KCF_ROI_PADDING_MAX_WIDTH * SAMPLE_IVE_KCF_PAD_FIX_POINT / pstKcfInfo->u3q5Padding;
            } else if (u32PaddW < SAMPLE_IVE_KCF_ROI_PADDING_MIN_WIDTH) {
                pstKcfInfo->astRoiInfo[k].stRoi.u32Width =
                    SAMPLE_IVE_KCF_ROI_PADDING_MIN_WIDTH * SAMPLE_IVE_KCF_PAD_FIX_POINT / pstKcfInfo->u3q5Padding +
                    SAMPLE_IVE_KCF_PAD_VALUE_2;
            }

            u32PaddH = pstKcfInfo->astRoiInfo[k].stRoi.u32Height * pstKcfInfo->u3q5Padding /
                SAMPLE_IVE_KCF_PAD_FIX_POINT;
            if (u32PaddH > SAMPLE_IVE_KCF_ROI_PADDING_MAX_WIDTH) {
                pstKcfInfo->astRoiInfo[k].stRoi.u32Height =
                    SAMPLE_IVE_KCF_ROI_PADDING_MAX_HEIGHT * SAMPLE_IVE_KCF_PAD_FIX_POINT / pstKcfInfo->u3q5Padding;
            } else if (u32PaddH < SAMPLE_IVE_KCF_ROI_PADDING_MIN_WIDTH) {
                pstKcfInfo->astRoiInfo[k].stRoi.u32Height =
                    SAMPLE_IVE_KCF_ROI_PADDING_MIN_HEIGHT * SAMPLE_IVE_KCF_PAD_FIX_POINT / pstKcfInfo->u3q5Padding +
                    SAMPLE_IVE_KCF_PAD_VALUE_2;
            }

            k++;
            pstKcfInfo->astRoiInfo[k - 1].u32RoiId = k;
            pstKcfInfo->u32RoiNum = k;
            if (k >= SAMPLE_IVE_KCF_MAX_BBOX) {
                return;
            }
        }
    }
}

/* function : yolo detect thread entry */
static HI_VOID *SAMPLE_IVE_Yolo3_Detect(HI_VOID *pArgs)
{
    HI_S32 s32Ret;
    SAMPLE_SVP_NNIE_PARAM_S *pstParam;
    SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSwParam;
    HI_U32 u32Width, u32Height;
    VIDEO_FRAME_INFO_S stExtFrmInfo;
    HI_S32 s32VpssGrp = 0;

    pstParam = &s_stYolov3NnieParam;
    pstSwParam = &s_stYolov3SoftwareParam;

    while (HI_FALSE == s_bIveKcfStopSignal) {
        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.GetFrmMutex);
        if (CNN_PROC_START == s_stIveKcfInfo.enCnnProcStat) {
            u32Width = s_stIveKcfInfo.astFrameInfo[0].stVFrame.u32Width;
            u32Height = s_stIveKcfInfo.astFrameInfo[0].stVFrame.u32Height;
            (HI_VOID)memcpy_s(&stExtFrmInfo, sizeof(VIDEO_FRAME_INFO_S), &s_stIveKcfInfo.astFrameInfo[1],
                sizeof(VIDEO_FRAME_INFO_S));
        } else {
            SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
            continue;
        }
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
        
        s32Ret = SAMPLE_IVE_Yolo_GetRect(pstParam, pstSwParam, &stExtFrmInfo, u32Width, u32Height);
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, BASE_RELEASE, "Error(%#x),SAMPLE_SVP_NNIE_Yolo_Proc failed!\n",
            s32Ret);

        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.CnnDetectMutex);
        SAMPLE_IVE_RectToRoiInfo(&pstSwParam->stRect, u32Width, u32Height, &s_stIveKcfInfo);
        if (s_stIveKcfInfo.u32RoiNum) {
            s_stIveKcfInfo.bNewDetect = HI_TRUE;
        }
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.CnnDetectMutex);

    BASE_RELEASE:
        s32Ret = HI_MPI_VPSS_ReleaseChnFrame(s32VpssGrp, 2, &stExtFrmInfo);//改channel2,缩小通道
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed!\n", s32Ret);
        }

        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.GetFrmMutex);
        s_stIveKcfInfo.enCnnGetFrmStat = CNN_GET_FRM_END;
        s_stIveKcfInfo.enCnnProcStat = CNN_PROC_END;
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
    }
    (void)pArgs;
    return HI_NULL;
}


/* function : yolo detect thread entry */
static HI_VOID *SAMPLE_IVE_Yolo_Detect(HI_VOID *pArgs)
{
    HI_S32 s32Ret;
    SAMPLE_SVP_NNIE_PARAM_S *pstParam;
    SAMPLE_SVP_NNIE_YOLOV2_SOFTWARE_PARAM_S *pstSwParam;
    HI_U32 u32Width, u32Height;
    VIDEO_FRAME_INFO_S stExtFrmInfo;
    HI_S32 s32VpssGrp = 0;

    pstParam = &s_stYolov2NnieParam;
    pstSwParam = &s_stYolov2SoftwareParam;

    while (HI_FALSE == s_bIveKcfStopSignal) {
        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.GetFrmMutex);
        if (CNN_PROC_START == s_stIveKcfInfo.enCnnProcStat) {
            u32Width = s_stIveKcfInfo.astFrameInfo[0].stVFrame.u32Width;
            u32Height = s_stIveKcfInfo.astFrameInfo[0].stVFrame.u32Height;
            (HI_VOID)memcpy_s(&stExtFrmInfo, sizeof(VIDEO_FRAME_INFO_S), &s_stIveKcfInfo.astFrameInfo[1],
                sizeof(VIDEO_FRAME_INFO_S));
        } else {
            SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
            continue;
        }
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
        printf("VirAddr_yolo_Detect: %lld\n",stExtFrmInfo.stVFrame.u64VirAddr[0]);
        s32Ret = SAMPLE_IVE_Yolo_GetRect(pstParam, pstSwParam, &stExtFrmInfo, u32Width, u32Height);
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, BASE_RELEASE, "Error(%#x),SAMPLE_SVP_NNIE_Yolo_Proc failed!\n",
            s32Ret);

        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.CnnDetectMutex);
        SAMPLE_IVE_RectToRoiInfo(&pstSwParam->stRect, u32Width, u32Height, &s_stIveKcfInfo);
        printf("Object Num: %d\n",s_stIveKcfInfo.u32RoiNum);
        if (s_stIveKcfInfo.u32RoiNum) {
            s_stIveKcfInfo.bNewDetect = HI_TRUE;
        }
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.CnnDetectMutex);

    BASE_RELEASE:
        s32Ret = HI_MPI_VPSS_ReleaseChnFrame(s32VpssGrp, 2, &stExtFrmInfo);//改channel2,缩小通道
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed!\n", s32Ret);
        }

        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.GetFrmMutex);
        s_stIveKcfInfo.enCnnGetFrmStat = CNN_GET_FRM_END;
        s_stIveKcfInfo.enCnnProcStat = CNN_PROC_END;
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
    }
    (void)pArgs;
    return HI_NULL;
}


/* function : Rfcn detect thread entry */
static HI_VOID *SAMPLE_IVE_Rfcn_Detect(HI_VOID *pArgs)
{
    HI_S32 s32Ret;
    SAMPLE_SVP_NNIE_PARAM_S *pstParam;
    SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S *pstSwParam;
    HI_U32 u32Width, u32Height;
    VIDEO_FRAME_INFO_S stExtFrmInfo;
    HI_S32 s32VpssGrp = 0;

    pstParam = &s_stRfcnNnieParam;
    pstSwParam = &s_stRfcnSoftwareParam;

    while (HI_FALSE == s_bIveKcfStopSignal) {
        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.GetFrmMutex);
        if (CNN_PROC_START == s_stIveKcfInfo.enCnnProcStat) {
            u32Width = s_stIveKcfInfo.astFrameInfo[0].stVFrame.u32Width;
            u32Height = s_stIveKcfInfo.astFrameInfo[0].stVFrame.u32Height;
            (HI_VOID)memcpy_s(&stExtFrmInfo, sizeof(VIDEO_FRAME_INFO_S), &s_stIveKcfInfo.astFrameInfo[1],
                sizeof(VIDEO_FRAME_INFO_S));
        } else {
            SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
            continue;
        }
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);

        s32Ret = SAMPLE_IVE_Rfcn_GetRect(pstParam, pstSwParam, &stExtFrmInfo, u32Width, u32Height);
        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, BASE_RELEASE, "Error(%#x),SAMPLE_SVP_NNIE_Rfcn_Proc failed!\n",
            s32Ret);

        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.CnnDetectMutex);
        SAMPLE_IVE_RectToRoiInfo(&pstSwParam->stRect, u32Width, u32Height, &s_stIveKcfInfo);
        if (s_stIveKcfInfo.u32RoiNum) {
            s_stIveKcfInfo.bNewDetect = HI_TRUE;
        }
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.CnnDetectMutex);

    BASE_RELEASE:
        s32Ret = HI_MPI_VPSS_ReleaseChnFrame(s32VpssGrp, 1, &stExtFrmInfo);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed!\n", s32Ret);
        }

        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.GetFrmMutex);
        s_stIveKcfInfo.enCnnGetFrmStat = CNN_GET_FRM_END;
        s_stIveKcfInfo.enCnnProcStat = CNN_PROC_END;
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
    }
    (void)pArgs;
    return HI_NULL;
}

/* function : Get frame thread entry */
static HI_VOID *SAMPLE_IVE_GetFrame(HI_VOID *pArgs)
{
    VIDEO_FRAME_INFO_S astVideoFrame[SAMPLE_IVE_KCF_MAX_FRM_NUM];
    HI_S32 s32MilliSec = SAMPLE_IVE_FRM_TIMEOUT;
    HI_S32 s32Ret;

    while (HI_FALSE == s_bIveKcfStopSignal) {
        s32Ret = HI_MPI_VPSS_GetChnFrame(0, g_aicMediaInfo.vpssChn0, &astVideoFrame[0], s32MilliSec);//改通道1
        if (s32Ret != HI_SUCCESS) {
            continue;
        }
        //SAMPLE_PRT("get vpss frame success, weight:%d, height:%d\n", astVideoFrame[0].stVFrame.u32Width, astVideoFrame[0].stVFrame.u32Height);

        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.QueueMutex);
        s32Ret = SAMPLE_IVE_QueueAddNode(s_stIveKcfInfo.pstQueueHead, &astVideoFrame[0]);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),SAMPLE_IVE_QueueAddNode failed!\n", s32Ret);
            SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.QueueMutex);
            goto RELEASE0;
        }
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.QueueMutex);

        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.GetFrmMutex);
        if (CNN_GET_FRM_END == s_stIveKcfInfo.enCnnGetFrmStat) {
            s_stIveKcfInfo.enCnnGetFrmStat = CNN_GET_FRM_START;
            s32Ret = HI_MPI_VPSS_GetChnFrame(0, g_aicMediaInfo.vpssChn1, &astVideoFrame[1], s32MilliSec);//改通道2
            if (s32Ret != HI_SUCCESS) {
                SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
                continue;
            }
            (HI_VOID)memcpy_s(&s_stIveKcfInfo.astFrameInfo[0], sizeof(VIDEO_FRAME_INFO_S), &astVideoFrame[0],
                sizeof(VIDEO_FRAME_INFO_S));
            (HI_VOID)memcpy_s(&s_stIveKcfInfo.astFrameInfo[1], sizeof(VIDEO_FRAME_INFO_S), &astVideoFrame[1],
                sizeof(VIDEO_FRAME_INFO_S));
            s_stIveKcfInfo.enCnnProcStat = CNN_PROC_START;
        }
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.GetFrmMutex);
        //SAMPLE_PRT("get vpss frame success, weight:%d, height:%d\n", astVideoFrame[1].stVFrame.u32Width, astVideoFrame[1].stVFrame.u32Height);
        //printf("VirAddr_getFrame: %lld\n",s_stIveKcfInfo.astFrameInfo[1].stVFrame.u64VirAddr[0]);
        continue;

    RELEASE0:
        s32Ret = HI_MPI_VPSS_ReleaseChnFrame(0,g_aicMediaInfo.vpssChn0, &astVideoFrame[0]);//改通道1
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),HI_MPI_VPSS_ReleaseChnFrame failed,Grp(0) chn(0)!\n", s32Ret);
        }
    }
    (void)pArgs;
    return NULL;
}

static HI_FLOAT SAMPLE_IVE_KcfCalcIOU(IVE_RECT_S24Q8_S *pstRect1, IVE_RECT_S24Q8_S *pstRect2)
{
    HI_S32 s32MinX, s32MinY, s32MaxX, s32MaxY;
    HI_FLOAT fArea1, fArea2, fInterArea, fIou;
    HI_S32 s32Width, s32Height;

    s32MinX = SAMPLE_IVE_MAX(pstRect1->s24q8X / SAMPLE_IVE_KCF_ROI_FIX_POINT,
        pstRect2->s24q8X / SAMPLE_IVE_KCF_ROI_FIX_POINT);
    s32MinY = SAMPLE_IVE_MAX(pstRect1->s24q8Y / SAMPLE_IVE_KCF_ROI_FIX_POINT,
        pstRect2->s24q8Y / SAMPLE_IVE_KCF_ROI_FIX_POINT);
    s32MaxX = SAMPLE_IVE_MIN(pstRect1->s24q8X / SAMPLE_IVE_KCF_ROI_FIX_POINT + pstRect1->u32Width,
        pstRect2->s24q8X / SAMPLE_IVE_KCF_ROI_FIX_POINT + pstRect2->u32Width);
    s32MaxY = SAMPLE_IVE_MIN(pstRect1->s24q8Y / SAMPLE_IVE_KCF_ROI_FIX_POINT + pstRect1->u32Height,
        pstRect2->s24q8Y / SAMPLE_IVE_KCF_ROI_FIX_POINT + pstRect2->u32Height);

    s32Width = s32MaxX - s32MinX + 1;
    s32Height = s32MaxY - s32MinY + 1;

    s32Width = s32Width > 0 ? s32Width : 0;
    s32Height = s32Height > 0 ? s32Height : 0;

    fInterArea = (HI_FLOAT)((HI_U32)s32Width * (HI_U32)s32Height);

    fArea1 = (HI_FLOAT)(pstRect1->u32Width * pstRect1->u32Height);
    fArea2 = (pstRect2->u32Width * pstRect2->u32Height);

    fIou = fInterArea / (fArea1 + fArea2 - fInterArea);

    return fIou;
}

static HI_S32 SAMPLE_IVE_KCF_ObjIOU(IVE_ROI_INFO_S astRoiInfo[], HI_U32 u32RoiNum, IVE_KCF_BBOX_S astBbox[],
    HI_U32 u32BboxNum, IVE_ROI_INFO_S astNewRoiInfo[], HI_U32 u32MaxRoiNum, HI_U32 *pu32NewRoiNum)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_FLOAT f32NmsThr = SAMPLE_IVE_KCF_IOU_NMS_THR;
    HI_BOOL bTrackOk;
    HI_U32 u32NewRoiNum = 0;
    HI_U32 i, j;

    if (u32BboxNum == 0) {
        s32Ret =
            memcpy_s(astNewRoiInfo, sizeof(IVE_ROI_INFO_S) * u32RoiNum, astRoiInfo, sizeof(IVE_ROI_INFO_S) * u32RoiNum);
        if (s32Ret != EOK) {
            SAMPLE_PRT("Error(%#x),memcpy_s roi_info failed!\n", s32Ret);
            return HI_ERR_IVE_ILLEGAL_PARAM;
        }
        *pu32NewRoiNum = u32RoiNum;
        return s32Ret;
    }

    if (u32RoiNum == 0) {
        *pu32NewRoiNum = 0;
        return s32Ret;
    }

    for (i = 0; i < u32RoiNum; i++) {
        for (j = 0; j < u32BboxNum; j++) {
            HI_BOOL bSuppressed;
            HI_FLOAT f32Iou;

            if (astRoiInfo[i].u32RoiId == 0) {
                break;
            }
            if ((astBbox[j].stRoiInfo.u32RoiId == 0) || (HI_FALSE == astBbox[j].bTrackOk)) {
                continue;
            }

            f32Iou = SAMPLE_IVE_KcfCalcIOU(&astRoiInfo[i].stRoi, &astBbox[j].stRoiInfo.stRoi);
            bSuppressed = (HI_BOOL)(f32Iou >= f32NmsThr);

            if (bSuppressed) {
                s32Ret = HI_MPI_IVE_KCF_JudgeObjBboxTrackState(&astRoiInfo[i], &astBbox[j], &bTrackOk);
                if (s32Ret != HI_SUCCESS) {
                    SAMPLE_PRT("Error(%#x),HI_MPI_IVE_KCF_JudgeObjBboxTrackState failed!\n", s32Ret);
                    return s32Ret;
                }

                // do not update the bbox's u32RoiId
                if (bTrackOk) {
                    astBbox[j].stRoiInfo.stRoi.s24q8X = astRoiInfo[i].stRoi.s24q8X;
                    astBbox[j].stRoiInfo.stRoi.s24q8Y = astRoiInfo[i].stRoi.s24q8Y;
                    astBbox[j].stRoiInfo.stRoi.u32Width = astRoiInfo[i].stRoi.u32Width;
                    astBbox[j].stRoiInfo.stRoi.u32Height = astRoiInfo[i].stRoi.u32Height;
                    astBbox[j].bRoiRefresh = HI_TRUE;

                    astRoiInfo[i].u32RoiId = 0;
                } else {
                    astBbox[j].bTrackOk = HI_FALSE;
                }
                break;
            }
        }

        if (u32NewRoiNum == u32MaxRoiNum) {
            SAMPLE_PRT("reaching the maxRoiNum(%d), the rest roi will be cast away!\n", u32MaxRoiNum);
            *pu32NewRoiNum = u32NewRoiNum;
            return HI_SUCCESS;
        }

        // u32RoiId!=0, means it hasn't been suppressed
        if (astRoiInfo[i].u32RoiId != 0) {
            (HI_VOID)memcpy_s(&astNewRoiInfo[u32NewRoiNum++], sizeof(IVE_ROI_INFO_S), &astRoiInfo[i],
                sizeof(IVE_ROI_INFO_S));
        }
    }

    *pu32NewRoiNum = u32NewRoiNum;
    return s32Ret;
}

static void SAMPLE_IVE_FillImage(VIDEO_FRAME_INFO_S *pstFrameInfo, IVE_IMAGE_S *pstImage)
{
    pstImage->au64PhyAddr[0] = pstFrameInfo->stVFrame.u64PhyAddr[0];
    pstImage->au64PhyAddr[1] = pstFrameInfo->stVFrame.u64PhyAddr[1];
    pstImage->au32Stride[0] = pstFrameInfo->stVFrame.u32Stride[0];
    pstImage->au32Stride[1] = pstFrameInfo->stVFrame.u32Stride[1];
    pstImage->u32Width = pstFrameInfo->stVFrame.u32Width;
    pstImage->u32Height = pstFrameInfo->stVFrame.u32Height;

    if (pstFrameInfo->stVFrame.enPixelFormat == PIXEL_FORMAT_YVU_SEMIPLANAR_420) {
        pstImage->enType = IVE_IMAGE_TYPE_YUV420SP;
    } else {
    }

    return;
}

static HI_VOID SAMPLE_IVE_RectToPoint(IVE_KCF_BBOX_S astBbox[], HI_U32 u32BboxNum, HI_U32 u32BboxObjNum,
    SAMPLE_RECT_ARRAY_S *pstRect)
{
    HI_U32 i;
    HI_U32 tmp_ux, tmp_uy;
    HI_S32 tmp_sx, tmp_sy;

    pstRect->u16Num = 0;
    for (i = 0; i < u32BboxObjNum && i < u32BboxNum; i++) {
        tmp_sx = astBbox[i].stRoiInfo.stRoi.s24q8X / SAMPLE_IVE_KCF_ROI_FIX_POINT;
        tmp_sy = astBbox[i].stRoiInfo.stRoi.s24q8Y / SAMPLE_IVE_KCF_ROI_FIX_POINT;

        if (tmp_sx < 0) {
            tmp_ux = *((hi_u32 *)&tmp_sx);
            tmp_ux = tmp_ux & (~1);
            tmp_sx = *((hi_s32 *)&tmp_ux);
        }
        if (tmp_sy < 0) {
            tmp_uy = *((hi_u32 *)&tmp_sy);
            tmp_uy = tmp_uy & (~1);
            tmp_sy = *((hi_s32 *)&tmp_sy);
        }
        if (tmp_sx > 0) {
            tmp_ux = (hi_u32)tmp_sx;
            tmp_ux = tmp_ux & (~1);
            tmp_sx = tmp_ux;
        }
        if (tmp_sy > 0) {
            tmp_uy = (hi_u32)tmp_sy;
            tmp_uy = tmp_uy & (~1);
            tmp_sy = tmp_uy;
        }

        pstRect->astRect[i].astPoint[0].s32X = tmp_sx;
        pstRect->astRect[i].astPoint[0].s32Y = tmp_sy;
        if ((pstRect->astRect[i].astPoint[0].s32X < 0) || (pstRect->astRect[i].astPoint[0].s32Y < 0)) {
            pstRect->astRect[i].astPoint[0].s32X = 0;
            pstRect->astRect[i].astPoint[0].s32Y = 0;
        }
        pstRect->astRect[i].astPoint[SAMPLE_IVE_KCF_IDX_1].s32X =
            pstRect->astRect[i].astPoint[0].s32X + (astBbox[i].stRoiInfo.stRoi.u32Width & (~1));
        pstRect->astRect[i].astPoint[SAMPLE_IVE_KCF_IDX_1].s32Y = pstRect->astRect[i].astPoint[0].s32Y;
        pstRect->astRect[i].astPoint[SAMPLE_IVE_KCF_IDX_2].s32X =
            pstRect->astRect[i].astPoint[0].s32X + (astBbox[i].stRoiInfo.stRoi.u32Width & (~1));
        pstRect->astRect[i].astPoint[SAMPLE_IVE_KCF_IDX_2].s32Y =
            pstRect->astRect[i].astPoint[0].s32Y + (astBbox[i].stRoiInfo.stRoi.u32Height & (~1));
        pstRect->astRect[i].astPoint[SAMPLE_IVE_KCF_IDX_3].s32X = pstRect->astRect[i].astPoint[0].s32X;
        pstRect->astRect[i].astPoint[SAMPLE_IVE_KCF_IDX_3].s32Y =
            pstRect->astRect[i].astPoint[0].s32Y + (astBbox[i].stRoiInfo.stRoi.u32Height & (~1));

        pstRect->u16Num++;
    }
}

static HI_S32 SAMPLE_IVE_DispProcess(VIDEO_FRAME_INFO_S *pstFrameInfo, SAMPLE_RECT_ARRAY_S *pstRect)
{
    HI_S32 s32Ret;
    VO_LAYER voLayer = 0;
    VO_CHN voChn = 0;
    HI_S32 s32MilliSec = SAMPLE_IVE_FRM_TIMEOUT;

    s32Ret = SAMPLE_COMM_VGS_FillRect(pstFrameInfo, pstRect, SAMPLE_IVE_KCF_COLOR);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error(%#x),SAMPLE_COMM_VGS_FillRect failed!\n", s32Ret);
    }

    s32Ret = HI_MPI_VO_SendFrame(voLayer, voChn, pstFrameInfo, s32MilliSec);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("Error(%#x),HI_MPI_VO_SendFrame failed!\n", s32Ret);
        return s32Ret;
    }

    return s32Ret;
}

/* function : Kcf tracking and vo display thread entry */
static HI_VOID *SAMPLE_IVE_KcfTracking(HI_VOID *pArgs)
{
    IVE_KCF_BBOX_S astBbox[SAMPLE_IVE_KCF_MAX_BBOX] = {0};
    IVE_ROI_INFO_S astRoiInfo[SAMPLE_IVE_KCF_MAX_BBOX] = {0};
    IVE_ROI_INFO_S astNewRoiInfo[SAMPLE_IVE_KCF_MAX_BBOX] = {0};
    SAMPLE_RECT_ARRAY_S stRect = { 0 };
    HI_U32 u32BboxNum = 0;
    HI_U32 u32RoiNum = 0;
    HI_U32 u32MaxNewRoiNum = SAMPLE_IVE_KCF_MAX_BBOX;
    HI_U32 u32NewRoiNum = 0;
    IVE_HANDLE hIveHandle;
    HI_BOOL bInstant = HI_TRUE;
    IVE_IMAGE_S stSrc;
    SAMPLE_IVE_NODE_S *pstQueueNode = NULL;
    HI_S32 s32QueueLen;
    HI_S32 s32Ret;
    HI_BOOL bFinish = HI_FALSE;
    HI_BOOL bBlock = HI_TRUE;

    while (HI_FALSE == s_bIveKcfStopSignal) {
        SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.QueueMutex);
        s32QueueLen = SAMPLE_IVE_QueueSize(s_stIveKcfInfo.pstQueueHead);
        if (s32QueueLen <= 0) {
            SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.QueueMutex);
            continue;
        }
        pstQueueNode = SAMPLE_IVE_QueueGetNode(s_stIveKcfInfo.pstQueueHead);
        if (pstQueueNode == NULL) {
            SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.QueueMutex);
            continue;
        }
        SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.QueueMutex);
        SAMPLE_IVE_FillImage(&pstQueueNode->stFrameInfo, &stSrc);

        if (s_stIveKcfInfo.bNewDetect) {
            printf("NewDetect!");
            SAMPLE_IVE_MUTEX_LOCK(s_stIveKcfInfo.CnnDetectMutex);
            s_stIveKcfInfo.bNewDetect = HI_FALSE;
            u32RoiNum = s_stIveKcfInfo.u32RoiNum;
            s_stIveKcfInfo.u32RoiNum = 0;
            (HI_VOID)memcpy_s(astRoiInfo, sizeof(IVE_ROI_INFO_S) * u32RoiNum, s_stIveKcfInfo.astRoiInfo,
                sizeof(IVE_ROI_INFO_S) * u32RoiNum);
            SAMPLE_IVE_MUTEX_UNLOCK(s_stIveKcfInfo.CnnDetectMutex);

            s32Ret = SAMPLE_IVE_KCF_ObjIOU(astRoiInfo, u32RoiNum, astBbox, u32BboxNum, astNewRoiInfo, u32MaxNewRoiNum,
                &u32NewRoiNum);
            if (s32Ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),SAMPLE_IVE_KCF_ObjIOU failed!\n", s32Ret);
                goto FAIL;
            }

            s32Ret = HI_MPI_IVE_KCF_ObjUpdate(&s_stIveKcfInfo.stObjList, astBbox, u32BboxNum);
            if (s32Ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),HI_MPI_IVE_KCF_ObjUpdate failed!\n", s32Ret);
                goto FAIL;
            }

            s32Ret = HI_MPI_IVE_KCF_GetTrainObj(s_stIveKcfInfo.u3q5Padding, astNewRoiInfo, u32NewRoiNum,
                &s_stIveKcfInfo.stCosWinX, &s_stIveKcfInfo.stCosWinY, &s_stIveKcfInfo.stGaussPeak,
                &s_stIveKcfInfo.stObjList);
            if (s32Ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),HI_MPI_IVE_KCF_GetTrainObj failed!\n", s32Ret);
                goto FAIL;
            }
        }

        if (s_stIveKcfInfo.stObjList.u32TrackObjNum != 0 || s_stIveKcfInfo.stObjList.u32TrainObjNum != 0) {
            printf("Do KCF Process......\n");
            s32Ret = HI_MPI_IVE_KCF_Process(&hIveHandle, &stSrc, &s_stIveKcfInfo.stObjList,
                &s_stIveKcfInfo.stKcfProCtrl, bInstant);
            if (s32Ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),HI_MPI_IVE_KCF_Process failed!\n", s32Ret);
                goto FAIL;
            }

            s32Ret = HI_MPI_IVE_Query(hIveHandle, &bFinish, bBlock);
            while (s32Ret == HI_ERR_IVE_QUERY_TIMEOUT) {
                usleep(IVE_QUERY_SLEEP_TIME);
                s32Ret = HI_MPI_IVE_Query(hIveHandle, &bFinish, bBlock);
            }

            SAMPLE_CHECK_EXPR_RET(s32Ret != HI_SUCCESS, HI_FALSE, "Error(%#x),HI_MPI_IVE_Query failed!\n", s32Ret);

            s32Ret = HI_MPI_IVE_KCF_GetObjBbox(&s_stIveKcfInfo.stObjList, astBbox, &u32BboxNum,
                &s_stIveKcfInfo.stKcfBboxCtrl);
            if (s32Ret != HI_SUCCESS) {
                SAMPLE_PRT("Error(%#x),HI_MPI_IVE_KCF_GetObjBbox failed!\n", s32Ret);
            }
            SAMPLE_IVE_RectToPoint(astBbox, SAMPLE_IVE_KCF_MAX_BBOX, u32BboxNum, &stRect);
        } else {
            stRect.u16Num = 0;
        }

        s32Ret = SAMPLE_IVE_DispProcess(&pstQueueNode->stFrameInfo, &stRect);
        if (s32Ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x),SAMPLE_IVE_DispProcess failed!\n", s32Ret);
        }

    FAIL:
        (HI_VOID)HI_MPI_VPSS_ReleaseChnFrame(0, g_aicMediaInfo.vpssChn0, &pstQueueNode->stFrameInfo);//改通道1
        SAMPLE_IVE_QueueFreeNode(pstQueueNode);
    }
    (void)pArgs;
    return NULL;
}

static HI_VOID SAMPLE_IVE_KcfDeInit(SAMPLE_IVE_KCF_S *pstIveKcfInfo)
{
    SAMPLE_IVE_NODE_S *pstQueueNode = NULL;

    if (CNN_PROC_START == pstIveKcfInfo->enCnnProcStat) {
        (HI_VOID)HI_MPI_VPSS_ReleaseChnFrame(0, g_aicMediaInfo.vpssChn0, &pstIveKcfInfo->astFrameInfo[1]);//改通道2
        SAMPLE_IVE_MUTEX_LOCK(pstIveKcfInfo->GetFrmMutex);
        pstIveKcfInfo->enCnnGetFrmStat = CNN_GET_FRM_END;
        pstIveKcfInfo->enCnnProcStat = CNN_PROC_END;
        SAMPLE_IVE_MUTEX_UNLOCK(pstIveKcfInfo->GetFrmMutex);
    }

    SAMPLE_IVE_MUTEX_DESTROY(pstIveKcfInfo->QueueMutex);
    SAMPLE_IVE_MUTEX_DESTROY(pstIveKcfInfo->GetFrmMutex);
    SAMPLE_IVE_MUTEX_DESTROY(pstIveKcfInfo->CnnDetectMutex);
    (HI_VOID)HI_MPI_IVE_KCF_DestroyObjList(&pstIveKcfInfo->stObjList);

    while (!SAMPLE_IVE_QueueIsEmpty(pstIveKcfInfo->pstQueueHead)) {
        pstQueueNode = SAMPLE_IVE_QueueGetNode(pstIveKcfInfo->pstQueueHead);
        if (pstQueueNode != NULL) {
            (HI_VOID)HI_MPI_VPSS_ReleaseChnFrame(0, g_aicMediaInfo.vpssChn0, &pstQueueNode->stFrameInfo);//改通道1
            SAMPLE_IVE_QueueFreeNode(pstQueueNode);
        }
    }
    SAMPLE_IVE_QueueDestory(pstIveKcfInfo->pstQueueHead);
    IVE_MMZ_FREE(pstIveKcfInfo->stTotalMem.u64PhyAddr, pstIveKcfInfo->stTotalMem.u64VirAddr);

    return;
}

static HI_S32 SAMPLE_IVE_KcfInit(SAMPLE_IVE_KCF_S *pstIveKcfInfo)
{
    HI_S32 s32Ret = HI_SUCCESS;
    HI_U32 u32Size;
    HI_U32 u32TotalSize;
    HI_S32 s32Len;

    (HI_VOID)memset_s(pstIveKcfInfo, sizeof(SAMPLE_IVE_KCF_S), 0, sizeof(SAMPLE_IVE_KCF_S));

    s32Ret = HI_MPI_IVE_KCF_GetMemSize(SAMPLE_IVE_KCF_NODE_MAX_NUM, &u32Size);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL_0, "Error(%#x),HI_MPI_IVE_KCF_GetMemSize failed!\n", s32Ret);
    /* (HOGFeatrue + Alpha + DstBuf) + Guasspeak + CosWinX + CosWinY + TmpBuf */
    u32TotalSize = u32Size + SAMPLE_IVE_KCF_GAUSS_PEAK_TOTAL_SIZE + SAMPLE_IVE_KCF_COS_WINDOW_TOTAL_SIZE +
        SAMPLE_IVE_KCF_COS_WINDOW_TOTAL_SIZE + SAMPLE_IVE_KCF_TEMP_BUF_SIZE;
    s32Ret = SAMPLE_COMM_IVE_CreateMemInfo(&pstIveKcfInfo->stTotalMem, u32TotalSize);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL_0, "Error(%#x),SAMPLE_COMM_IVE_CreateMemInfo failed!\n", s32Ret);
    (HI_VOID)memset_s((HI_U8 *)(HI_UINTPTR_T)pstIveKcfInfo->stTotalMem.u64VirAddr, u32TotalSize, 0x0, u32TotalSize);

    pstIveKcfInfo->stListMem.u64PhyAddr = pstIveKcfInfo->stTotalMem.u64PhyAddr;
    pstIveKcfInfo->stListMem.u64VirAddr = pstIveKcfInfo->stTotalMem.u64VirAddr;
    pstIveKcfInfo->stListMem.u32Size = u32Size;

    pstIveKcfInfo->stGaussPeak.u64PhyAddr = pstIveKcfInfo->stListMem.u64PhyAddr + u32Size;
    pstIveKcfInfo->stGaussPeak.u64VirAddr = pstIveKcfInfo->stListMem.u64VirAddr + u32Size;
    pstIveKcfInfo->stGaussPeak.u32Size = SAMPLE_IVE_KCF_GAUSS_PEAK_TOTAL_SIZE;

    pstIveKcfInfo->stCosWinX.u64PhyAddr = pstIveKcfInfo->stGaussPeak.u64PhyAddr + SAMPLE_IVE_KCF_GAUSS_PEAK_TOTAL_SIZE;
    pstIveKcfInfo->stCosWinX.u64VirAddr = pstIveKcfInfo->stGaussPeak.u64VirAddr + SAMPLE_IVE_KCF_GAUSS_PEAK_TOTAL_SIZE;
    pstIveKcfInfo->stCosWinX.u32Size = SAMPLE_IVE_KCF_COS_WINDOW_TOTAL_SIZE;

    pstIveKcfInfo->stCosWinY.u64PhyAddr = pstIveKcfInfo->stCosWinX.u64PhyAddr + SAMPLE_IVE_KCF_COS_WINDOW_TOTAL_SIZE;
    pstIveKcfInfo->stCosWinY.u64VirAddr = pstIveKcfInfo->stCosWinX.u64VirAddr + SAMPLE_IVE_KCF_COS_WINDOW_TOTAL_SIZE;
    pstIveKcfInfo->stCosWinY.u32Size = SAMPLE_IVE_KCF_COS_WINDOW_TOTAL_SIZE;

    pstIveKcfInfo->stKcfProCtrl.stTmpBuf.u64PhyAddr =
        pstIveKcfInfo->stCosWinY.u64PhyAddr + SAMPLE_IVE_KCF_COS_WINDOW_TOTAL_SIZE;
    pstIveKcfInfo->stKcfProCtrl.stTmpBuf.u64VirAddr =
        pstIveKcfInfo->stCosWinY.u64VirAddr + SAMPLE_IVE_KCF_COS_WINDOW_TOTAL_SIZE;
    pstIveKcfInfo->stKcfProCtrl.stTmpBuf.u32Size = SAMPLE_IVE_KCF_TEMP_BUF_SIZE;

    pstIveKcfInfo->stKcfProCtrl.enCscMode = IVE_CSC_MODE_VIDEO_BT709_YUV2RGB;
    pstIveKcfInfo->stKcfProCtrl.u1q15InterFactor = SAMPLE_IVE_KCF_INTER_FACTOR;
    pstIveKcfInfo->stKcfProCtrl.u0q16Lamda = SAMPLE_IVE_KCF_LAMDA;
    pstIveKcfInfo->stKcfProCtrl.u0q8Sigma = SAMPLE_IVE_KCF_SIGMA;
    pstIveKcfInfo->stKcfProCtrl.u4q12TrancAlfa = SAMPLE_IVE_KCF_TRANC_ALFA;
    pstIveKcfInfo->stKcfProCtrl.u8RespThr = SAMPLE_IVE_KCF_RESP_THR;

    pstIveKcfInfo->u3q5Padding = SAMPLE_IVE_KCF_PAD_VALUE_48;

    pstIveKcfInfo->stKcfBboxCtrl.u32MaxBboxNum = SAMPLE_IVE_KCF_NODE_MAX_NUM;
    pstIveKcfInfo->stKcfBboxCtrl.s32RespThr = 0;

    s32Len = SAMPLE_IVE_QUEUE_LEN;
    pstIveKcfInfo->pstQueueHead = SAMPLE_IVE_QueueCreate(s32Len);
    SAMPLE_CHECK_EXPR_GOTO(pstIveKcfInfo->pstQueueHead == NULL, FAIL_1, "Error,SAMPLE_IVE_QueueCreate failed!\n");

    s32Ret =
        HI_MPI_IVE_KCF_CreateObjList(&pstIveKcfInfo->stListMem, SAMPLE_IVE_KCF_NODE_MAX_NUM, &pstIveKcfInfo->stObjList);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL_2, "Error(%#x),HI_MPI_IVE_KCF_CreateObjList failed!\n", s32Ret);

    s32Ret = HI_MPI_IVE_KCF_CreateGaussPeak(pstIveKcfInfo->u3q5Padding, &pstIveKcfInfo->stGaussPeak);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL_3, "Error(%#x),HI_MPI_IVE_KCF_CreateGaussPeak failed!\n", s32Ret);

    s32Ret = HI_MPI_IVE_KCF_CreateCosWin(&pstIveKcfInfo->stCosWinX, &pstIveKcfInfo->stCosWinY);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, FAIL_3, "Error(%#x),HI_MPI_IVE_KCF_CreateCosWin failed!\n", s32Ret);

    pstIveKcfInfo->enCnnGetFrmStat = CNN_GET_FRM_END;
    pstIveKcfInfo->enCnnProcStat = CNN_PROC_END;
    pstIveKcfInfo->bFirstDetect = HI_FALSE;
    SAMPLE_IVE_MUTEX_INIT_LOCK(pstIveKcfInfo->CnnDetectMutex);
    SAMPLE_IVE_MUTEX_INIT_LOCK(pstIveKcfInfo->GetFrmMutex);
    SAMPLE_IVE_MUTEX_INIT_LOCK(pstIveKcfInfo->QueueMutex);

    return s32Ret;

FAIL_3:
    (HI_VOID)HI_MPI_IVE_KCF_DestroyObjList(&pstIveKcfInfo->stObjList);
FAIL_2:
    SAMPLE_IVE_QueueDestory(pstIveKcfInfo->pstQueueHead);
FAIL_1:
    IVE_MMZ_FREE(pstIveKcfInfo->stTotalMem.u64PhyAddr, pstIveKcfInfo->stTotalMem.u64VirAddr);
FAIL_0:
    return s32Ret;
}

static HI_VOID SAMPLE_IVE_KCF_Stop(HI_VOID)
{
    VI_PIPE ViPipe = 0;
    VI_CHN ViChn = 0;
    VPSS_GRP VpssGrp = 0;
    HI_BOOL            abChnEnable[VPSS_MAX_PHY_CHN_NUM] = {1, 1, 0};

    s_bIveKcfStopSignal = HI_TRUE;
    if (s_IveGetFrmThread != 0) {
        pthread_join(s_IveGetFrmThread, NULL);
        s_IveGetFrmThread = 0;
    }
    if (s_IveTrackThread != 0) {
        pthread_join(s_IveTrackThread, NULL);
        s_IveTrackThread = 0;
    }

    if (s_IveDetectThread != 0) {
        pthread_join(s_IveDetectThread, NULL);
        s_IveDetectThread = 0;
    }

    SAMPLE_IVE_RfcnDeinit(&s_stRfcnNnieParam, &s_stRfcnSoftwareParam, &s_stRfcnModel);
    (HI_VOID)memset_s(&s_stRfcnNnieParam, sizeof(SAMPLE_SVP_NNIE_PARAM_S), 0, sizeof(SAMPLE_SVP_NNIE_PARAM_S));
    (HI_VOID)memset_s(&s_stRfcnSoftwareParam, sizeof(SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S), 0,
        sizeof(SAMPLE_SVP_NNIE_RFCN_SOFTWARE_PARAM_S));
    (HI_VOID)memset_s(&s_stRfcnModel, sizeof(SAMPLE_SVP_NNIE_MODEL_S), 0, sizeof(SAMPLE_SVP_NNIE_MODEL_S));
    SAMPLE_IVE_KcfDeInit(&s_stIveKcfInfo);

    SAMPLE_COMM_VO_StopVO(&s_stVoConfig);
    SAMPLE_COMM_VI_UnBind_VPSS(ViPipe, ViChn, VpssGrp);
    SAMPLE_COMM_VPSS_Stop(VpssGrp, abChnEnable);
    SAMPLE_COMM_VI_StopVi(&s_stViConfig);
    SAMPLE_COMM_SYS_Exit();
    printf("\033[0;31mprogram termination abnormally!\033[0;39m\n");
}
static HI_S32 SAMPLE_IVE_KCF_Pause(HI_VOID)
{
    printf("---------------press Enter key to exit!---------------\n");
    if (s_bIveKcfStopSignal == HI_TRUE) {
        SAMPLE_IVE_KCF_Stop();
        return HI_FAILURE;
    }
    (HI_VOID)getchar();
    if (s_bIveKcfStopSignal == HI_TRUE) {
        SAMPLE_IVE_KCF_Stop();
        return HI_FAILURE;
    }
    return HI_SUCCESS;
}

/* function : Rfcn + Kcf  detecting and tracking car. */
void SAMPLE_IVE_Kcf(void)
{
    //HI_CHAR *pcModelName = "./data/input/kcf/inst_rfcn_resnet50_cycle_352x288.wk";
    HI_CHAR *pcModelName = "/userdata/models/hand_classify/drone_detect.wk";
    SAMPLE_SVP_NNIE_CFG_S stNnieCfg = { 0 };
    HI_S32 s32Ret = HI_SUCCESS;
    HI_S32 s32ViCnt = 1;
    VI_DEV ViDev = 0;
    VI_PIPE ViPipe = 0;
    VI_CHN ViChn = 0;
    HI_S32 s32WorkSnsId = 0;

    SIZE_S astSize[SAMPLE_IVE_KCF_MAX_PIC_SIZE];
    VB_CONFIG_S stVbConf;
    PIC_SIZE_E enPicSize;
    PIC_SIZE_E enPicSize1;
    HI_U32 u32BlkSize;

    WDR_MODE_E enWDRMode = WDR_MODE_NONE;
    DYNAMIC_RANGE_E enDynamicRange = DYNAMIC_RANGE_SDR8;
    PIXEL_FORMAT_E enPixFormat = PIXEL_FORMAT_YVU_SEMIPLANAR_420;
    VIDEO_FORMAT_E enVideoFormat = VIDEO_FORMAT_LINEAR;
    COMPRESS_MODE_E enCompressMode = COMPRESS_MODE_NONE;
    VI_VPSS_MODE_E enMastPipeMode = VI_ONLINE_VPSS_OFFLINE;

    VPSS_GRP VpssGrp = 0;
    VPSS_GRP_ATTR_S stVpssGrpAttr;
    HI_BOOL            abChnEnable[VPSS_MAX_PHY_CHN_NUM] = {0};
    VPSS_CHN_ATTR_S astVpssChnAttr[VPSS_MAX_PHY_CHN_NUM];
    HI_U32 i;
    HI_S32 fd; //add fd

    // /* step 1: init vi vpss vo */
    // SAMPLE_COMM_VI_GetSensorInfo(&s_stViConfig);

    // s_stViConfig.s32WorkingViNum = s32ViCnt;
    // s_stViConfig.as32WorkingViId[0] = 0;
    // s_stViConfig.astViInfo[s32WorkSnsId].stSnsInfo.MipiDev = ViDev;
    // s_stViConfig.astViInfo[s32WorkSnsId].stSnsInfo.s32BusId = 0;
    // s_stViConfig.astViInfo[s32WorkSnsId].stDevInfo.ViDev = ViDev;
    // s_stViConfig.astViInfo[s32WorkSnsId].stDevInfo.enWDRMode = enWDRMode;
    // s_stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.enMastPipeMode = enMastPipeMode;
    // s_stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[SAMPLE_IVE_KCF_IDX_0] = ViPipe;
    // s_stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[SAMPLE_IVE_KCF_IDX_1] = -1;
    // s_stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[SAMPLE_IVE_KCF_IDX_2] = -1;
    // s_stViConfig.astViInfo[s32WorkSnsId].stPipeInfo.aPipe[SAMPLE_IVE_KCF_IDX_3] = -1;
    // s_stViConfig.astViInfo[s32WorkSnsId].stChnInfo.ViChn = ViChn;
    // s_stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enPixFormat = enPixFormat;
    // s_stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enDynamicRange = enDynamicRange;
    // s_stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enVideoFormat = enVideoFormat;
    // s_stViConfig.astViInfo[s32WorkSnsId].stChnInfo.enCompressMode = enCompressMode;

    // /* get picture size */
    // s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(s_stViConfig.astViInfo[s32WorkSnsId].stSnsInfo.enSnsType, &enPicSize);
    // if (s32Ret != HI_SUCCESS) {
    //     SAMPLE_PRT("get picture size by sensor failed!\n");
    //     return;
    // }
    // printf("Get VI enPicSize: %d\n",enPicSize);

    // s32Ret = SAMPLE_COMM_SYS_GetPicSize(enPicSize, &astSize[SAMPLE_IVE_KCF_IDX_0]);
    // if (s32Ret != HI_SUCCESS) {
    //     SAMPLE_PRT("get picture size failed!\n");
    //     return;
    // }
    // SAMPLE_PRT("AIC: snsMaxSize=%ux%u\n", astSize[SAMPLE_IVE_KCF_IDX_0].u32Width, astSize[SAMPLE_IVE_KCF_IDX_0].u32Height);
    
    
    // enPicSize1 = enPicSize;
    // enPicSize = PIC_1080P;
    // //enPicSize = PIC_D1_MIPI;
    // s32Ret = SAMPLE_COMM_SYS_GetPicSize(enPicSize, &astSize[SAMPLE_IVE_KCF_IDX_1]);
    // if (s32Ret != HI_SUCCESS) {
    //     SAMPLE_PRT("get picture size failed!\n");
    //     return;
    // }

    // // enPicSize = PIC_CIF;
    // // s32Ret = SAMPLE_COMM_SYS_GetPicSize(enPicSize, &astSize[SAMPLE_IVE_KCF_IDX_2]);
    // // if (s32Ret != HI_SUCCESS) {
    // //     SAMPLE_PRT("get picture size failed!\n");
    // //     return;
    // // }

    // /* config vb */
    // (HI_VOID)memset_s(&stVbConf, sizeof(VB_CONFIG_S), 0, sizeof(VB_CONFIG_S));
    // stVbConf.u32MaxPoolCnt = SAMPLE_IVE_KCF_MAX_POOL_CNT;

    // u32BlkSize = COMMON_GetPicBufferSize(astSize[0].u32Width, astSize[0].u32Height, SAMPLE_PIXEL_FORMAT,
    //     DATA_BITWIDTH_8, COMPRESS_MODE_NONE, DEFAULT_ALIGN);
    // stVbConf.astCommPool[0].u64BlkSize = u32BlkSize;
    // stVbConf.astCommPool[0].u32BlkCnt = SAMPLE_IVE_KCF_BLK_CNT_10;

    // u32BlkSize = VI_GetRawBufferSize(astSize[0].u32Width, astSize[0].u32Height, PIXEL_FORMAT_RGB_BAYER_16BPP,
    //     COMPRESS_MODE_NONE, DEFAULT_ALIGN);
    // stVbConf.astCommPool[SAMPLE_IVE_KCF_IDX_1].u64BlkSize = u32BlkSize;
    // stVbConf.astCommPool[SAMPLE_IVE_KCF_IDX_1].u32BlkCnt = SAMPLE_IVE_KCF_BLK_CNT_4;//4

    // u32BlkSize = COMMON_GetPicBufferSize(astSize[SAMPLE_IVE_KCF_IDX_1].u32Width,
    //     astSize[SAMPLE_IVE_KCF_IDX_1].u32Height, SAMPLE_PIXEL_FORMAT, DATA_BITWIDTH_8, COMPRESS_MODE_NONE,
    //     DEFAULT_ALIGN);
    // stVbConf.astCommPool[SAMPLE_IVE_KCF_IDX_2].u64BlkSize = u32BlkSize;
    // stVbConf.astCommPool[SAMPLE_IVE_KCF_IDX_2].u32BlkCnt = SAMPLE_IVE_KCF_BLK_CNT_10;

    // // u32BlkSize = COMMON_GetPicBufferSize(astSize[SAMPLE_IVE_KCF_IDX_2].u32Width,
    // //     astSize[SAMPLE_IVE_KCF_IDX_2].u32Height, SAMPLE_PIXEL_FORMAT, DATA_BITWIDTH_8, COMPRESS_MODE_NONE,
    // //     DEFAULT_ALIGN);
    // // stVbConf.astCommPool[SAMPLE_IVE_KCF_IDX_3].u64BlkSize = u32BlkSize;
    // // stVbConf.astCommPool[SAMPLE_IVE_KCF_IDX_3].u32BlkCnt = SAMPLE_IVE_KCF_BLK_CNT_10;

    // s32Ret = SAMPLE_COMM_SYS_Init(&stVbConf);
    // if (s32Ret != HI_SUCCESS) {
    //     SAMPLE_PRT("system init failed with %d!\n", s32Ret);
    //     return;
    // }

    // /* start vi */
    // s32Ret = SAMPLE_COMM_VI_StartVi(&s_stViConfig);
    // SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_0, "Error(%#x),SAMPLE_COMM_VI_StartVi failed!\n", s32Ret);

    // /* config vpss */
    // (HI_VOID)memset_s(&stVpssGrpAttr, sizeof(VPSS_GRP_ATTR_S), 0, sizeof(VPSS_GRP_ATTR_S));
    // stVpssGrpAttr.stFrameRate.s32SrcFrameRate = -1;
    // stVpssGrpAttr.stFrameRate.s32DstFrameRate = -1;
    // stVpssGrpAttr.enDynamicRange = DYNAMIC_RANGE_SDR8;
    // stVpssGrpAttr.enPixelFormat = enPixFormat;
    // stVpssGrpAttr.u32MaxW = astSize[0].u32Width;
    // stVpssGrpAttr.u32MaxH = astSize[0].u32Height;
    // stVpssGrpAttr.bNrEn = HI_FALSE;
    // stVpssGrpAttr.stNrAttr.enCompressMode = COMPRESS_MODE_NONE;
    // stVpssGrpAttr.stNrAttr.enNrMotionMode = NR_MOTION_MODE_NORMAL;

    // for (i = 1; i < SAMPLE_IVE_KCF_VPSS_MAX_CHN; i++) {//i改为从1开始，跳过通道0
    //     astVpssChnAttr[i].u32Width = astSize[i].u32Width;//i+1
    //     astVpssChnAttr[i].u32Height = astSize[i].u32Height;//i+1
    //     astVpssChnAttr[i].enChnMode = VPSS_CHN_MODE_USER;
    //     astVpssChnAttr[i].enCompressMode = enCompressMode;
    //     astVpssChnAttr[i].enDynamicRange = enDynamicRange;
    //     astVpssChnAttr[i].enVideoFormat = enVideoFormat;
    //     astVpssChnAttr[i].enPixelFormat = enPixFormat;
    //     astVpssChnAttr[i].stFrameRate.s32SrcFrameRate = -1;
    //     astVpssChnAttr[i].stFrameRate.s32DstFrameRate = -1;
    //     astVpssChnAttr[i].u32Depth = 2;//1;
    //     astVpssChnAttr[i].bMirror = HI_FALSE;
    //     astVpssChnAttr[i].bFlip = HI_FALSE;
    //     astVpssChnAttr[i].stAspectRatio.enMode = ASPECT_RATIO_NONE;

    //     abChnEnable[i] = HI_TRUE;
    // }
    // /* start vpss */
    // s32Ret = SAMPLE_COMM_VPSS_Start(VpssGrp, abChnEnable, &stVpssGrpAttr, astVpssChnAttr);
    // SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_1, "Error(%#x),SAMPLE_COMM_VPSS_Start failed!\n", s32Ret);

    // /* vi bind vpss */
    // s32Ret = SAMPLE_COMM_VI_Bind_VPSS(ViPipe, ViChn, VpssGrp);
    // SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_2, "Error(%#x),SAMPLE_COMM_VI_Bind_VPSS failed!\n", s32Ret);

    // /* config vo */ 
    // // 这里是用HDMI作为VO通道
    // // SAMPLE_COMM_VO_GetDefConfig(&s_stVoConfig);
    // // s_stVoConfig.enDstDynamicRange = enDynamicRange;
    // // s_stVoConfig.enVoIntfType = VO_INTF_HDMI;
    // // s_stVoConfig.enPicSize = PIC_1080P;

    // /* start vo */
    // // s32Ret = SAMPLE_COMM_VO_StartVO(&s_stVoConfig);
    // // SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_3, "Error(%#x),SAMPLE_COMM_VO_StartVO failed!\n", s32Ret);

    // // (HI_VOID)memset_s(&s_stRfcnModel, sizeof(s_stRfcnModel), 0, sizeof(s_stRfcnModel));
    // // (HI_VOID)memset_s(&s_stRfcnNnieParam, sizeof(s_stRfcnNnieParam), 0, sizeof(s_stRfcnNnieParam));
    // // (HI_VOID)memset_s(&s_stRfcnSoftwareParam, sizeof(s_stRfcnSoftwareParam), 0, sizeof(s_stRfcnSoftwareParam));



    // /*
    //  * 设置VO至MIPI通路，获取MIPI设备
    //  * Set VO config to MIPI, get MIPI device
    //  */
    // s32Ret = SAMPLE_VO_CONFIG_MIPI(&fd);
    // SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_0, "CONFIG MIPI FAIL.s32Ret:0x%x\n", s32Ret);


    // /*
    //  * 配置VO参数
    //  * Config VO parameter
    //  */
    // SAMPLE_COMM_VO_GetDefConfig(&s_stVoConfig);
    // s_stVoConfig.enDstDynamicRange = DYNAMIC_RANGE_SDR8;

    // s_stVoConfig.enVoIntfType = VO_INTF_MIPI; /* set VO int type */
    // s_stVoConfig.enIntfSync = VO_OUTPUT_USER; /* set VO output information */

    // s_stVoConfig.enPicSize = PIC_1080P;//PIC_CIF;//PIC_1080P;

    // /*
    //  * 启动VO到MIPI lcd通路
    //  * Start VO to MIPI lcd
    //  */
    // s32Ret = SampleCommVoStartMipi(&s_stVoConfig);
    // SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_7, "start vo FAIL. s32Ret: 0x%x\n", s32Ret);

    /*
     * 配置VI参数
     * Config VI parameter
     */
    ViPramCfg();

    /*
     * 通过Sensor型号获取enPicSize
     * Obtain enPicSize through the Sensor type
     */
    s32Ret = SAMPLE_COMM_VI_GetSizeBySensor(g_aicMediaInfo.viCfg.astViInfo[0].stSnsInfo.enSnsType,
        &g_aicMediaInfo.enPicSize);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("get picture size by sensor failed!\n");
        return;
    }

    /*
     * 根据enPicSize，得到图片的宽高
     * Get picture size(w*h), according enPicSize
     */
    s32Ret = SAMPLE_COMM_SYS_GetPicSize(g_aicMediaInfo.enPicSize, &g_aicMediaInfo.stSize);
    SAMPLE_PRT("AIC: snsMaxSize=%ux%u\n", g_aicMediaInfo.stSize.u32Width, g_aicMediaInfo.stSize.u32Height);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("get picture size failed!\n");
        return;
    }

    /*
     * 配置VB参数
     * Config VB parameter
     */
    StVbParamCfg(&g_aicMediaInfo.vbCfg);

    /*
     * 视频缓存池初始化以及MPI系统初始化
     * VB init & MPI system init
     */
    s32Ret = SAMPLE_COMM_SYS_Init(&g_aicMediaInfo.vbCfg);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_PRT("system init failed with %d!\n", s32Ret);
        return;
    }

    /*
     * 设置VO至MIPI通路，获取MIPI设备
     * Set VO config to MIPI, get MIPI device
     */
    s32Ret = SAMPLE_VO_CONFIG_MIPI(&fd);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT, "CONFIG MIPI FAIL.s32Ret:0x%x\n", s32Ret);

    /*
     * 配置VPSS参数
     * Config VPSS parameter
     */
    VpssParamCfg();
    s32Ret = ViVpssCreate(&g_aicMediaInfo.viSess, &g_aicMediaInfo.viCfg, &g_aicMediaInfo.vpssCfg);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT1, "ViVpss Sess create FAIL, ret=%#x\n", s32Ret);
    g_aicMediaInfo.vpssGrp = AIC_VPSS_GRP;
    g_aicMediaInfo.vpssChn0 = AIC_VPSS_ZIN_CHN;
    g_aicMediaInfo.vpssChn1 = AIC_VPSS_ZOUT_CHN;

    /*
     * 配置VO参数
     * Config VO parameter
     */
    StVoParamCfg(&g_aicMediaInfo.voCfg);

    /*
     * 启动VO到MIPI lcd通路
     * Start VO to MIPI lcd
     */
    s32Ret = SampleCommVoStartMipi(&g_aicMediaInfo.voCfg);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, EXIT1, "start vo FAIL. s32Ret: 0x%x\n", s32Ret);

    if (s32Ret == HI_SUCCESS){
        printf("---------------------VO success-------------------\n");
    }

    /* step 2: init Kcf param */
    s32Ret = SAMPLE_IVE_KcfInit(&s_stIveKcfInfo);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_4, "Error(%#x),SAMPLE_IVE_KcfInit failed!\n", s32Ret);
    /* step 3: init NNIE param */
    stNnieCfg.pszPic = NULL;
    stNnieCfg.u32MaxInputNum = 1; // max input image num in each batch
    stNnieCfg.u32MaxRoiNum = SAMPLE_IVE_KCF_RPN_MAX_ROI_NUM;
    stNnieCfg.aenNnieCoreId[SAMPLE_IVE_KCF_IDX_0] = SVP_NNIE_ID_0; // set NNIE core for 0-th Seg
    stNnieCfg.aenNnieCoreId[SAMPLE_IVE_KCF_IDX_1] = SVP_NNIE_ID_0; // set NNIE core for 1-th Seg
    stNnieCfg.aenNnieCoreId[SAMPLE_IVE_KCF_IDX_2] = SVP_NNIE_ID_0; // set NNIE core for 2-th Seg

    // s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel(pcModelName, &s_stRfcnModel);
    // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_5, SAMPLE_SVP_ERR_LEVEL_ERROR,
    //     "Error,SAMPLE_COMM_SVP_NNIE_LoadModel failed!\n");

    // /* apcRpnDataLayerName is used to set RPN data layer name
    //   and search RPN input data,if user has changed network struct, please
    //   make sure the data layer names are correct */
    // s_stRfcnNnieParam.pstModel = &s_stRfcnModel.stModel;
    // s_stRfcnSoftwareParam.apcRpnDataLayerName[SAMPLE_IVE_KCF_IDX_0] = "rpn_cls_score";
    // s_stRfcnSoftwareParam.apcRpnDataLayerName[SAMPLE_IVE_KCF_IDX_1] = "rpn_bbox_pred";
    // s32Ret = SAMPLE_IVE_Rfcn_ParamInit(&stNnieCfg, &s_stRfcnNnieParam, &s_stRfcnSoftwareParam);
    // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, END_6, SAMPLE_SVP_ERR_LEVEL_ERROR,
    //     "Error,SAMPLE_SVP_NNIE_Rfcn_ParamInit failed!\n");
    
    // if (s32Ret == HI_SUCCESS){
    //     printf("---------------------model success-------------------\n");
    // }

    
    //初始化YOLO网络
    const HI_U32 u32PicNum = 1;
    // HI_FLOAT f32PrintResultThresh = 0.0f;
    // HI_S32 s32Ret = HI_SUCCESS;
    // SAMPLE_SVP_NNIE_CFG_S stNnieCfg = { 0 };
    /* Set configuration parameter */
    // f32PrintResultThresh = 0.8f;
    stNnieCfg.u32MaxRoiNum = 0;
    //stNnieCfg.aenNnieCoreId[0] = SVP_NNIE_ID_0; // set NNIE core
    g_stop_signal = HI_FALSE;

    // /* Yolov3 Load model */
    // SAMPLE_SVP_TRACE_INFO("Yolov3 Load model!\n");
    // s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel(pcModelName, &s_stYolov3Model);
    // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
    //     "Error,SAMPLE_COMM_SVP_NNIE_LoadModel failed!\n");

    // /* Yolov3 parameter initialization */
    // /* Yolov3 software parameters are set in SAMPLE_SVP_NNIE_Yolov3_SoftwareInit,
    //   if user has changed net struct, please make sure the parameter settings in
    //   SAMPLE_SVP_NNIE_Yolov3_SoftwareInit function are correct */
    // SAMPLE_SVP_TRACE_INFO("Yolov3 parameter initialization!\n");
    // if (g_stop_signal == HI_TRUE) {
    //     SAMPLE_SVP_NNIE_Yolov3_Stop();
    //     return;
    // }
    // s_stYolov3NnieParam.pstModel = &s_stYolov3Model.stModel;
    // s32Ret = SAMPLE_SVP_NNIE_Yolov3_ParamInit(&stNnieCfg, &s_stYolov3NnieParam, &s_stYolov3SoftwareParam);
    // SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV3_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
    //     "Error,SAMPLE_SVP_NNIE_Yolov3_ParamInit failed!\n");



    /* Yolov2 Load model */
    SAMPLE_SVP_TRACE_INFO("Yolov2 Load model!\n");
    s32Ret = SAMPLE_COMM_SVP_NNIE_LoadModel(pcModelName, &s_stYolov2Model);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_COMM_SVP_NNIE_LoadModel failed!\n");

    /* Yolov2 parameter initialization */
    /* Yolov2 software parameters are set in SAMPLE_SVP_NNIE_Yolov2_SoftwareInit,
      if user has changed net struct, please make sure the parameter settings in
      SAMPLE_SVP_NNIE_Yolov2_SoftwareInit function are correct */
    SAMPLE_SVP_TRACE_INFO("Yolov2 parameter initialization!\n");
    if (g_stop_signal == HI_TRUE) {
        SAMPLE_SVP_NNIE_Yolov2_Stop();
        return;
    }
    s_stYolov2NnieParam.pstModel = &s_stYolov2Model.stModel;
    s32Ret = SAMPLE_SVP_NNIE_Yolov2_ParamInit(&stNnieCfg, &s_stYolov2NnieParam, &s_stYolov2SoftwareParam);
    SAMPLE_SVP_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, YOLOV2_FAIL_0, SAMPLE_SVP_ERR_LEVEL_ERROR,
        "Error,SAMPLE_SVP_NNIE_Yolov2_ParamInit failed!\n");



    if (s32Ret == HI_SUCCESS){
        printf("---------------------model success-------------------\n");
    }
    

    s_bIveKcfStopSignal = HI_FALSE;

    /* step 4: Create work thread */
    prctl(PR_SET_NAME, "GetFrame", 0, 0, 0);
    pthread_create(&s_IveGetFrmThread, 0, SAMPLE_IVE_GetFrame, NULL);

    prctl(PR_SET_NAME, "KcfTracking", 0, 0, 0);
    pthread_create(&s_IveTrackThread, 0, SAMPLE_IVE_KcfTracking, NULL);

    prctl(PR_SET_NAME, "NNIEDetect", 0, 0, 0);
    pthread_create(&s_IveDetectThread, 0, SAMPLE_IVE_Yolo_Detect, NULL);

    s32Ret = SAMPLE_IVE_KCF_Pause();
    SAMPLE_SVP_CHECK_EXPR_RET_VOID(s32Ret != HI_SUCCESS, SAMPLE_SVP_ERR_LEVEL_ERROR, "pause failed!\n");

    s_bIveKcfStopSignal = HI_TRUE;

    pthread_join(s_IveGetFrmThread, NULL);
    s_IveGetFrmThread = 0;

    pthread_join(s_IveTrackThread, NULL);
    s_IveTrackThread = 0;

    pthread_join(s_IveDetectThread, NULL);
    s_IveDetectThread = 0;

    SAMPLE_VO_DISABLE_MIPITx(fd);
    SampleCloseMipiTxFd(fd);
    system("echo 0 > /sys/class/gpio/gpio55/value");

//add END_7
END_7:
    SAMPLE_COMM_VPSS_Stop(VpssGrp, abChnEnable);
    SAMPLE_COMM_VI_UnBind_VPSS(s_stViConfig.astViInfo[0].stPipeInfo.aPipe[0],
        s_stViConfig.astViInfo[0].stChnInfo.ViChn, VpssGrp);
    SAMPLE_COMM_VI_StopVi(&s_stViConfig);
END_6:
    SAMPLE_IVE_RfcnDeinit(&s_stRfcnNnieParam, &s_stRfcnSoftwareParam, &s_stRfcnModel);
END_5:
    SAMPLE_IVE_KcfDeInit(&s_stIveKcfInfo);
END_4:
    SAMPLE_COMM_VO_StopVO(&s_stVoConfig);
END_3:
    SAMPLE_COMM_VI_UnBind_VPSS(ViPipe, ViChn, VpssGrp);
END_2:
    SAMPLE_COMM_VPSS_Stop(VpssGrp, abChnEnable);
END_1:
    SAMPLE_COMM_VI_StopVi(&s_stViConfig);
END_0:
    SAMPLE_COMM_SYS_Exit();
YOLOV3_FAIL_0:
    SAMPLE_SVP_NNIE_Yolov3_Deinit(&s_stYolov3NnieParam, &s_stYolov3SoftwareParam, &s_stYolov3Model);
    SAMPLE_COMM_SVP_CheckSysExit();
YOLOV2_FAIL_0:
    SAMPLE_SVP_NNIE_Yolov2_Deinit(&s_stYolov2NnieParam, &s_stYolov2SoftwareParam, &s_stYolov2Model);
    SAMPLE_COMM_SVP_CheckSysExit();
EXIT2:
    SAMPLE_COMM_VO_StopVO(&g_aicMediaInfo.voCfg);
EXIT1:
    VpssStop(&g_aicMediaInfo.vpssCfg);
    SAMPLE_COMM_VI_UnBind_VPSS(g_aicMediaInfo.viCfg.astViInfo[0].stPipeInfo.aPipe[0],
        g_aicMediaInfo.viCfg.astViInfo[0].stChnInfo.ViChn, g_aicMediaInfo.vpssGrp);
    ViStop(&g_aicMediaInfo.viCfg);
    free(g_aicMediaInfo.viSess);
EXIT:
    SAMPLE_COMM_SYS_Exit();

    return;
}

void SAMPLE_IVE_Kcf_HandleSig(void)
{
    s_bIveKcfStopSignal = HI_TRUE;
}
