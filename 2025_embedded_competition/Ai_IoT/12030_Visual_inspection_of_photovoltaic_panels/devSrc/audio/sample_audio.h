#ifndef SAMPLE_AUDIO_H
#define SAMPLE_AUDIO_H

#include "hi_type.h"

typedef struct {

    int fileIndex;
} AudioThreadArg;

HI_VOID *QHMU_AUDIO_AdecAo(HI_VOID *arg);

HI_VOID QHMU_AUDIO_DEV_Init(HI_VOID);
HI_VOID QHMU_AUDIO_DEV_Deinit(HI_VOID);

#endif