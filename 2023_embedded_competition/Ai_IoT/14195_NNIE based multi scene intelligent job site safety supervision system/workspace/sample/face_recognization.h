/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#ifndef SAMPLE_SVP_MAIN_H
#define SAMPLE_SVP_MAIN_H

#include "hi_type.h"
// #include <iostream>
// #include <opencv2/core.hpp>
// #include <opencv2/highgui.hpp>
// #include <opencv2/imgproc.hpp>
//#include <opencv2/core/core_c.h>
//#include <opencv2/highgui/highgui_c.h>
//#include <opencv2/imgproc/imgproc_c.h>
#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* __cplusplus */


// int* SAMPLE_SVP_NNIE_Face_Cnn(void);
// int* SAMPLE_SVP_NNIE_Face_Cnn(HI_CHAR* path);
int* SAMPLE_SVP_NNIE_Face_Cnn(void);
int* SAMPLE_SVP_NNIE_Face_Cnn2(void);
void SAMPLE_SVP_NNIE_Retinaface_Cnn(void);
//void SAMPLE_SVP_NNIE_Sleep_Cnn(void);
// double get_sim(int feat1[], int feat2[]);
// double get_sim(int feat1[], int feat2[],double * res);
void get_sim(int feat1[], int feat2[],double * res);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */

#endif /* SAMPLE_SVP_MAIN_H */
