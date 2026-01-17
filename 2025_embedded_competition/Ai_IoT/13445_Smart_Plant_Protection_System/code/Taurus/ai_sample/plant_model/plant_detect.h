#ifndef PLANT_DETECT_H
#define PLANT_DETECT_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include "hi_comm_video.h"

#if __cplusplus
extern "C" {
#endif

/*
 * 加载植物检测模型
 * Load plant detect model
 */
HI_S32 Yolo5PlantDetectLoad(uintptr_t* model);

/*
 * 卸载植物检测模型
 * Unload plant detect model
 */
HI_S32 Yolo5PlantDetectUnload(uintptr_t model);

/*
 * 植物检测模型推理
 * plant detect calculation
 */
HI_S32 Yolo5PlantDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm);

#ifdef __cplusplus
}
#endif
#endif
