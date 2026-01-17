#ifndef PV_CLASSIFY_H
#define PV_CLASSIFY_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <mqueue.h>
#include "hi_comm_video.h"

#if __cplusplus
extern "C" {
#endif

extern mqd_t img_send_mqd;

typedef enum{
    PV_IMG_SEND_UDP = 0,
    PV_IMG_SEND_TCP,
    PV_IMG_SEND_MAX
}PvImageSendType;

typedef struct {
    IVE_IMAGE_S send_img;
    HI_U8 send_type;
} ImageSendArg;

/*
 * Yolov2加载检测和分类模型
 * Load detect and classify model
 */
HI_S32 Yolo2PvDetectResnetClassifyLoad(uintptr_t* model);

/*
 * Yolo2卸载检测和分类模型
 * Unload detect and classify model
 */
HI_S32 Yolo2PvDetectResnetClassifyUnload(uintptr_t model);

/*
 * Yolo2检测和分类推理
 * detect and classify calculation
 */
HI_S32 Yolo2PvDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm);

/*
 * Yolo5加载检测和分类模型
 * Load detect and classify model
 */
HI_S32 Yolo5PvDetectResnetClassifyLoad(uintptr_t* model);

/*
 * Yolo5卸载检测和分类模型
 * Unload detect and classify model
 */
HI_S32 Yolo5PvDetectResnetClassifyUnload(uintptr_t model);

/*
 * Yolo5检测和分类推理
 */
HI_S32 Yolo5PvDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm);

#ifdef __cplusplus
}
#endif
#endif