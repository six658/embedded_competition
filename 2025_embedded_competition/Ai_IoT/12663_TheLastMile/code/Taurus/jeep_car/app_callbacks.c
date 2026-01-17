#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <poll.h>
#include <sys/time.h>
#include <sys/select.h>
#include <errno.h>
#include <math.h>
#include <sys/prctl.h>
#include <limits.h>
#include "sample_comm.h"
#include "hi_mipi_tx.h"
#include "CarUtil.h"
#include "autoconf.h"
#include "../rtsp_lib/rtsp_demo.h"
#include "CarLcd.h"
#include "CarButton.h"
#include "app_callbacks.h"
#include "../mp4_lib/mp4v2.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

extern HI_BOOL g_bRecordingEnabled;// 是否允许录制
extern HI_BOOL g_bIsRecording;     // 是否正在录制
extern MP4FileHandle g_hMP4File;   // 当前MP4文件句柄
extern MP4TrackId g_videoTrack;    // 当前视频轨道ID


// 不要加 static，让它在整个程序都可见
void on_any_event(GPIOButton *btn, BtnEvent ev)
{
    const char *names[] = {"NONE","PRESSED","RELEASED","SHORT","LONG"};
    printf("[ANY ] GPIO%d: %s\n", btn->pin, names[ev]);
}

void F1_short_press(GPIOButton *btn, BtnEvent ev)
{
    if (ev==BTN_EVT_SHORT_PRESS)
        printf("[SHORT] 按键F1 短按！\n");
}

void F1_long_press(GPIOButton *btn, BtnEvent ev)
{
    if (ev==BTN_EVT_LONG_PRESS){
        printf("[LONG] ----------按键F1长按,准备退出程序----------\n", btn->pin);
        pthread_mutex_lock(&g_exit_mutex);  // 上锁
        g_Quit = HI_TRUE;                   // 程序退出标志
        pthread_cond_signal(&g_exit_cond);  // 发送条件变量
        pthread_mutex_unlock(&g_exit_mutex);// 解锁
    }
}

void F2_short_press(GPIOButton *btn, BtnEvent ev)
{
    if (ev==BTN_EVT_SHORT_PRESS){
        g_yolo_on = !g_yolo_on;
        if(g_yolo_on)
            printf("[SHORT] 按键F2 短按:打开yolo\n");
        else
            printf("[SHORT] 按键F2 短按:关闭yolo\n");
    }
        
}

void F2_long_press(GPIOButton *btn, BtnEvent ev)
{
    if (ev==BTN_EVT_LONG_PRESS){
        // 切换录制状态
        g_bRecordingEnabled = !g_bRecordingEnabled;
        if (g_bRecordingEnabled) {
            printf("[LONG] 按键F2长按:开始录制视频,g_bRecordingEnabled = %d\n",g_bRecordingEnabled);
        }
        else{
            printf("[LONG] 按键F2长按:停止录制视频,g_bRecordingEnabled = %d\n",g_bRecordingEnabled);
        }
    }
}



#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */