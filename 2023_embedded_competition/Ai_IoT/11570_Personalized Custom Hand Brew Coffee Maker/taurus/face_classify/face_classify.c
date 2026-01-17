#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "yolov2_hand_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"
#include "audio_aac_adp.h"
#include "audio_dl_adp.h"
#include "audio_test.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define HAND_FRM_WIDTH     640
#define HAND_FRM_HEIGHT    384
#define DETECT_OBJ_MAX     32
#define RET_NUM_MAX        4
#define DRAW_RETC_THICK    2    // Draw the width of the line
#define WIDTH_LIMIT        32
#define HEIGHT_LIMIT       32
#define IMAGE_WIDTH        224//224//256  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224//224//256
#define MODEL_FILE_GESTURE              "/userdata/models/face_detect/my_gender_7.17.wk" // darknet framework wk model for gender
#define MODEL_FILE_GESTURE_SPECIALLY    "/userdata/models/face_detect/resnet18_7.12_inst.wk"
/*audio init define*/
#define AACLC_SAMPLES_PER_FRAME     1024
static PAYLOAD_TYPE_E gs_enPayloadType = PT_AAC;
static HI_BOOL g_sample_audio_exit = HI_FALSE;

static int biggestBoxIndex;
static IVE_IMAGE_S img;
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
static RectBox boxs[DETECT_OBJ_MAX] = {0};
static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};
static RectBox cnnBoxs[DETECT_OBJ_MAX] = {0}; // Store the results of the classification network
static RecogNumInfo numInfo[RET_NUM_MAX] = {0};
static IVE_IMAGE_S imgIn;
static IVE_IMAGE_S imgDst;
static VIDEO_FRAME_INFO_S frmIn;
static VIDEO_FRAME_INFO_S frmDst;
int uartFd = 0;
int num_per1=0;
int num_per2=0;
int sum=0;
int Clas=0;
int JUDGe=0;

HI_S32 s32Ret,s32AoChnCnt,s32AiChnCnt;
const AO_CHN AoChn = 0;
const AO_CHN AiChn = 0;
const ADEC_CHN AdChn = 0;
AIO_ATTR_S stAioAttr;
AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;
AUDIO_DEV AiDev = SAMPLE_AUDIO_INNER_AI_DEV;

HI_S32 s32Ret;

FILE *pfd = NULL;
static HI_BOOL gs_bAioReSample = HI_FALSE;
static AUDIO_SAMPLE_RATE_E g_in_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
static AUDIO_SAMPLE_RATE_E g_out_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
/*
*声音处理部分
*/
#define SAMPLE_DBG(s32Ret)                                                          \
    do {                                                                            \
        printf("s32Ret = %#x, fuc:%s, line:%d\n", s32Ret, __FUNCTION__, __LINE__);  \
    } while (0)

static hi_void sample_audio_adec_ao_init_param(AIO_ATTR_S *attr)
{
    attr->enSamplerate = AUDIO_SAMPLE_RATE_48000;
    attr->u32FrmNum = FPS_30;
    attr->enBitwidth = AUDIO_BIT_WIDTH_16;
    attr->enWorkmode = AIO_MODE_I2S_MASTER;
    attr->enSoundmode = AUDIO_SOUND_MODE_MONO; // AUDIO_SOUND_MODE_STEREO;
    attr->u32ChnCnt = 1; /* 2: chn num */
    attr->u32ClkSel = 1;
    attr->enI2sType = AIO_I2STYPE_INNERCODEC;
    attr->u32PtNumPerFrm = AACLC_SAMPLES_PER_FRAME;
    attr->u32EXFlag = 0;

    gs_bAioReSample = HI_FALSE;
    g_in_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
    g_out_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
}

static char *SAMPLE_AUDIO_Pt2Str(PAYLOAD_TYPE_E enType)
{
    if (enType == PT_G711A) {
        return "g711a";
    } else if (enType == PT_G711U) {
        return "g711u";
    } else if (enType == PT_ADPCMA) {
        return "adpcm";
    } else if (enType == PT_G726) {
        return "g726";
    } else if (enType == PT_LPCM) {
        return "pcm";
    } else if (enType == PT_AAC) {
        return "aac";
    } else if (enType == PT_MP3) {
        return "mp3";
    } else {
        return "data";
    }
}

static HI_S32 SAMPLE_AUDIO_Getchar(HI_VOID)
{
    int c;

    if (g_sample_audio_exit == HI_TRUE) {
        SAMPLE_COMM_AUDIO_DestroyAllTrd();
        SAMPLE_COMM_SYS_Exit();
        printf("\033[0;31mprogram exit abnormally!\033[0;39m\n");
        return -1;
    }

    c = getchar();

    if (g_sample_audio_exit == HI_TRUE) {
        SAMPLE_COMM_AUDIO_DestroyAllTrd();
        SAMPLE_COMM_SYS_Exit();
        printf("\033[0;31mprogram exit abnormally!\033[0;39m\n");
        return -1;
    }

    return c;
}

static FILE *SAMPLE_AUDIO_OpenAdecFile(ADEC_CHN AdChn, PAYLOAD_TYPE_E enType)
{
    FILE *pfd = NULL;
    HI_CHAR aszFileName[FILE_NAME_LEN] = {0};
    HI_S32 s32Ret;
#if (!defined(__HuaweiLite__)) || defined(__OHOS__)
    HI_CHAR path[PATH_MAX] = {0};
#endif

    // create file for save stream 
#if defined(__HuaweiLite__) && (!defined(__OHOS__))
    s32Ret = snprintf_s(aszFileName, FILE_NAME_LEN, FILE_NAME_LEN - 1, "/sharefs/audio_chn%d.%s", AdChn,
        SAMPLE_AUDIO_Pt2Str(enType));
    if (s32Ret <= EOK) {
        printf("\n snprintf_s fail! ret = 0x%x", s32Ret);
        return NULL;
    }
#else
    s32Ret = snprintf_s(aszFileName, FILE_NAME_LEN, FILE_NAME_LEN - 1,
        "audio_chn%d.%s", AdChn, SAMPLE_AUDIO_Pt2Str(enType));
    if (s32Ret <= EOK) {
        printf("\n snprintf_s fail! ret = 0x%x", s32Ret);
        return NULL;
    }
#endif

#if (!defined(__HuaweiLite__)) || defined(__OHOS__)
    if (realpath(aszFileName, path) == NULL) {
        printf("[func]:%s [line]:%d [info]:%s\n", __FUNCTION__, __LINE__, "adec file name realpath fail");
        return NULL;
    }

    pfd = fopen(path, "rb");
    if (pfd == NULL) {
        printf("%s: open file %s failed\n", __FUNCTION__, aszFileName);
        return NULL;
    }
#else
    pfd = fopen(aszFileName, "rb");
    if (pfd == NULL) {
        printf("%s: open file %s failed\n", __FUNCTION__, aszFileName);
        return NULL;
    }
#endif

    printf("open stream file:\"%s\" for adec ok\n", aszFileName);
    return pfd;
}

static HI_VOID SAMPLE_AUDIO_AdecAoInner(AUDIO_DEV AoDev, AO_CHN AoChn, ADEC_CHN AdChn)
{
    HI_S32 s32Ret;
    FILE *pfd = NULL;

    s32Ret = SAMPLE_COMM_AUDIO_AoBindAdec(AoDev, AoChn, AdChn);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        return;
    }

    pfd = SAMPLE_AUDIO_OpenAdecFile(AdChn, gs_enPayloadType);
    if (pfd == NULL) {
        SAMPLE_DBG(HI_FAILURE);
        goto ADECAO_ERR0;
    }

    s32Ret = SAMPLE_COMM_AUDIO_CreateTrdFileAdec(AdChn, pfd);
    if (s32Ret != HI_SUCCESS) {
        (HI_VOID)fclose(pfd);
        pfd = HI_NULL;
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR0;
    }

    HI_MPI_AO_SetVolume(AoDev, 0);
    printf("bind adec:%d to ao(%d,%d) ok \n", AdChn, AoDev, AoChn);
    printf("\nplease press twice ENTER to exit this sample\n");
    SAMPLE_AUDIO_Getchar();
    SAMPLE_AUDIO_Getchar();

    s32Ret = SAMPLE_COMM_AUDIO_DestroyTrdFileAdec(AdChn);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        return;
    }

ADECAO_ERR0:
    s32Ret = SAMPLE_COMM_AUDIO_AoUnbindAdec(AoDev, AoChn, AdChn);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }

    return;
}



/*播放声音调用函数*/
/*static HI_S32 SAMPLE_AUDIO_AdecAo(HI_VOID)
{
    HI_S32 s32Ret,s32AoChnCnt;
    const AO_CHN AoChn = 0;
    const ADEC_CHN AdChn = 0;
    AIO_ATTR_S stAioAttr;
    AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;

    sample_audio_adec_ao_init_param(&stAioAttr);

    s32Ret = SAMPLE_COMM_AUDIO_StartAdec(AdChn, gs_enPayloadType);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        SAMPLE_DBG("THE MAIN THREAD");
        goto ADECAO_ERR3;
    }

    s32AoChnCnt = stAioAttr.u32ChnCnt;
    s32Ret = SAMPLE_COMM_AUDIO_StartAo(AoDev, s32AoChnCnt, &stAioAttr, g_in_sample_rate, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR2;
    }

    s32Ret = SAMPLE_COMM_AUDIO_CfgAcodec(&stAioAttr);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR1;
    }

    SAMPLE_AUDIO_AdecAoInner(AoDev, AoChn, AdChn);

ADECAO_ERR1:
    SAMPLE_PRT("stopAoposition\n");
    s32Ret = SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }
ADECAO_ERR2:
    SAMPLE_PRT("stop position\n");
    s32Ret = SAMPLE_COMM_AUDIO_StopAdec(AdChn);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
    }

ADECAO_ERR3:
    return s32Ret;
}*/

/*---------------------------------------------------------------------------------*/
HI_S32 TINNU_AUDIO_AdecAo_Start(HI_VOID)
{
   
    /*HI_S32 s32Ret,s32AoChnCnt,s32AiChnCnt;
    const AO_CHN AoChn = 0;
    const AO_CHN AiChn = 0;
    const ADEC_CHN AdChn = 0;
    AIO_ATTR_S stAioAttr;*/
    int i=0;
    //AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;
    //AUDIO_DEV AiDev = SAMPLE_AUDIO_INNER_AI_DEV;
    sample_audio_adec_ao_init_param(&stAioAttr);

    s32AiChnCnt = stAioAttr.u32ChnCnt;
    s32Ret = SAMPLE_COMM_AUDIO_StartAi(AiDev, s32AiChnCnt, &stAioAttr, g_out_sample_rate, gs_bAioReSample, NULL, 0);
    if (s32Ret != HI_SUCCESS) {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR3;
    }
 
    s32Ret = SAMPLE_COMM_AUDIO_CfgAcodec(&stAioAttr);
    if (HI_SUCCESS != s32Ret)
    {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR3;
    }
 
    s32Ret = SAMPLE_COMM_AUDIO_StartAdec(AdChn, gs_enPayloadType);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR3;
    }
 
    s32AoChnCnt = stAioAttr.u32ChnCnt;
    s32Ret = SAMPLE_COMM_AUDIO_StartAo(AoDev, s32AoChnCnt, &stAioAttr, g_in_sample_rate, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR2;
    }
 
    s32Ret = SAMPLE_COMM_AUDIO_AoBindAdec(AoDev, AoChn, AdChn);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR1;
    }
 
    pfd = SAMPLE_AUDIO_OpenAdecFile(AdChn, gs_enPayloadType);
    if (!pfd)
    {
        SAMPLE_DBG(HI_FAILURE);
        goto ADECAO_ERR0;
    }
    s32Ret = SAMPLE_COMM_AUDIO_CreateTrdFileAdec(AdChn, pfd);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
        goto ADECAO_ERR0;
    }
    HI_MPI_AO_SetVolume(AoDev, 0);
    //SAMPLE_AUDIO_Getchar();
    
    
    //SAMPLE_AUDIO_Getchar();
    return s32Ret;
    printf("is over\n");
    s32Ret = SAMPLE_COMM_AUDIO_DestroyTrdFileAdec(AdChn);
    
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
        return HI_FAILURE;
    }
 
ADECAO_ERR0:
    s32Ret = SAMPLE_COMM_AUDIO_AoUnbindAdec(AoDev, AoChn, AdChn);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
    }
 
ADECAO_ERR1:
    s32Ret |= SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
    }
ADECAO_ERR2:
    s32Ret |= SAMPLE_COMM_AUDIO_StopAdec(AdChn);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
    }
ADECAO_ERR3:
    return s32Ret;
}

