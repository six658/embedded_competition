/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef YOLOV2_HEAD_DETECT_H
#define YOLOV2_HEAD_DETECT_H


#include "hi_type.h"
#include "hi_comm_video.h"

#if __cplusplus
extern "C" {
#endif

//HI_S32 HeadDetectInit();
HI_S32 Yolo2FdLoad1(uintptr_t* model);
HI_S32 Yolo2FdUnload1(uintptr_t model);
//HI_S32 HeadDetectExit();
//HI_S32 HeadDetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[]);
//HI_S32 Yolo2HeadDetectResnetCal(VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm);
HI_S32 HeadDetect(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm);

#ifdef __cplusplus
}
#endif
#endif
