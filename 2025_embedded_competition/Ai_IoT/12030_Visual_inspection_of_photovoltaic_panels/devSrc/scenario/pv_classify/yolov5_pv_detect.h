#ifndef __YOLOV5_PV_DETECT_H__
#define __YOLOV5_PV_DETECT_H__

#include "hi_type.h"
#include "sample_comm_nnie.h"
#include "ai_infer_process.h"

#ifdef __cplusplus
extern "C" {
#endif

HI_S32 PvYolo5Init();
HI_S32 PvYolo5Exit();
HI_S32 PvYolo5Detect(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[]);
HI_S32 PvYolov5DetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[]); //主函数11 srcYuv是图像

#ifdef __cplusplus
}
#endif

#endif // __YOLOV5_PV_DETECT_H__