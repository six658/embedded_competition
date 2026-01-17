/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef OSD_IMG_H
#define OSD_IMG_H

#include "hi_common.h"
#include "sample_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 递归互斥锁初始化 */
HI_S32 RecurMutexInit(void);

/* 字符串转换函数 */
HI_S32 HiStrxfrm(char* dest, const char* src, HI_U32 dest_size);

/* 文字区域初始化 */
HI_S32 TxtRgnInit(HI_U32 handle, HI_U32 width, HI_U32 height);

/* OSD库初始化 */
HI_S32 OsdLibInit(void);

/* OSD库反初始化 */
HI_S32 OsdLibDeinit(void);

/* 显示文字 */
HI_S32 OsdShowText(const char* text, HI_U32 x, HI_U32 y, HI_U32 color);

/* 清除文字 */
HI_S32 OsdClearText(void);

/* 显示姿势检测结果 */
HI_S32 OsdShowPostureResult(const char* result, HI_U32 confidence);

#ifdef __cplusplus
}
#endif

#endif // OSD_IMG_H 