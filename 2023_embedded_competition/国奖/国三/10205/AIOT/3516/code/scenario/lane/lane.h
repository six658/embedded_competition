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

#ifndef LANE_H
#define LANE_H

#include <iostream>
#include "sample_comm_nnie.h"

#if __cplusplus
extern "C" {
#endif

typedef struct tagIPC_IMAGE1 {
    HI_U64 u64PhyAddr;
    HI_U64 u64VirAddr;
    HI_U32 u32Width;
    HI_U32 u32Height;
} IPC_IMAGE1;


class lane_detect {
public:
    HI_S32 LaneDetectLoad(uintptr_t* model);
    HI_S32 LaneDetectUnload(uintptr_t model);
    /*
     * 网球检测推理
     * Tennis detect calculation
     */
    HI_S32 LaneDetectCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm1, VIDEO_FRAME_INFO_S *srcFrm2, VIDEO_FRAME_INFO_S *dstFrm);
};

#ifdef __cplusplus
}
#endif
#endif