#ifndef CARAUDIO_H
#define CARAUDIO_H

#include <stdint.h>
#include <time.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <fcntl.h>
#include "sample_comm.h"
#include <poll.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <sys/fcntl.h>
#include "acodec.h"
#include "audio_aac_adp.h"
#include "audio_dl_adp.h"
#include "hi_resampler_api.h"
#if defined(HI_VQE_USE_STATIC_MODULE_REGISTER)
#include "hi_vqe_register_api.h"
#endif
#include "sdk.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

// 管道配置参数
#define AUDIO_PIPE_PATH "/userdata/audio_pipe.aac"
// #define AUDIO_PIPE_PATH "/mnt/0704.aac"
#define PIPE_BUFFER_SIZE (1024 * 1024 * 1) // 1MB缓冲区
#define PIPE_PERMISSIONS 0666
#define FFMPEG_CMD "ffmpeg -rtsp_transport udp -i \"rtsp://192.140.166.104:554/app/audio_stream\" " \
                   "-vn -c:a aac -ar 48000 -ac 1 -f adts -loglevel debug pipe:1 > " AUDIO_PIPE_PATH

#define SAMPLE_DBG(s32Ret)                                                      \
do {                                                                            \
    printf("s32Ret = %#x, fuc:%s, line:%d\n", s32Ret, __FUNCTION__, __LINE__);  \
} while (0)

void audio_pipe_init();
void destroy_audio_pipe();
HI_VOID SAMPLE_AUDIO_AddLibPath(HI_VOID);
void Audio_Init(void);
void Audio_DeInit(void);
HI_S32 AUDIO_AiAenc(HI_VOID);
HI_S32 clear_Audio_Resource(HI_S32 s32AencChnCnt,AUDIO_DEV AiDev,HI_S32 s32AiChnCnt);
HI_S32 AUDIO_AdecAo(HI_VOID);
#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif