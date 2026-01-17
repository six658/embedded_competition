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

#ifndef PARKING_DETECT_H
#define PARKING_DETECT_H

#include <iostream>
#include "sample_comm_nnie.h"

#if __cplusplus
extern "C" {
#endif

typedef struct tagIPC_IMAGE {
    HI_U64 u64PhyAddr;
    HI_U64 u64VirAddr;
    HI_U32 u32Width;
    HI_U32 u32Height;
    HI_U32 u32Stride;
} IPC_IMAGE;

class parking_detect {
public:
    HI_S32 ParkingDetectLoad(HI_VOID);
    HI_S32 ParkingDetectUnload(HI_VOID);
    /*
     * 停车检测推理
     * Parking detect calculation
     */
    HI_S32 ParkingDetectCal(VIDEO_FRAME_INFO_S *srcFrm);
};

#ifdef __cplusplus
}
#endif
#endif
