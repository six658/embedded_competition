#ifndef AUDIO_TEST_H
#define AUDIO_TEST_H

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#include "hi_type.h"

// 原有的API
void AudioTest(int num, int quitFd);

// 只保留这一个需要导出的函数
HI_S32 SAMPLE_AUDIO_AdecAo(int num, int quitFd);

// 移除以下三个函数的声明，因为它们在hand_classify.c中是static的
// HI_S32 InitializeAudioSystem(void);
// HI_VOID UninitializeAudioSystem(void);
// HI_S32 PlayAudioFile(HI_U32 audioNum);

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif /* End of #ifndef AUDIO_TEST_H */