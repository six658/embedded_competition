#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "misc_util.h"
#include "hisignalling.h"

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
#define MODEL_FILE    "/userdata/tiny_inst.wk" // darknet framework wk model
#define MODEL_FILE2    "/userdata/car_inst.wk"

static IVE_IMAGE_S img;
static DetectObjInfo objs[DETECT_OBJ_MAX] = {0};
static RectBox boxs[DETECT_OBJ_MAX] = {0};
static RectBox objBoxs[DETECT_OBJ_MAX] = {0};
static RectBox remainingBoxs[DETECT_OBJ_MAX] = {0};
static RectBox cnnBoxs[DETECT_OBJ_MAX] = {0}; // Store the results of the classification network
static uint32_t rescls[DETECT_OBJ_MAX] = {0};
static RecogNumInfo numInfo[RET_NUM_MAX] = {0};
static IVE_IMAGE_S imgIn;
static IVE_IMAGE_S imgDst;
static VIDEO_FRAME_INFO_S frmIn;
static VIDEO_FRAME_INFO_S frmDst;
//int uartFd = 0;

static uintptr_t g_carModel = 0;

HI_S32 voc_detectLoadModel(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;
    ret = CnnCreate(&self, MODEL_FILE);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    vocinit();
    SAMPLE_PRT("load model success\n");
    
    return ret;
}

 HI_S32 Yolo2FdLoad(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;

    ret = Yolo2Create(&self, MODEL_FILE2);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("Yolo2FdLoad ret:%d\n", ret);

    return ret;
}

HI_S32 vocinit()
{
    return Yolo2FdLoad(&g_carModel);
}




HI_S32 voc_detectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    HI_S32 resLen = 0;
    int objNum;
    int ret;
    int num = 0;

    //SAMPLE_PRT(" srcFrmu32Width = %d, srcFrmu32Height = %d\n", srcFrm->stVFrame.u32Width, srcFrm->stVFrame.u32Height);
    //SAMPLE_PRT(" dstFrmu32Width = %d, dstFrmu32Height = %d\n", dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);

    ret = FrmToOrigImg((VIDEO_FRAME_INFO_S*)srcFrm, &img);
    SAMPLE_CHECK_EXPR_RET(ret != HI_SUCCESS, ret, "detect for YUV Frm to Img FAIL, ret=%#x\n", ret);

    objNum = v2DetectCal(&img, objs); // Send IMG to the detection net for reasoning
    SAMPLE_PRT("objnum:%d\n", objNum);
    for (int i = 0; i < objNum; i++) {
        cnnBoxs[i] = objs[i].box;
        RectBox *box = &objs[i].box;
        RectBoxTran(box, HAND_FRM_WIDTH, HAND_FRM_HEIGHT,
            dstFrm->stVFrame.u32Width, dstFrm->stVFrame.u32Height);
        boxs[i] = *box;
    }

    if (objNum > 0){
        MppFrmDrawRects(dstFrm, boxs, objNum, RGB888_GREEN, DRAW_RETC_THICK);

    }

    return ret;
}

static HI_S32 v2Detect(uintptr_t model, IVE_IMAGE_S *srcYuv, DetectObjInfo boxs[])
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    int objNum;
    int ret = Yolo2CalImg(self, srcYuv, boxs, DETECT_OBJ_MAX, &objNum);
    if (ret < 0) {
        SAMPLE_PRT(" Yolo2CalImg FAIL, for cal FAIL, ret:%d\n", ret);
        return ret;
    }

    return objNum;
}

HI_S32 v2DetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[])
{
    int ret = v2Detect(g_carModel, srcYuv, resArr);
    //SAMPLE_PRT("输入图片高:%d宽：%d\n", srcYuv->u32Height,srcYuv->u32Width);
    return ret;
}

HI_S32 VOCDetectExit()
{
    return Yolo2FdUnload(g_carModel);
}

HI_S32 Yolo2FdUnload(uintptr_t model)
{
    Yolo2Destory((SAMPLE_SVP_NNIE_CFG_S*)model);
    return 0;
}

HI_S32 VOCUnload(uintptr_t model)
{
    VOCDetectExit(); // Uninitialize the hand detection model
    SAMPLE_PRT("Unload voc detect claasify model success\n");

    return 0;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
