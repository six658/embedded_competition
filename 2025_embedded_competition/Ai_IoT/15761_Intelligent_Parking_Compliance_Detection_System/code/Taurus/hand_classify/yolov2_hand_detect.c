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

#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>

#include "sample_comm_nnie.h"
#include "ai_infer_process.h"
#include "sample_media_ai.h"

#ifdef __cplusplus
#if __cplusplus
extern "C"
{
#endif
#endif /* End of #ifdef __cplusplus */

#define MODEL_FILE_HAND "/userdata/models/hand_classify/Electric_bike_inst.wk"
#define PIRIOD_NUM_MAX 49
#define DETECT_OBJ_MAX 32

    static uintptr_t g_handModel = 0; // yolov2的模型

    static HI_S32 Yolo2FdLoad(uintptr_t *model) // 主函数10
    {
        SAMPLE_SVP_NNIE_CFG_S *self = NULL;
        HI_S32 ret;
        printf("loading yolov5...");
        ret = Yolo2Create(&self, MODEL_FILE_HAND); // 支线1.31
        *model = ret < 0 ? 0 : (uintptr_t)self;
        SAMPLE_PRT("Yolo2FdLoad ret:%d\n", ret);
        // HI_ASSERT(0);

        return ret;
    }

    HI_S32 HandDetectInit()
    {
        return Yolo2FdLoad(&g_handModel);
    }

    static HI_S32 Yolo2FdUnload(uintptr_t model)
    {
        Yolo2Destory((SAMPLE_SVP_NNIE_CFG_S *)model);
        return 0;
    }

    HI_S32 HandDetectExit()
    {
        return Yolo2FdUnload(g_handModel);
    }

    static HI_S32 HandDetect(uintptr_t model, IVE_IMAGE_S *srcYuv, DetectObjInfo boxs[]) // 主函数12
    {
        SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S *)model;
        int objNum;
        int ret = Yolo2CalImg(self, srcYuv, boxs, DETECT_OBJ_MAX, &objNum); // yolov2模型， 图像， bbox，32 // detect max obj，int？
        if (ret < 0)
        {
            SAMPLE_PRT("Hand detect Yolo2CalImg FAIL, for cal FAIL, ret:%d\n", ret);
            return ret;
        }

        return objNum;
    }

    HI_S32 HandDetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[]) // 主函数11 srcYuv是图像
    {
        int ret = HandDetect(g_handModel, srcYuv, resArr);
        return ret;
    }

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