HI_S32 TINNU_AUDIO_AdecAo_Stop(HI_VOID)
{
    /*HI_S32 s32Ret,s32AoChnCnt;
    const AO_CHN AoChn = 0;
    const ADEC_CHN AdChn = 0;
    AIO_ATTR_S stAioAttr;
    AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;*/
    s32Ret = SAMPLE_COMM_AUDIO_DestroyTrdFileAdec(AdChn);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
        return HI_FAILURE;
    }
 
 
    s32Ret = SAMPLE_COMM_AUDIO_AoUnbindAdec(AoDev, AoChn, AdChn);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
    }
 
 
    s32Ret |= SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
    }
 
    s32Ret |= SAMPLE_COMM_AUDIO_StopAdec(AdChn);
    if (s32Ret != HI_SUCCESS)
    {
        SAMPLE_DBG(s32Ret);
    }
 
}


//-----------------------------------分界线-----------------------------------------------

/*
 * 加载人脸检测和分类模型
 * Load hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyLoad(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;

    ret = CnnCreate(&self, MODEL_FILE_GESTURE);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    HandDetectInit(); // Initialize the hand detection model
    SAMPLE_PRT("Load hand detect claasify model success\n");
    /*
     * Uart串口初始化
     * Uart open init
     */
    uartFd = UartOpenInit();
    if (uartFd < 0) {
        printf("uart1 open failed\r\n");
    } else {
        printf("uart1 open successed\r\n");
    }
    return ret;
}
void resnet18load(int Judge){
    SAMPLE_SVP_NNIE_CFG_S *self2 = NULL;
    HI_S32 ret;
    if(Judge==0){
        ret = CnnCreate(&self2, MODEL_FILE_GESTURE_SPECIALLY);
        SAMPLE_PRT("load model of special people classify\n");
        //return ret;
    }
    else if(Judge==1){
        ret=CnnCreate(&self2, MODEL_FILE_GESTURE);
        SAMPLE_PRT("load model of gender classify\n");
        //return ret
    }
    else{
        ret=-1;
        SAMPLE_PRT("load model failed\n");
    }
}
/*
 * 卸载人脸检测和分类模型
 * Unload hand detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyUnload(uintptr_t model)
{
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    HandDetectExit(); // Uninitialize the hand detection model
    close(uartFd);
    SAMPLE_PRT("Unload hand detect claasify model success\n");
    
    return 0;
}

/*
 * 获得最大的人脸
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
 * 人脸识别信息
 * Hand gesture recognition info
 */
static void HandDetectFlag(const RecogNumInfo resBuf,int Mode)
{
    HI_CHAR *gestureName = NULL;
    /*switch (resBuf.num) {
        case 0u:
            gestureName = "gesture fist";
            UartSendRead(uartFd, FistGesture); // 拳头手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "gesture indexUp";
            UartSendRead(uartFd, ForefingerGesture); // 食指手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 2u:
            gestureName = "gesture OK";
            UartSendRead(uartFd, OkGesture); // OK手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 3u:
            gestureName = "gesture palm";
            UartSendRead(uartFd, PalmGesture); // 手掌手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 4u:
            gestureName = "gesture yes";
            UartSendRead(uartFd, YesGesture); // yes手势
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 5u:
            gestureName = "gesture pinchOpen";
            UartSendRead(uartFd, ForefingerAndThumbGesture); // 食指 + 大拇指
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 6u:
            gestureName = "gesture phoneCall";
            UartSendRead(uartFd, LittleFingerAndThumbGesture); // 大拇指 + 小拇指
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        default:
            gestureName = "gesture others";
            UartSendRead(uartFd, InvalidGesture); // 无效值
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
    }
    SAMPLE_PRT("hand gesture success\n");*/



    /*人脸识别结果部分_模型2*/
    /*switch (resBuf.num) {
        case 0u:
            gestureName = "person_zhang";
            UartSendRead(uartFd, FistGesture); // 第一个人_zhang
            SAMPLE_PRT("----person name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "per1";
            UartSendRead(uartFd, ForefingerGesture); // per1
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 2u:
            gestureName = "per2";
            UartSendRead(uartFd, OkGesture); // per2
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 3u:
            gestureName = "per3";
            UartSendRead(uartFd, PalmGesture); // per3
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        case 4u:
            gestureName = "per4";
            UartSendRead(uartFd, YesGesture); // per4
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
        default:
            gestureName = "not_people";
            UartSendRead(uartFd, InvalidGesture); // 无效值
            SAMPLE_PRT("----gesture name----:%s\n", gestureName);
            break;
    }
    SAMPLE_PRT("face_classify success\n");*/
    /*人脸识别结果部分_模型2*/
    switch (resBuf.num) {
        case 0u:
            gestureName = "person_su";
            SAMPLE_PRT("----person name----:%s\n", gestureName);
            
            UartSendRead(uartFd, FistGesture,Mode); // 第一个人
            AudioTest(18,-1,5);
            //SAMPLE_PRT("----person name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "person_zhang";
            SAMPLE_PRT("----person name----:%s\n", gestureName);
            
            UartSendRead(uartFd, ForefingerGesture,Mode); // per2
            AudioTest(19,-1,5);
            //SAMPLE_PRT("----person name----:%s\n", gestureName);
            break;
        default:
            gestureName = "no_people";
            SAMPLE_PRT("----person name----:%s\n", gestureName);
            UartSendRead(uartFd, InvalidGesture,Mode); // 无效值
            //SAMPLE_PRT("----person name----:%s\n", gestureName);
            break;
            
    }
    SAMPLE_PRT("face_classify success\n");
}

