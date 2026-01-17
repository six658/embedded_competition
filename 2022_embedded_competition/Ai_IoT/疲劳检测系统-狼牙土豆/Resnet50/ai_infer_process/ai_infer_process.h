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

#ifndef AI_INFER_PROCESS_H
#define AI_INFER_PROCESS_H

#include <stdint.h>
#include "sample_comm_nnie.h"

#if __cplusplus
extern "C"
{
#endif

#define HI_PER_BASE 100
#define HI_OVEN_BASE 2 // Even base

    /* rect box */
    typedef struct RectBox
    {
        int xmin;
        int xmax;
        int ymin;
        int ymax;
    } RectBox;

    /* recognized number information */
    typedef struct RecogNumInfo
    {
        uint32_t num;   // Recognized numeric value, 0~9
        uint32_t score; // The credibility score of a number, the value range of which is defined by a specific model
    } RecogNumInfo;

    /* plug related information */
    typedef struct AiPlugLib
    {
        int width;
        int height;
        uintptr_t model;
    } AiPlugLib;

    /* Information of detected objects */
    typedef struct DetectObjInfo
    {
        int cls;     // The category of the object, an integer> 0
        RectBox box; // The rectangular area of the object (pixels)
        float score; // Object's credibility score
    } DetectObjInfo;

    // /* SSD software parameter */
    // typedef struct hiSAMPLE_SVP_NNIE_SSD_SOFTWARE_PARAM_S
    // {
    //     /* ----------------- Model Parameters --------------- */
    //     HI_U32 au32ConvHeight[12];
    //     HI_U32 au32ConvWidth[12];
    //     HI_U32 au32ConvChannel[12];
    //     /* ----------------- PriorBox Parameters --------------- */
    //     HI_U32 au32PriorBoxWidth[6];
    //     HI_U32 au32PriorBoxHeight[6];
    //     HI_FLOAT af32PriorBoxMinSize[6][1];
    //     HI_FLOAT af32PriorBoxMaxSize[6][1];
    //     HI_U32 u32MinSizeNum;
    //     HI_U32 u32MaxSizeNum;
    //     HI_U32 u32OriImHeight;
    //     HI_U32 u32OriImWidth;
    //     HI_U32 au32InputAspectRatioNum[6];
    //     HI_FLOAT af32PriorBoxAspectRatio[6][2];
    //     HI_FLOAT af32PriorBoxStepWidth[6];
    //     HI_FLOAT af32PriorBoxStepHeight[6];
    //     HI_FLOAT f32Offset;
    //     HI_BOOL bFlip;
    //     HI_BOOL bClip;
    //     HI_S32 as32PriorBoxVar[4];
    //     /* ----------------- Softmax Parameters --------------- */
    //     HI_U32 au32SoftMaxInChn[6];
    //     HI_U32 u32SoftMaxInHeight;
    //     HI_U32 u32ConcatNum;
    //     HI_U32 u32SoftMaxOutWidth;
    //     HI_U32 u32SoftMaxOutHeight;
    //     HI_U32 u32SoftMaxOutChn;
    //     /* ----------------- DetectionOut Parameters --------------- */
    //     HI_U32 u32ClassNum;
    //     HI_U32 u32TopK;
    //     HI_U32 u32KeepTopK;
    //     HI_U32 u32NmsThresh;
    //     HI_U32 u32ConfThresh;
    //     HI_U32 au32DetectInputChn[6];
    //     HI_U32 au32ConvStride[6];
    //     SVP_MEM_INFO_S stPriorBoxTmpBuf;
    //     SVP_MEM_INFO_S stSoftMaxTmpBuf;
    //     SVP_DST_BLOB_S stClassRoiNum;
    //     SVP_DST_BLOB_S stDstRoi;
    //     SVP_DST_BLOB_S stDstScore;
    //     SVP_MEM_INFO_S stGetResultTmpBuf;
    // } SAMPLE_SVP_NNIE_SSD_SOFTWARE_PARAM_S;

    int SsdCreate(SAMPLE_SVP_NNIE_CFG_S **model, const char *modelFile);

#ifdef __cplusplus
}
#endif
#endif
