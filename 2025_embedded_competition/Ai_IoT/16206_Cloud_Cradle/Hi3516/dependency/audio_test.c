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
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include <pthread.h>
#include <errno.h>
#include <signal.h>
#include <sys/eventfd.h>
#include "audio_test.h"
#include "hi_resampler_api.h"
#include "sample_comm.h"
#include "acodec.h"
#include "audio_aac_adp.h"
#include "audio_dl_adp.h"
#include "audio_mp3_adp.h"
#include "sample_comm_ive.h"
#include "sample_media_ai.h"
#include "pthread.h"
static PAYLOAD_TYPE_E gs_enPayloadType = PT_AAC;
static HI_BOOL gs_bAioReSample = HI_FALSE;
static HI_BOOL gs_bUserGetMode = HI_FALSE;
static HI_BOOL gs_bAoVolumeCtrl = HI_FALSE;
static AUDIO_SAMPLE_RATE_E g_in_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
static AUDIO_SAMPLE_RATE_E g_out_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
/*
 * 0：关闭，1：录音，2：保留，3：talkv2
 * 0: close, 1: record, 2:reserved, 3:talkv2
 */
static HI_U32 g_ai_vqe_type = 1;
static HI_BOOL g_sample_audio_exit = HI_FALSE;

static AI_RECORDVQE_CONFIG_S g_ai_record_vqe_attr;
static AI_TALKVQEV2_CONFIG_S g_ai_talkv2_vqe_attr;
pthread_mutex_t thread_mutex = PTHREAD_MUTEX_INITIALIZER;
/*
 * 函数：添加动态加载路径
 * function : Add dynamic load path
 */
#ifndef HI_VQE_USE_STATIC_MODULE_REGISTER
static HI_VOID SAMPLE_AUDIO_AddLibPath(HI_VOID)
{
    HI_S32 s32Ret;
    HI_CHAR aszLibPath[FILE_NAME_LEN] = {0};
#if defined(__HuaweiLite__) && (!defined(__OHOS__))
    s32Ret = snprintf_s(aszLibPath, FILE_NAME_LEN, FILE_NAME_LEN - 1, "/sharefs/");
    if (s32Ret <= EOK)
    {
        printf("\n snprintf_s fail! ret = 0x%x", s32Ret);
        return;
    }
#else
#endif
    s32Ret = Audio_Dlpath(aszLibPath);
    if (s32Ret != HI_SUCCESS)
    {
        printf("%s: add lib path %s failed\n", __FUNCTION__, aszLibPath);
    }
    return;
}
#endif

static hi_void sample_audio_adec_ao_init_param(AIO_ATTR_S *attr)
{
    attr->enSamplerate = AUDIO_SAMPLE_RATE_48000;
    attr->u32FrmNum = FPS_30;
    attr->enBitwidth = AUDIO_BIT_WIDTH_16;
    attr->enWorkmode = AIO_MODE_I2S_MASTER;
    attr->enSoundmode = AUDIO_SOUND_MODE_STEREO;
    attr->u32ChnCnt = 2; /* 2: chn num */
    attr->u32ClkSel = 1;
    attr->enI2sType = AIO_I2STYPE_INNERCODEC;
    attr->u32PtNumPerFrm = AACLC_SAMPLES_PER_FRAME;
    attr->u32EXFlag = 0;

    gs_bAioReSample = HI_FALSE;
    g_in_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
    g_out_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
}

static HI_VOID SAMPLE_AUDIO_AdecAoInner(char *filePath, AUDIO_DEV AoDev, AO_CHN AoChn, ADEC_CHN AdChn, uint16_t delay)
{
    HI_S32 s32Ret;
    FILE *pfd = NULL;

    s32Ret = SAMPLE_COMM_AUDIO_AoBindAdec(AoDev, AoChn, AdChn);
    if (s32Ret != HI_SUCCESS)
    {

        return;
    }

    pfd = fopen(filePath, "rb");
    if (pfd == NULL)
    {
        SAMPLE_CHECK_EXPR_GOTO(pfd == NULL, ADECAO_ERR0,
                               "SAMPLE_AUDIO_OpenAdecFile_AAC FAIL, ret=%#x\n", s32Ret);
    }

    s32Ret = SAMPLE_COMM_AUDIO_CreateTrdFileAdec(AdChn, pfd);
    if (s32Ret != HI_SUCCESS)
    {
        fclose(pfd);
        pfd = HI_NULL;

        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, ADECAO_ERR0,
                               "SAMPLE_COMM_AUDIO_CreateTrdFileAdec FAIL, ret=%#x\n", s32Ret);
    }

    printf("bind adec:%d to ao(%d,%d) ok \n", AdChn, AoDev, AoChn);

    usleep(100000 * delay); // delay in seconds

    s32Ret = SAMPLE_COMM_AUDIO_DestroyTrdFileAdec(AdChn);

ADECAO_ERR0:
    s32Ret = SAMPLE_COMM_AUDIO_AoUnbindAdec(AoDev, AoChn, AdChn);

    return;
}

/*
 * 函数：文件 —> 音频解码 -> 音频输出
 * function : file -> Adec -> Ao
 */
static HI_S32 SAMPLE_AUDIO_AdecAo(char *filePath, uint16_t delay)
{
    HI_S32 s32Ret, s32AoChnCnt;
    const AO_CHN AoChn = 0;
    const ADEC_CHN AdChn = 0;
    AIO_ATTR_S stAioAttr;
    AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;

    sample_audio_adec_ao_init_param(&stAioAttr);

    s32Ret = SAMPLE_COMM_AUDIO_StartAdec(AdChn, gs_enPayloadType);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, ADECAO_ERR3,
                           "SAMPLE_COMM_AUDIO_StartAdec FAIL, ret=%#x\n", s32Ret);

    s32AoChnCnt = stAioAttr.u32ChnCnt;
    s32Ret = SAMPLE_COMM_AUDIO_StartAo(AoDev, s32AoChnCnt, &stAioAttr, g_in_sample_rate, gs_bAioReSample);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, ADECAO_ERR2,
                           "SAMPLE_COMM_AUDIO_StartAo FAIL, ret=%#x\n", s32Ret);

    s32Ret = SAMPLE_COMM_AUDIO_CfgAcodec(&stAioAttr);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, ADECAO_ERR1,
                           "SAMPLE_COMM_AUDIO_CfgAcodec FAIL, ret=%#x\n", s32Ret);

    SAMPLE_AUDIO_AdecAoInner(filePath, AoDev, AoChn, AdChn, delay);

ADECAO_ERR1:
    s32Ret = SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, gs_bAioReSample);

ADECAO_ERR2:
    s32Ret = SAMPLE_COMM_AUDIO_StopAdec(AdChn);

ADECAO_ERR3:
    return s32Ret;
}

static hi_void sample_audio_ai_ao_init_param(AIO_ATTR_S *attr)
{
    attr->enSamplerate = AUDIO_SAMPLE_RATE_48000;
    attr->enBitwidth = AUDIO_BIT_WIDTH_16;
    attr->enWorkmode = AIO_MODE_I2S_MASTER;
    attr->enSoundmode = AUDIO_SOUND_MODE_STEREO;
    attr->u32EXFlag = 0;
    attr->u32FrmNum = FPS_30;
    attr->u32PtNumPerFrm = AACLC_SAMPLES_PER_FRAME;
    attr->u32ChnCnt = 2; /* 2: chn num */
    attr->u32ClkSel = 1;
    attr->enI2sType = AIO_I2STYPE_INNERCODEC;

    gs_bAioReSample = HI_FALSE;
    /*
     * 如果需要，配置ao resample
     * Config ao resample attr if needed
     */
    if (gs_bAioReSample == HI_TRUE)
    {
        g_out_sample_rate = AUDIO_SAMPLE_RATE_32000; // ai 48k -> 32k
        g_in_sample_rate = AUDIO_SAMPLE_RATE_32000;  // ao 32k -> 48k
    }
    else
    {
        g_in_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
        g_out_sample_rate = AUDIO_SAMPLE_RATE_BUTT;
    }

    gs_bUserGetMode = (gs_bAioReSample == HI_TRUE) ? HI_TRUE : HI_FALSE;
}

static HI_VOID SAMPLE_AUDIO_AiAoInner(AUDIO_DEV AiDev, AI_CHN AiChn, AUDIO_DEV AoDev, AO_CHN AoChn)
{
    HI_S32 s32Ret;

    /*
     * 绑定AI到AO通道
     * Bind AI to AO channel
     */
    if (gs_bUserGetMode == HI_TRUE)
    {
        s32Ret = SAMPLE_COMM_AUDIO_CreateTrdAiAo(AiDev, AiChn, AoDev, AoChn);
        if (s32Ret != HI_SUCCESS)
        {

            return;
        }
    }
    else
    {
        s32Ret = SAMPLE_COMM_AUDIO_AoBindAi(AiDev, AiChn, AoDev, AoChn);
        if (s32Ret != HI_SUCCESS)
        {

            return;
        }
    }
    printf("ai(%d,%d) bind to ao(%d,%d) ok\n", AiDev, AiChn, AoDev, AoChn);

    if (gs_bAoVolumeCtrl == HI_TRUE)
    {
        s32Ret = SAMPLE_COMM_AUDIO_CreateTrdAoVolCtrl(AoDev);
        if (s32Ret != HI_SUCCESS)
        {

            SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, AIAO_ERR0,
                                   "SAMPLE_COMM_AUDIO_CreateTrdAoVolCtrl FAIL. s32Ret: 0x%x\n", s32Ret);
        }
    }

    if (gs_bAoVolumeCtrl == HI_TRUE)
    {
        s32Ret = SAMPLE_COMM_AUDIO_DestroyTrdAoVolCtrl(AoDev);
        if (s32Ret != HI_SUCCESS)
        {

            return;
        }
    }

AIAO_ERR0:
    if (gs_bUserGetMode == HI_TRUE)
    {
        s32Ret = SAMPLE_COMM_AUDIO_DestroyTrdAi(AiDev, AiChn);
        if (s32Ret != HI_SUCCESS)
        {
        }
    }
    else
    {
        s32Ret = SAMPLE_COMM_AUDIO_AoUnbindAi(AiDev, AiChn, AoDev, AoChn);
        if (s32Ret != HI_SUCCESS)
        {
        }
    }

    return;
}

/*
 * 函数：音频输入到音频输出
 * function : Ai -> Ao
 */
static HI_S32 SAMPLE_AUDIO_AiAo(HI_VOID)
{
    HI_S32 s32Ret;
    HI_S32 s32AiChnCnt;
    HI_S32 s32AoChnCnt;
    const AI_CHN AiChn = 0;
    const AO_CHN AoChn = 0;
    AIO_ATTR_S stAioAttr;
    AUDIO_DEV AiDev = SAMPLE_AUDIO_INNER_AI_DEV;
    AUDIO_DEV AoDev = SAMPLE_AUDIO_INNER_AO_DEV;

    sample_audio_ai_ao_init_param(&stAioAttr);

    /*
     * 启用AI通道
     * Enable AI channel
     */
    s32AiChnCnt = stAioAttr.u32ChnCnt;
    s32Ret = SAMPLE_COMM_AUDIO_StartAi(AiDev, s32AiChnCnt, &stAioAttr, g_out_sample_rate, gs_bAioReSample, NULL, 0);
    if (s32Ret != HI_SUCCESS)
    {

        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, AIAO_ERR3,
                               "SAMPLE_COMM_AUDIO_StartAi FAIL. s32Ret: 0x%x\n", s32Ret);
    }

    /*
     * 启动AO通道
     * Enable AO channel
     */
    s32AoChnCnt = stAioAttr.u32ChnCnt;
    s32Ret = SAMPLE_COMM_AUDIO_StartAo(AoDev, s32AoChnCnt, &stAioAttr, g_in_sample_rate, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS)
    {

        SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, AIAO_ERR2,
                               "SAMPLE_COMM_AUDIO_StartAo FAIL, ret=%#x\n", s32Ret);
    }

    /*
     * 配置内置的acodec
     * Config internal audio codec
     */
    s32Ret = SAMPLE_COMM_AUDIO_CfgAcodec(&stAioAttr);
    SAMPLE_CHECK_EXPR_GOTO(s32Ret != HI_SUCCESS, AIAO_ERR1,
                           "SAMPLE_COMM_AUDIO_CfgAcodec FAIL. s32Ret: 0x%x\n", s32Ret);

    SAMPLE_AUDIO_AiAoInner(AiDev, AiChn, AoDev, AoChn);

AIAO_ERR1:
    s32Ret = SAMPLE_COMM_AUDIO_StopAo(AoDev, s32AoChnCnt, gs_bAioReSample);
    if (s32Ret != HI_SUCCESS)
    {
    }

AIAO_ERR2:
    s32Ret = SAMPLE_COMM_AUDIO_StopAi(AiDev, s32AiChnCnt, gs_bAioReSample, HI_FALSE);
    if (s32Ret != HI_SUCCESS)
    {
    }

AIAO_ERR3:
    return s32Ret;
}

HI_S32 AudioInit()
{
    HI_S32 s32Ret = HI_SUCCESS;
    SAMPLE_AUDIO_AddLibPath();

    HI_MPI_AENC_AacInit();
    HI_MPI_ADEC_AacInit();
    return s32Ret;
}

/* 添加音频播放列表结构 */
typedef struct AudioNode
{
    char *filePath;
    uint16_t delay;
    struct AudioNode *next;
} AudioNode;

static AudioNode *g_audioHead = NULL;
static pthread_mutex_t g_audioMutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_t g_audioThread = 0;
static HI_BOOL g_audioThreadRunning = HI_FALSE;

/* 添加音频到播放列表 */
HI_S32 AudioPlayListAdd(const char *filePath, uint16_t delay)
{
    AudioNode *newNode = (AudioNode *)malloc(sizeof(AudioNode));
    if (newNode == NULL)
    {
        return HI_FAILURE;
    }

    newNode->filePath = strdup(filePath);
    newNode->delay = delay;
    newNode->next = NULL;

    pthread_mutex_lock(&g_audioMutex);

    if (g_audioHead == NULL)
    {
        g_audioHead = newNode;
    }
    else
    {
        AudioNode *current = g_audioHead;
        while (current->next != NULL)
        {
            current = current->next;
        }
        current->next = newNode;
    }

    pthread_mutex_unlock(&g_audioMutex);
    return HI_SUCCESS;
}

/* 音频播放线程函数 */
static void *AudioPlayThread(void *arg)
{
    while (g_audioThreadRunning)
    {
        pthread_mutex_lock(&g_audioMutex);
        AudioNode *current = g_audioHead;

        if (current != NULL)
        {
            g_audioHead = current->next;
            pthread_mutex_unlock(&g_audioMutex);

            SAMPLE_AUDIO_AdecAo(current->filePath, current->delay);

            free(current->filePath);
            free(current);
        }
        else
        {
            pthread_mutex_unlock(&g_audioMutex);
            usleep(100000); // 100ms检查间隔
        }
    }
    return NULL;
}
HI_S32 AudioDeInit()
{
    HI_MPI_AENC_AacDeInit();
    HI_MPI_ADEC_AacDeInit();

    return HI_SUCCESS;
}

HI_S32 AudioPlaySystemInit()
{
    AudioInit();
    if (g_audioThreadRunning)
    {
        return HI_SUCCESS;
    }

    g_audioThreadRunning = HI_TRUE;
    if (pthread_create(&g_audioThread, NULL, AudioPlayThread, NULL) != 0)
    {
        g_audioThreadRunning = HI_FALSE;
        return HI_FAILURE;
    }

    return HI_SUCCESS;
}

/* 停止音频播放系统 */
HI_S32 AudioPlaySystemDeinit()
{
    if (!g_audioThreadRunning)
    {
        return HI_SUCCESS;
    }

    g_audioThreadRunning = HI_FALSE;
    pthread_join(g_audioThread, NULL);

    /* 清空播放列表 */
    pthread_mutex_lock(&g_audioMutex);
    AudioNode *current = g_audioHead;
    while (current != NULL)
    {
        AudioNode *temp = current;
        current = current->next;
        free(temp->filePath);
        free(temp);
    }
    g_audioHead = NULL;
    AudioDeInit();
    pthread_mutex_unlock(&g_audioMutex);

    return HI_SUCCESS;
}

void play_sound(enum audio_resource sound)
{
    const char *filePath = NULL;
    uint16_t delay = 0;

    switch (sound)
    {
    case bootSound:
        filePath = "/userdata/resources/bootSound.aac";
        delay = 70;
        break;
    case testSound:
        filePath = "/userdata/resources/testSound.aac";
        delay = 10;
        break;
    case errorSound:
        filePath = "/userdata/resources/errorSound.aac";
        delay = 10;
        break;
    case operation_succeed:
        filePath = "/userdata/resources/operation_succeed.aac";
        delay = 10;
        break;
    case operation_failed:
        filePath = "/userdata/resources/operation_failed.aac";
        delay = 9;
        break;
    case alert:
        filePath = "/userdata/resources/alert.aac";
        delay = 60;
        break;
    default:
        printf("Invalid sound resource\n");
        return;
    }

    AudioPlayListAdd(filePath, delay);
}
