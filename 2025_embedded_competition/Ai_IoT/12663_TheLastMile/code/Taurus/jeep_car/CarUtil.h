#ifndef CARVIDEO_H
#define CARVIDEO_H

#include <stdint.h>
#include <unistd.h>
#include <sys/ioctl.h>
#include <stdatomic.h>
#include <fcntl.h>
#include "sample_comm.h"
#include <semaphore.h>

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

#define DETECT_N 8
#define AUDIO_SEND_ON // 音频传输

extern HI_BOOL g_Quit;
extern pthread_mutex_t g_exit_mutex;
extern pthread_cond_t  g_exit_cond;
extern HI_BOOL g_yolo_on;
extern HI_BOOL g_audio_send;
extern HI_BOOL g_audio_recv;
extern sem_t g_audio_sem;
extern sem_t g_audioRecv_sem;
extern CarUartFd;
extern int g_audioSend_Port;

#define EPT_FILE "/mnt/log.txt"
// 定义EPT宏，用于写日志
#define EPT(fmt, ...) do { \
    if (eptfile) {\
        fprintf(eptfile, fmt, ##__VA_ARGS__);\
        fflush(eptfile);\
    }\
} while (0)
extern FILE *eptfile; // 日志文件

void init_log();
void close_log();
int check_internet_connection();
int NetWork_Init();














#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif