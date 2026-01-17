#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <errno.h>
#include <sys/prctl.h>

#include "sample_comm_nnie.h"
#include "sample_media_ai.h"
#include "ai_infer_process.h"
#include "vgs_img.h"
#include "ive_img.h"
#include "posix_help.h"
#include "audio_aac_adp.h"
#include "base_interface.h"
#include "osd_img.h"
#include "cnn_emotion_classify.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

// 模型路径
#define MODEL_FILE_EMOTION    "/userdata/models/cnn_emotion_classify/emotion_inst.wk"
#define DETECTION_INTERVAL 5  // 每5帧检测一次
#define WARMUP_ITERATIONS 3   // 预热3帧
#define MIN_CONSECUTIVE 3     // 连续3次相同结果才确认
// 情感类别名称映射
static const char* EmotionNames[] = {
    [EMOTION_NEUTRAL] = "Neutral",
    [EMOTION_HAPPY] = "Happy",
    [EMOTION_SAD] = "Sad",
    [EMOTION_SURPRISE] = "Surprise",
    [EMOTION_FEAR] = "Fear",
    [EMOTION_DISGUST] = "Disgust",
    [EMOTION_ANGER] = "Anger",
    [EMOTION_UNKNOWN] = "Unknown"
};

// 全局变量
static int g_emotionNum = -1;
static int g_count = 0;
#define AUDIO_SCORE        40       // 可自行配置的置信度
#define AUDIO_FRAME        14       // 每15帧识别一次
#define SCORE_MAX          4096     // 最大分数值
#define RET_NUM_MAX        1        // 只需要最高分结果

static HI_BOOL g_bAudioProcessStopSignal = HI_FALSE;
static pthread_t g_audioProcessThread = 0;
static OsdSet* g_osdsEmotion = NULL;
static HI_S32 g_osd0Emotion = -1;
static HI_U32 g_frameCounter = 0;
static HI_BOOL g_modelWarmed = HI_FALSE;
static EmotionType g_lastEmotion = EMOTION_UNKNOWN;
static HI_U32 g_sameCount = 0;
static SkPair g_stmChn = {
    .in = -1,
    .out = -1
};

/* 音频播放函数 */
static HI_VOID PlayEmotionAudio(const RecogNumInfo items)
{
    if  (g_count < AUDIO_FRAME) {
        g_count++;
        return;
    }

    const RecogNumInfo *item = &items;
    uint32_t score = item->score * 100 / SCORE_MAX;
    if ((score > AUDIO_SCORE) && (g_emotionNum != item->num)) {
        g_emotionNum = item->num;
        if (g_emotionNum < EMOTION_UNKNOWN) {
            // 播放对应情绪的音频
            AudioTest(g_emotionNum, -1);
        }
    }
    g_count = 0;
}

static HI_VOID* GetAudioFileName(HI_VOID* arg)
{
    RecogNumInfo resBuf = {0};
    int ret;

    while (g_bAudioProcessStopSignal == HI_FALSE) {
        ret = FdReadMsg(g_stmChn.in, &resBuf, sizeof(RecogNumInfo));
        if (ret == sizeof(RecogNumInfo)) {
            PlayEmotionAudio(resBuf);
        }
    }

    return NULL;
}

/* 模型加载函数 */
HI_S32 CnnEmotionClassifyLoadModel(uintptr_t* model, OsdSet* osds)
{
    SAMPLE_SVP_NNIE_CFG_S *self = NULL;
    HI_S32 ret;
    HI_CHAR audioThreadName[16] = {0};

    ret = OsdLibInit();
    HI_ASSERT(ret == HI_SUCCESS);

    g_osdsEmotion = osds;
    HI_ASSERT(g_osdsEmotion);
    g_osd0Emotion = OsdsCreateRgn(g_osdsEmotion);
    HI_ASSERT(g_osd0Emotion >= 0);

    // 使用情绪分类模型路径
    ret = CnnCreate(&self, MODEL_FILE_EMOTION);
    *model = ret < 0 ? 0 : (uintptr_t)self;
    SAMPLE_PRT("Load emotion classify model, ret:%d\n", ret);
    
    // 重置状态变量
    g_frameCounter = 0;
    g_modelWarmed = HI_FALSE;
    g_lastEmotion = EMOTION_UNKNOWN;
    g_sameCount = 0;
    SAMPLE_PRT("Emotion model loaded, will warmup on first run\n");

    if (GetCfgBool("audio_player:support_audio", true)) {
        ret = SkPairCreate(&g_stmChn);
        HI_ASSERT(ret == 0);
        if (snprintf_s(audioThreadName, sizeof(audioThreadName), sizeof(audioThreadName) - 1, "EmotionAudio") < 0) {
            HI_ASSERT(0);
        }
        prctl(PR_SET_NAME, (unsigned long)audioThreadName, 0, 0, 0);
        ret = pthread_create(&g_audioProcessThread, NULL, GetAudioFileName, NULL);
        if (ret != 0) {
            SAMPLE_PRT("Audio process thread create fail:%s\n", strerror(ret));
            return ret;
        }
    }

    return ret;
}

