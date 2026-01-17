#ifndef CROP_DETECTION_H
#define CROP_DETECTION_H

#include "sample_comm_nnie.h"

#ifdef __cplusplus
extern "C" {
#endif

#define DETECT_OBJ_MAX     32 // 最大目标检测数量

typedef struct {
    float left;
    float top;
    float right;
    float bottom;
    float score;
    int classId;
} DetectionResult;

int CropDetectInit();
int CropDetectExit();
int CropDetectCal(IVE_IMAGE_S *srcYuv, DetectionResult resArr[], int maxResNum);

#ifdef __cplusplus
}
#endif

#endif /* CROP_DETECTION_H */
