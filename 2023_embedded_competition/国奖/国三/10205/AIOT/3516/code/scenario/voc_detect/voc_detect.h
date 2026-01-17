#ifndef VOC_DETECT_H
#define VOC_DETECT_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include "hi_comm_video.h"

#if __cplusplus
extern "C" {
#endif

/* load  model */
HI_S32 voc_detectLoadModel(uintptr_t* model);

HI_S32 Yolo2FdLoad(uintptr_t* model);

/* unload  model */
HI_S32 VOCUnload(uintptr_t model);

/* hand detect and classify calculation */
HI_S32 voc_detectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm);

#ifdef __cplusplus
}
#endif
#endif