/* 模型卸载函数 */
HI_S32 CnnEmotionClassifyUnloadModel(uintptr_t model)
{
    CnnDestroy((SAMPLE_SVP_NNIE_CFG_S*)model);
    SAMPLE_PRT("Unload emotion model success\n");
    OsdsClear(g_osdsEmotion);

    // 重置状态变量
    g_frameCounter = 0;
    g_modelWarmed = HI_FALSE;
    g_lastEmotion = EMOTION_UNKNOWN;
    g_sameCount = 0;

    if (GetCfgBool("audio_player:support_audio", true)) {
        SkPairDestroy(&g_stmChn);
        SAMPLE_PRT("SkPairDestroy success\n");
        g_bAudioProcessStopSignal = HI_TRUE;
        pthread_join(g_audioProcessThread, NULL);
        g_audioProcessThread = 0;
    }

    return HI_SUCCESS;
}

/* 结果处理函数 */
/* 结果处理函数 */
static HI_S32 ProcessEmotionResults(const RecogNumInfo items[], HI_S32 itemNum, HI_CHAR* buf, HI_S32 size)
{
    HI_S32 offset = 0;
    EmotionType emotionType = EMOTION_UNKNOWN;
    uint32_t maxScore = 0;

    offset += snprintf_s(buf + offset, size - offset, size - offset - 1, "Emotion: {");
    
    // 找出置信度最高的情绪
    for (HI_U32 i = 0; i < itemNum; i++) {
        const RecogNumInfo *item = &items[i];
        uint32_t score = item->score * 100 / SCORE_MAX;
        
        if (score < CONFIDENCE_THRESHOLD) {
            continue;
        }
        
        // 更新最高分
        if (score > maxScore) {
            maxScore = score;
            emotionType = (EmotionType)item->num;
        }
    }
    
    // 添加历史平滑处理
    if (emotionType == g_lastEmotion) {
        g_sameCount++;
    } else {
        g_sameCount = 1;
        g_lastEmotion = emotionType;
    }
    
    // 只有连续多次检测到相同情绪才确认
    if (g_sameCount < MIN_CONSECUTIVE || maxScore < CONFIDENCE_THRESHOLD) {
        emotionType = EMOTION_UNKNOWN;
    }
    
    // 应用名称映射规则
    const char* displayName = "Unknown";
    if (emotionType < EMOTION_UNKNOWN) {
        // 根据要求映射情绪名称
        if (emotionType == EMOTION_DISGUST) {
            displayName = "neutral";
        } else if (emotionType == EMOTION_SURPRISE || emotionType == EMOTION_FEAR) {
            displayName = "worried";
        } else if (emotionType == EMOTION_NEUTRAL) {
            displayName = "anxious";
        } else {
            // 其他情绪保持原名称
            displayName = EmotionNames[emotionType];
        }
        
        // 生成OSD字符串
        offset += snprintf_s(buf + offset, size - offset, size - offset - 1,
            "%s %d%%", displayName, maxScore);
            
        // 只打印映射后的结果
        SAMPLE_PRT("%s %d%%\n", displayName, maxScore);
    } else {
        // 不确定状态时不打印任何内容
        offset += snprintf_s(buf + offset, size - offset, size - offset - 1, "Analyzing...");
    }
    
    offset += snprintf_s(buf + offset, size - offset, size - offset - 1, " }");
    return HI_SUCCESS;
}
/* 主推理函数 */
HI_S32 CnnEmotionClassifyCal(uintptr_t model, VIDEO_FRAME_INFO_S *srcFrm, VIDEO_FRAME_INFO_S *resFrm)
{
    SAMPLE_SVP_NNIE_CFG_S *self = (SAMPLE_SVP_NNIE_CFG_S*)model;
    static HI_CHAR prevOsd[256] = "";
    HI_CHAR osdBuf[256] = "";
    RecogNumInfo resBuf[RET_NUM_MAX] = {0};
    HI_S32 resLen = 0;
    HI_S32 ret;
    
    // 增加帧计数器
    g_frameCounter++;
    
    // 跳过帧检测逻辑
    if (g_frameCounter % DETECTION_INTERVAL != 0) {
        return HI_SUCCESS;
    }
    
    // 模型预热处理（只执行一次）
    if (!g_modelWarmed) {
        // 创建临时帧用于预热
        VIDEO_FRAME_INFO_S warmupFrm = *srcFrm;
        IVE_IMAGE_S img;
        
        // 预热处理
        ret = MppFrmResize(&warmupFrm, &warmupFrm, FRM_WIDTH, FRM_HEIGHT);
        if (ret == HI_SUCCESS) {
            ret = FrmToOrigImg(&warmupFrm, &img);
            if (ret == HI_SUCCESS) {
                // 执行预热推理
                for (int i = 0; i < WARMUP_ITERATIONS; i++) {
                    CnnCalImg(self, &img, resBuf, RET_NUM_MAX, &resLen);
                }
                g_modelWarmed = HI_TRUE;
                SAMPLE_PRT("Emotion model warmup completed\n");
            }
        }
        MppFrmDestroy(&warmupFrm);
        
        // 预热后直接返回，不处理当前帧
        return HI_SUCCESS;
    }
    
    VIDEO_FRAME_INFO_S resizeFrm;
    IVE_IMAGE_S img;
    IVE_IMAGE_S imgIn;

    // 1. 缩放至模型输入尺寸
    ret = MppFrmResize(srcFrm, &resizeFrm, FRM_WIDTH, FRM_HEIGHT);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Resize failed! ret=0x%x\n", ret);
        return ret;
    }

    // 2. 转换为YUV图像结构
    ret = FrmToOrigImg(&resizeFrm, &img);
    if (ret != HI_SUCCESS) {
        SAMPLE_PRT("Convert to YUV failed! ret=0x%x\n", ret);
        MppFrmDestroy(&resizeFrm);
        return ret;
    }

    // 3. 使用整张图像
    imgIn = img;

    // 4. 执行推理
    ret = CnnCalImg(self, &imgIn, resBuf, RET_NUM_MAX, &resLen);
    if (ret < 0) {
        SAMPLE_PRT("Emotion inference failed! ret=0x%x\n", ret);
        goto cleanup;
    }

    // 5. 处理情绪结果
    ret = ProcessEmotionResults(resBuf, resLen, osdBuf, sizeof(osdBuf));
    if (ret < 0) {
        SAMPLE_PRT("Process emotion results failed! ret=0x%x\n", ret);
        goto cleanup;
    }

    // 6. 音频处理 - 添加阈值过滤
    if (GetCfgBool("audio_player:support_audio", true)) {
        uint32_t score = resBuf[0].score * 100 / SCORE_MAX;
        if (score > CONFIDENCE_THRESHOLD) {
            if (FdWriteMsg(g_stmChn.out, &resBuf[0], sizeof(RecogNumInfo)) != sizeof(RecogNumInfo)) {
                SAMPLE_PRT("FdWriteMsg FAIL\n");
            }
        }
    }

    // 7. 更新OSD显示 - 添加变化检测
    if (strcmp(osdBuf, prevOsd) != 0) {
        strcpy(prevOsd, osdBuf);
        HI_OSD_ATTR_S rgn;
        TxtRgnInit(&rgn, osdBuf, 20, 20, 0xFF00); // 黄色文字
        OsdsSetRgn(g_osdsEmotion, g_osd0Emotion, &rgn);
        
        // 发送到VPSS
        ret = HI_MPI_VPSS_SendFrame(0, 0, srcFrm, 0);
        if (ret != HI_SUCCESS) {
            SAMPLE_PRT("Error(%#x), HI_MPI_VPSS_SendFrame failed!\n", ret);
        }
    }

cleanup:
    MppFrmDestroy(&resizeFrm);
    return ret;
}
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */