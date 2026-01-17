#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include "sample_comm_nnie.h"
#include "ai_infer_process.h"
#include "sample_media_ai.h"

#define MODEL_FILE_PV_YOLOV5 "/userdata/models/pv_yolov5.wk"
#define PIRIOD_NUM_MAX     49 // Logs are printed when the number of targets is detected
#define DETECT_OBJ_MAX     32 // detect max obj

static uintptr_t g_pvModel = 0;

static HI_S32 PvYolo5Load(uintptr_t* model)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret = Yolo2Create(&self, MODEL_FILE_PV_YOLOV5);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("Yolo5PvLoad ret:%d\n", ret);
    return ret;
}

HI_S32 PvYolo5Init()
{
    return PvYolo5Load(&g_pvModel);
}

static HI_S32 PvYolo5Unload(uintptr_t model)
{
    Yolo2Destory((SAMPLE_SVP_NNIE_CFG_S*)model);
    return 0;
}

HI_S32 PvYolo5Exit()
{
    return PvYolo5Unload(g_pvModel);
}

static void PvYolo5PrintResults(const DetectObjInfo* boxs, int num)
{
    char* PV_CLASSES[] = {
        "PhysicalDamage", // 0
        "ForeignObject",  // 1
        "HotSpot"         // 2
    };
    for (int i = 0; i < num; i++) {
        printf("识别结果: [%s], 置信度: %.2f, 区域: (%d,%d,%d,%d)\n",
               PV_CLASSES[boxs[i].cls],
               boxs[i].score,
               boxs[i].box.xmin,
               boxs[i].box.ymin,
               boxs[i].box.xmax,
               boxs[i].box.ymax);
    }
}

HI_S32 PvYolo5Detect(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[])
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)g_pvModel;
    int objNum = 0;
    HI_S32 ret = Yolo2CalImg(self, srcYuv, resArr, DETECT_OBJ_MAX, &objNum);
    if (ret < 0) {
        SAMPLE_PRT("Pv detect failed, ret:%d\n", ret);
        return ret;
    }

    //PvYolo5PrintResults(resArr, objNum); //yolov5检测结果打印
    return objNum;
}

HI_S32 PvYolov5DetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[]) //主函数11 srcYuv是图像
{
    int ret = PvYolo5Detect(srcYuv, resArr);
    return ret;
}