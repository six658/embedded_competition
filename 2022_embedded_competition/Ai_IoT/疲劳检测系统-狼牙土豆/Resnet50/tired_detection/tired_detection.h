#ifndef _TIRED_DETECTION_H
#define _TIRED_DETECTION_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include "hi_comm_video.h"

#if __cplusplus
extern "C" {
#endif
/* ssd tired detection load model */
HI_S32 TiredDetectionLoadModel(uintptr_t* model);

/* cnn tired detection unload model */
HI_S32 TiredDetectionUnloadModel(uintptr_t model);

/* cnn tired detection calculation */
HI_S32 TiredDetectionCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *resFrm);

#ifdef __cplusplus
}
#endif
#endif // !_TIRED_DETECTION_H