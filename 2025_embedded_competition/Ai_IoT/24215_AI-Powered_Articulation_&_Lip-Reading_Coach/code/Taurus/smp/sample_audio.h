/*
 * Copyright (c) 2022 HiSilicon (Shanghai) Technologies CO., LIMITED.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef SAMPLE_AUDIO_H
#define SAMPLE_AUDIO_H

#include "hi_type.h"
#include "sample_comm.h"

#ifdef __cplusplus
extern "C" {
#endif

/* 函数声明 */
HI_S32 SAMPLE_AUDIO_AiAenc(HI_VOID);
HI_S32 SAMPLE_AUDIO_AdecAo(HI_VOID);
HI_S32 SAMPLE_AUDIO_AiAo(HI_VOID);
HI_S32 SAMPLE_AUDIO_AiToAoSysChn(HI_VOID);
HI_S32 SAMPLE_AUDIO_AiVqeProcessAo(HI_VOID);
HI_S32 SAMPLE_AUDIO_AiHdmiAo(HI_VOID);
HI_S32 SAMPLE_AUDIO_RecvAndPlay(HI_VOID);

/* main_inner 函数可用于替代 main() 启动音频模块 */
HI_VOID main_inner(hi_u32 index);

/* 打印使用帮助 */
HI_VOID SAMPLE_AUDIO_Usage(HI_VOID);

/* 信号处理函数 */
void SAMPLE_AUDIO_HandleSig(HI_S32 signo);

#if defined(HI_VQE_USE_STATIC_MODULE_REGISTER)
/* VQE 模块注册函数 */
HI_S32 SAMPLE_AUDIO_RegisterVQEModule(HI_VOID);
#endif

#ifdef __cplusplus
}
#endif

#endif // SAMPLE_AUDIO_H