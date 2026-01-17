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
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define MODEL_FILE_HAND    "/userdata/models/us/new_car_detection_inst.wk" // darknet framework wk model
#define PIRIOD_NUM_MAX     49 // Logs are printed when the number of targets is detected
#define DETECT_OBJ_MAX     16 // detect max obj

static uintptr_t g_handModel = 0;

//载入模型，传入参数为模型的指针
static HI_S32 Yolo2FdLoad(uintptr_t* model)
{
    //定义一个结构体指针，该结构体用于存储配置NINE模型的参数
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    //定义一个int类型的变量ret
    HI_S32 ret;
    //传入一个结构体二级指针，以及指向wk模型的绝对路径的指针，返回flag
    ret = Yolo2Create(&self, MODEL_FILE_HAND);
    //若flag为0，表示模型加载成功，将self指针传给model
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("Yolo2FdLoad ret:%d\n", ret);

    return ret;
}

//执行载入模型函数完成初始化
HI_S32 HandDetectInit()
{
    return Yolo2FdLoad(&g_handModel);
}

//模型去初始化，传入的参数为模型
static HI_S32 Yolo2FdUnload(uintptr_t model)
{
    Yolo2Destory((SAMPLE_SVP_NNIE_CFG_S*)model);
    return 0;
}

//通过执行模型去初始化函数完成模型的退出
HI_S32 HandDetectExit()
{
    return Yolo2FdUnload(g_handModel);
}

static HI_S32 HandDetect(uintptr_t model, IVE_IMAGE_S *srcYuv, DetectObjInfo boxs[])
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    int objNum;
    // 对一帧yuv图片进行推理，self为模型配置指针， srcYuv为指向源照片，长宽等信息的结构体指针
    // boxs为存储推理结果的种类，框的坐标以及置信度的结构体
    // DETECT_OBJ_MAX为最大检测目标数量
    // objnum是满足置信度阈值的所有的检测物体数量，这里传的是指向objnum的int型指针
    int ret = Yolo2CalImg(self, srcYuv, boxs, DETECT_OBJ_MAX, &objNum);
    if (ret < 0) {
        SAMPLE_PRT("Hand detect Yolo2CalImg FAIL, for cal FAIL, ret:%d\n", ret);
        return ret;
    }

    return objNum;
}

// 通过执行HandDetect函数进行图片推理，传入存储图片内存地址以及长宽的结构体指针srcYuv
// resArr[]是结构体指针，用于存储所有的检测结果
// 返回的ret表示检测到的满足阈值的对象的总数
HI_S32 HandDetectCal(IVE_IMAGE_S *srcYuv, DetectObjInfo resArr[])
{
    int ret = HandDetect(g_handModel, srcYuv, resArr);
    return ret;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */
