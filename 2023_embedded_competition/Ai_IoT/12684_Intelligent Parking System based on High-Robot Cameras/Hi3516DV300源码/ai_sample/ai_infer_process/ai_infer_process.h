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
#include <opencv2/core.hpp>
#include <opencv2/highgui.hpp>
#include <opencv2/imgproc.hpp>
#include <opencv2/dnn.hpp>
#include "sample_comm_nnie.h"
#include "yolo_post.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

/*
 * 与插件有关的信息
 * Plug related information
 */
typedef struct AiPlugLib {
    int width;
    int height;
    int load_flag;
    SAMPLE_SVP_NNIE_MODEL_S model;
    SAMPLE_SVP_NNIE_PARAM_S param;
    SAMPLE_SVP_NNIE_CFG_S cfg;
} AiPlugLib;

extern char *cls_names[];

class ai_infer_pro {
public:
    HI_S32 Yolo3Create(const char* modelFile);
    HI_VOID Yolo3Destory(HI_VOID);
    HI_S32 Yolo3CalImg(cv::Mat& imgRGB);
    HI_S32 Yolo5Create(const char* modelFile);
    HI_VOID Yolo5Destory(HI_VOID);
    HI_S32 Yolo5CalImg(cv::Mat& imgRGB, std::vector<Object>& objects);
    HI_S32 PlateNetCreate(const char* modelFile);
    HI_VOID PlateNetDestory(HI_VOID);
    HI_S32 PlateNetCalImg(cv::Mat& imgRGB, std::vector<int>& result);
};

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif
