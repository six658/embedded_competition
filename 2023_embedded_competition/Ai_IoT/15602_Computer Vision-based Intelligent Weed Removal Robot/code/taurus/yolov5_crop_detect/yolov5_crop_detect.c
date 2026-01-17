#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "sample_comm_nnie.h"
#include "ai_infer_process.h"
#include "sample_media_ai.h"
#include "yolov5_crop_detect.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define MODEL_FILE_CROP    "/userdata/models/hand_classify/crop.wk" // YOLOv5模型文件路径
#define DETECT_OBJ_MAX     32 // 最大目标检测数量

static uintptr_t g_model = 0;

static HI_S32 LoadModel(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;

    ret = Yolo5Create(&self, MODEL_FILE_CROP);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("Load model ret:%d\n", ret);

    return ret;
}

int CropDetectInit()
{
    return LoadModel(&g_model);
}

static HI_S32 UnloadModel(uintptr_t model)
{
    Yolo5Destory((SAMPLE_SVP_NNIE_CFG_S*)model);
    return 0;
}

int CropDetectExit()
{
    return UnloadModel(g_model);
}

static HI_S32 CropDetect(uintptr_t model, IVE_IMAGE_S *srcYuv, DetectionResult resArr[], int maxResNum)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    int objNum;
    int ret = Yolo5CalImg(self, srcYuv, resArr, maxResNum, &objNum);
    if (ret < 0) {
        SAMPLE_PRT("Crop detect Yolo5CalImg FAIL, ret:%d\n", ret);
        return ret;
    }

    return objNum;
}

int CropDetectCal(IVE_IMAGE_S *srcYuv, DetectionResult resArr[], int maxResNum)
{
    int ret = CropDetect(g_model, srcYuv, resArr, maxResNum);
    return ret;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
