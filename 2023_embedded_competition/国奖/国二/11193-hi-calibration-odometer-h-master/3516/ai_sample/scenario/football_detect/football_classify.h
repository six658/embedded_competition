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

#ifndef FOOTBALL_DETECT_H
#define FOOTBALL_DETECT_H

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include "hi_comm_video.h"

#if __cplusplus
extern "C" {
#endif

/*
 * 加载信标检测模型
 * Load football detect model
 */
HI_S32 Yolo2FootBallDetectResnetClassifyLoad(uintptr_t* model);

/*
 * 卸载信标检测分类模型
 * Unload football detect model
 */
HI_S32 Yolo2FootBallDetectResnetClassifyUnload(uintptr_t model);

/*
 * 信标检测推理
 * football detect  calculation
 * 添加新参数，传入视差检测的boxes地址
 */
HI_S32 Yolo2FootBallDetectResnetClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *dstFrm,
int *num,int *x_min,int *y_min,int *x_max,int *y_max);

#ifdef __cplusplus
}
#endif
#endif
