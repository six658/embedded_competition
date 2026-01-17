/*
 * 该文件提供了基于yolov2的火灾检测。
 * 该文件提供了火灾检测的模型加载、模型卸载、模型推理以及AI flag业务处理的API接口。
 * 并将目标火标记为蓝色，烟雾标记为绿色。
 */

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <sys/prctl.h>


#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "yolov2_hand_detect.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"
#include "osd_img.h"
#include "audio_aac_adp.h"
#include "posix_help.h"
#include "base_interface.h"
#include "cnn_trash_classify.h"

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
#define IMAGE_WIDTH        224  // The resolution of the model IMAGE sent to the classification is 224*224
#define IMAGE_HEIGHT       224

#define MODEL_FILE_HAND    "/userdata/models/fire_detect/smoke_fire_1detect_inst.wk" // darknet framework wk model


#define TXT_BEGX            20
#define TXT_BEGY            20

static int g_num = 108;
static int g_count = 0;
#define AUDIO_CASE_TWO     2
#define AUDIO_SCORE        40       // Confidence can be configured by yourself
#define AUDIO_FRAME        14       // Recognize once every 15 frames, can be configured by yourself

#define MULTIPLE_OF_EXPANSION 100   // Multiple of expansion
#define UNKOWN_WASTE          20    // Unkown Waste
#define BUFFER_SIZE           16    // buffer size
#define MIN_OF_BOX            16    // min of box
#define MAX_OF_BOX            240   // max of box
#define SCORE_MAX           4096    // The score corresponding to the maximum probability
#define THRESH_MIN          30 


static int biggestBoxIndex;
static int fireIndex;
static int smokeIndex;
static IVE_IMAGE_S img;
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
static RectBox boxs[DETECT_OBJ_MAX] = {0};
static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};

static RecogNumInfo numInfo[RET_NUM_MAX] = {0};
static IVE_IMAGE_S imgIn;
static IVE_IMAGE_S imgDst;
static VIDEO_FRAME_INFO_S frmIn;
static VIDEO_FRAME_INFO_S frmDst;
int uartFd = 0;

static HI_BOOL g_bAudioProcessStopSignal = HI_FALSE;
static pthread_t g_audioProcessThread = 0;
static OsdSet* g_osdsTrash = NULL;
static HI_S32 g_osd0Trash = -1;

static SkPair g_stmChn = {
    .in = -1,
    .out = -1
};

/*
 * 将识别的结果进行音频播放
 * Audio playback of the recognition results
 */
static HI_VOID PlayAudio(const DetectObjInfo items)
{
    if  (g_count < AUDIO_FRAME) {
        g_count++;
        return;
    }

    const DetectObjInfo *item = &items;
    uint32_t score = item->score * MULTIPLE_OF_EXPANSION ;
    if ((score > AUDIO_SCORE) /*&& (g_num != item->cls)*/) {
        g_num = item->cls;
        if (g_num != UNKOWN_WASTE) {
            AudioTest(g_num, -1);
        }
    }
    g_count = 0;
}

static HI_VOID* GetAudioFileName(HI_VOID* arg)
{
    DetectObjInfo resBuf = {0};
    int ret;

    while (g_bAudioProcessStopSignal == false) {
        ret = FdReadMsg(g_stmChn.in, &resBuf, sizeof(DetectObjInfo));
        if (ret == sizeof(DetectObjInfo)) {

            PlayAudio(resBuf);
        }
    }

    return NULL;
}

/*
 * 加载火灾检测模型
 * Load fire detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyLoad(uintptr_t* model, OsdSet* osds)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;
    HI_CHAR audioThreadName[BUFFER_SIZE] = {0};

	ret = OsdLibInit();
	HI_ASSERT(ret == HI_SUCCESS);

	g_osdsTrash = osds;
	HI_ASSERT(g_osdsTrash);
	g_osd0Trash = OsdsCreateRgn(g_osdsTrash);
	HI_ASSERT(g_osd0Trash >= 0);

    ret = HandDetectInit(); // Initialize the hand detection model
    *model = ret < 0 ? 0 : 1;
    //SAMPLE_PRT("Load smoke_fire detect claasify model success\n");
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


    if (GetCfgBool("audio_player:support_audio", true)) {
        ret = SkPairCreate(&g_stmChn);
        HI_ASSERT(ret == 0);
        if (snprintf_s(audioThreadName, BUFFER_SIZE, BUFFER_SIZE - 1, "AudioProcess") < 0) {
            HI_ASSERT(0);
        }
        prctl(PR_SET_NAME, (unsigned long)audioThreadName, 0, 0, 0);
        ret = pthread_create(&g_audioProcessThread, NULL, GetAudioFileName, NULL);
        if (ret != 0) {
            //SAMPLE_PRT("audio proccess thread creat fail:%s\n", strerror(ret));
            return ret;
        }
    }

    return ret;
    
    
    
}

/*
 * 卸载火灾检测模型
 * Unload fire detect and classify model
 */
HI_S32 Yolo2HandDetectResnetClassifyUnload(uintptr_t model)
{
    //CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    HandDetectExit(); // Uninitialize the hand detection model
    close(uartFd);
    //SAMPLE_PRT("Unload smoke_fire detect claasify model success\n");

	OsdsClear(g_osdsTrash);
    

    if (GetCfgBool("audio_player:support_audio", true)) {
        SkPairDestroy(&g_stmChn);
        //SAMPLE_PRT("SkPairDestroy success\n");
        g_bAudioProcessStopSignal = HI_TRUE;
        pthread_join(g_audioProcessThread, NULL);
        g_audioProcessThread = 0;
    }

   return 0;// return HI_SUCCESS;
}

/*
 * 获得最大的目标框
 * Get the maximum box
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
 * 火灾识别信息
 * Fire gesture recognition info
 */
static HI_S32 HandDetectFlag(const  DetectObjInfo items,HI_S32 itemNum, HI_CHAR* buf, HI_S32 size) 

{
    SAMPLE_PRT("smoke_fire_detect start\n");
    HI_CHAR *gestureName = NULL;

	HI_S32 offset = 0;

	offset += snprintf_s(buf + offset, size - offset, size - offset - 1, "smoke_fire detect: {");


    
    uint32_t score = items.score * HI_PER_BASE ;
    SAMPLE_PRT("----class:%d score:%d \n", items.cls, score);
    if (score < THRESH_MIN) {
        return 0;
    }

    switch (items.cls) {
        case 0u:
            gestureName = "fire so big!";
            // UartSendRead(uartFd, FistGesture); // fire
            SAMPLE_PRT("----label----:%s\n", gestureName);
            break;
        case 1u:
            gestureName = "smoke so big";
            // UartSendRead(uartFd, ForefingerGesture); // smoke
            SAMPLE_PRT("----label----:%s\n", gestureName);
            break;

        default:
            gestureName = "no smoke and no fire";
            // UartSendRead(uartFd, InvalidGesture); // 无效值
            SAMPLE_PRT("----label----:%s\n", gestureName);
            break;
	}
	offset += snprintf_s(buf + offset, size - offset, size - offset - 1,
		"%s %u:%u%%", gestureName, (int)items.cls, (int)score);
	HI_ASSERT(offset < size);

	offset += snprintf_s(buf + offset, size - offset, size - offset - 1, " }");
	HI_ASSERT(offset < size);

    SAMPLE_PRT("smoke_fire_detect success\n");

return HI_SUCCESS;

    
}

/*
 * 火灾检测推理
*  fire detect and classify calculation
 */
HI_S32 Yolo2HandDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{   //SAMPLE_PRT("begin Yolo2HandDetectResnetClassifyCal\n");
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    HI_S32 objNum=0;
    HI_S32 ret;
    int num = 0;

	static HI_CHAR prevOsd[NORM_BUF_SIZE] = "";
	HI_CHAR osdBuf[NORM_BUF_SIZE] = "";

    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "smoke_fire detect for YUV Frm to Img FAIL, ret=%#x\n", ret);


    objNum = HandDetectCal(&img, objs); // Send IMG to the detection net for reasoning
	SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "HandDetectFlag cal FAIL, ret=%x\n", ret);

	for (int i = 0; i < objNum; i++) {

		RectBox *box = &objs[i].box;
		RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
			dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
		SAMPLE_PRT("yolo2_out: {%d, %d, %d, %d} class %d, score %f\n", box->xmin, box->ymin, box->xmax, box->ymax, objs[i].cls, objs[i].score);
		boxs[i] = *box;
	}
    
    biggestBoxIndex = GetBiggestHandIndex(boxs, objNum);
    SAMPLE_PRT("biggestBoxIndex:%d, objNum:%d\n", biggestBoxIndex, objNum);

    /*
     * 当检测到对象时，在DSTFRM中绘制一个矩形
     * When an object is detected, a rectangle is drawn in the DSTFRM
     */

    /**********此处为检测框以及检测出最大框入口**************************************/
        fireIndex=-1;
        smokeIndex=-1;
        for (int j = 0; (j < objNum) && (objNum > 1); j++) {

            if (objs[j].cls==0){
                fireIndex=j;
                MppFrmDrawRects(dstFrm, &boxs[j], 1, RGB888_BLUE, DRAW_RETC_THICK);
            }
            else if(objs[j].cls==1){
                smokeIndex=j;
                MppFrmDrawRects(dstFrm, &boxs[j], 1, RGB888_GREEN, DRAW_RETC_THICK);
            }

        }
    
    /*
    * 仅当计算结果与之前计算发生变化时，才重新打OSD输出文字
    * Only when the calculation result changes from the previous calculation, re-print the OSD output text
    */

	HI_ASSERT(objNum <= sizeof(objs) / sizeof(objs[0]));//resLen->objNum


	ret = HandDetectFlag(objs[biggestBoxIndex], objNum, osdBuf, sizeof(osdBuf)); //resLen->objNum
    
/*********音频入口***********************
*******修改了sample_media_ai.c中的PauseDoUnloadHandClassifyModel的        OsdsClear(g_aicMediaInfo.osds);
        OsdsDestroy(g_aicMediaInfo.osds);

*/

    if (GetCfgBool("audio_player:support_audio", true)) {
        if (fireIndex>=0){
            if (FdWriteMsg(g_stmChn.out, &objs[fireIndex], sizeof(DetectObjInfo)) != sizeof(DetectObjInfo)) {
            SAMPLE_PRT("FdWriteMsg FAIL\n");
        }
        else if (smokeIndex>=0){
            if (FdWriteMsg(g_stmChn.out, &objs[smokeIndex], sizeof(DetectObjInfo)) != sizeof(DetectObjInfo)) {
            SAMPLE_PRT("FdWriteMsg FAIL\n");
        }
        }

    }
    }


    if (strcmp(osdBuf, prevOsd) != 0) {
        HiStrxfrm(prevOsd, osdBuf, sizeof(prevOsd));
        HI_OSD_ATTR_S rgn;
        TxtRgnInit(&rgn, osdBuf, TXT_BEGX, TXT_BEGY, ARGB1555_YELLOW2); // font width and heigt use default 40
        OsdsSetRgn(g_osdsTrash, g_osd0Trash, &rgn);
        /*
            * 用户向VPSS发送数据
            * User sends data to VPSS
            */
        ret = HI_MPI_VPSS_SendFrame(0, 0, srcFrm, 0);
        if (ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x), HI_MPI_VPSS_SendFrame failed!\n", ret);
        }
    }


	MppFrmDestroy(srcFrm);

    return ret;
    }






#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