static void HandDetectFlag_gender(const RecogNumInfo resBuf,int Mode)
{
    HI_CHAR *gestureName = NULL;
    /*人脸识别结果部分_模型2*/
    switch (resBuf.num) {
        case 0u:
            gestureName = "woman";
            SAMPLE_PRT("----gender is:----:%s\n", gestureName);
            UartSendRead(uartFd, FistGesture,Mode); // 女士
            AudioTest(25,-1,10);
            //SAMPLE_PRT("----person name----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "man";
            SAMPLE_PRT("----gender is:----:%s\n", gestureName);
            UartSendRead(uartFd, ForefingerGesture,Mode); // 男士
            AudioTest(24,-1,10);
            //SAMPLE_PRT("----person name----:%s\n", gestureName);
            break;
        default:
            gestureName = "no_people";
            SAMPLE_PRT("----gender is:----:%s\n", gestureName);
            UartSendRead(uartFd, InvalidGesture,Mode); // 无效值
            //SAMPLE_PRT("----person name----:%s\n", gestureName);
            break;
            
    }
    SAMPLE_PRT("face_classify success\n");
}

/*
 * 人脸检测和分类推理
 * Hand detect and classify calculation
 */
HI_S32 Yolo2HandDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;
    int judge=0;
    int NUM[4]={20,21,22,23};
    int FD=-1;
    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "face detect for YUV Frm to Img FAIL, ret=%#x\n", ret);
    
    objNum = HandDetectCal(&img, objs); // Send IMG to the detection net for reasoning
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        //SAMPLE_PRT("yolo2_out: {%d, %d, %d, %d}\n", box->xmin, box->ymin, box->xmax, box->ymax);
        boxs[i] = *box;
    }
    biggestBoxIndex = GetBiggestHandIndex(boxs, objNum);
    //SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */
    
    if (biggestBoxIndex >= 0) {
        objBoxs[0] = boxs[biggestBoxIndex];
        MppFrmDrawRects(dstFrm, objBoxs, 1, RGB888_GREEN, DRAW_RETC_THICK); // Target hand objnum is equal to 1
        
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

        /*
         * 裁剪出来的图像通过预处理送分类网进行推理
         * The cropped image is preprocessed and sent to the classification network for inference
         */
        ret = ImgYuvCrop(&img, &imgIn, &cnnBoxs[biggestBoxIndex]);
        
        SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "ImgYuvCrop FAIL, ret=%#x\n", ret);

        if ((imgIn.u32Width >= WIDTH_LIMIT) && (imgIn.u32Height >= HEIGHT_LIMIT)) {
            sum+=1;
            //s32Ret=SAMPLE_COMM_IVE_WriteFile(&img,g_stColorSpaceInfo.pFpDst);
            if(Clas!=1){
                //judge=mainUart(&JUDGe);
                AudioTest(NUM[0],FD,13);
                JUDGe=mainUart(&judge);
                printf("the value of JUDGe is:%d\n",JUDGe);
                if(JUDGe==0){
                    SAMPLE_PRT("the mode is special classify\n");
                    //SAMPLE_PRT("the value of JUDGe is :%s",JUDGe);
                    Clas=1;
                }
                else if(JUDGe=1){
                    SAMPLE_PRT("the mode is gender classify\n");
                    //SAMPLE_PRT("the value of JUDGe is :%s",JUDGe);
                    Clas=1;
                }
                resnet18load(JUDGe);
                //JUDGe=-1;
            }
            //SAMPLE_PRT("Clas=%s",Clas);
            //SAMPLE_PRT("the value of judge is %s",judge);
            if(Clas==1){
                printf("111111111111111111111111111111111111\n");
                COMPRESS_MODE_E enCompressMode = srcFrm->stVFrame.enCompressMode;
                ret = OrigImgToFrm(&imgIn, &frmIn);
                frmIn.stVFrame.enCompressMode = enCompressMode;
                SAMPLE_PRT("crop u32Width = %d, img.u32Height = %d\n", imgIn.u32Width, imgIn.u32Height);
                ret = MppFrmResize(&frmIn, &frmDst, IMAGE_WIDTH, IMAGE_HEIGHT);
                ret = FrmToOrigImg(&frmDst, &imgDst);
            
                ret = CnnCalImg(self,  &imgDst, numInfo, sizeof(numInfo) / sizeof((numInfo)[0]), &resLen);
                SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "CnnCalImg FAIL, ret=%#x\n", ret);
                HI_ASSERT(resLen <= sizeof(numInfo) / sizeof(numInfo[0]));
                if(numInfo[0].num==0u){
                    num_per1+=1;
                }
                else if(numInfo[0].num==1u){
                    num_per2+=1;
                }
            }
            /*COMPRESS_MODE_E enCompressMode = srcFrm->stVFrame.enCompressMode;
            ret = OrigImgToFrm(&imgIn, &frmIn);
            frmIn.stVFrame.enCompressMode = enCompressMode;
            SAMPLE_PRT("crop u32Width = %d, img.u32Height = %d\n", imgIn.u32Width, imgIn.u32Height);
            ret = MppFrmResize(&frmIn, &frmDst, IMAGE_WIDTH, IMAGE_HEIGHT);
            ret = FrmToOrigImg(&frmDst, &imgDst);
            
            ret = CnnCalImg(self,  &imgDst, numInfo, sizeof(numInfo) / sizeof((numInfo)[0]), &resLen);
            SAMPLE_CHECK_EXPR_RET(ret < 0, ret, "CnnCalImg FAIL, ret=%#x\n", ret);
            HI_ASSERT(resLen <= sizeof(numInfo) / sizeof(numInfo[0]));
            if(numInfo[0].num==0u){
                num_per1+=1;
            }
            else if(numInfo[0].num==1u){
                num_per2+=1;
            }*/
            if(sum==10){
                /*HI_MPI_AENC_AacInit();
                HI_MPI_ADEC_AacInit();
                //printf("before main_inner");

                //SAMPLE_AUDIO_AdecAo();
                TINNU_AUDIO_AdecAo_Start();
                //usleep(1000);
                //sleep(1000);
                printf("between start and stop\n");
                //SAMPLE_AUDIO_Getchar();
                //SAMPLE_AUDIO_Getchar();
                TINNU_AUDIO_AdecAo_Stop();

                HI_MPI_AENC_AacDeInit();
                HI_MPI_ADEC_AacDeInit();*/
                
                

                printf("222222222222222222222222\n");
                if(abs(num_per1-num_per2)<2){
                    AudioTest(NUM[1],FD,2);
                    SAMPLE_PRT("没有识别到已知人脸\n");
                }
                else if(abs(num_per1-num_per2)>=2){
                    if(num_per1>num_per2){
                        numInfo[0].num=0u;
                    }
                    else if(num_per1<num_per2){
                        numInfo[0].num=1u;
                    }
                    AudioTest(NUM[2],FD,6);
                    if(JUDGe==0){
                        printf("3333333\n");
                        HandDetectFlag(numInfo[0],JUDGe);//特定人脸识别
                    }
                    else if(JUDGe==1){
                        printf("4444444\n");
                        HandDetectFlag_gender(numInfo[0],JUDGe);//性别识别
                    }
                }
                Clas=0;
                sum=0;
                num_per1=0;
                num_per2=0;
            }
            //HandDetectFlag(numInfo[0]);
            MppFrmDestroy(&frmDst);
        }
        IveImgDestroy(&imgIn);
    }

    return ret;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

int face_classify(){
    return 0;
}
