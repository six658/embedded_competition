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
#include <stdint.h>
#include <sys/timerfd.h>
#include "CarTimer.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */

extern HI_BOOL g_bRecordingEnabled;// 是否允许录制
extern HI_BOOL g_bIsRecording;     // 是否正在录制
extern MP4FileHandle g_hMP4File;   // 当前MP4文件句柄
extern MP4TrackId g_videoTrack;    // 当前视频轨道ID
extern int g_fps;                  // 视频帧率统计
extern int g_detect_1s;            // 1s内检测到的目标次数
// 定时器线程函数
static void* timer_thread(void *data) 
{
    HighPrecisionTimer *timer = (HighPrecisionTimer*)data;
    fd_set rfds;
    int ret;
    
    while (timer->running) {
        FD_ZERO(&rfds);
        FD_SET(timer->timerfd, &rfds);
        
        // 等待定时器触发
        ret = select(timer->timerfd + 1, &rfds, NULL, NULL, NULL);
        if (ret == -1) {
            perror("select failed");
            break;
        }
        
        if (FD_ISSET(timer->timerfd, &rfds)) {
            uint64_t exp;
            ssize_t s = read(timer->timerfd, &exp, sizeof(uint64_t));
            if (s != sizeof(uint64_t)) {
                perror("read failed");
                continue;
            }
            
            // 调用回调函数
            if (timer->callback) {
                timer->callback(timer->arg);
            }
        }
    }
    
    return NULL;
}

/**
 * 创建高精度定时器
 * @param interval_sec 定时器间隔（秒）
 * @param interval_nsec 定时器间隔（纳秒）
 * @param callback 定时器回调函数
 * @param arg 回调函数参数
 * @return 成功返回HighPrecisionTimer指针，失败返回NULL
 */
HighPrecisionTimer* high_precision_timer_create(unsigned int interval_sec, unsigned int interval_nsec, void (*callback)(void *arg), void *arg)
{
    HighPrecisionTimer *timer = (HighPrecisionTimer*)malloc(sizeof(HighPrecisionTimer));
    if (!timer) {
        perror("malloc failed");
        return NULL;
    }
    
    // 初始化结构体
    memset(timer, 0, sizeof(HighPrecisionTimer));
    timer->callback = callback;
    timer->arg = arg;
    timer->running = 1;
    
    // 创建timerfd
    timer->timerfd = timerfd_create(CLOCK_MONOTONIC, TFD_NONBLOCK);
    if (timer->timerfd == -1) {
        perror("timerfd_create failed");
        free(timer);
        return NULL;
    }
    
    // 设置定时器参数
    struct itimerspec its;
    memset(&its, 0, sizeof(its));
    its.it_interval.tv_sec = interval_sec;
    its.it_interval.tv_nsec = interval_nsec;
    its.it_value.tv_sec = interval_sec;  // 首次触发时间
    its.it_value.tv_nsec = interval_nsec;
    
    if (timerfd_settime(timer->timerfd, 0, &its, NULL) == -1) {
        perror("timerfd_settime failed");
        close(timer->timerfd);
        free(timer);
        return NULL;
    }
    
    // 创建定时器线程
    if (pthread_create(&timer->thread, NULL, timer_thread, timer) != 0) {
        perror("pthread_create failed");
        close(timer->timerfd);
        free(timer);
        return NULL;
    }
    
    return timer;
}

/**
 * 销毁高精度定时器
 * @param timer 定时器对象
 * @return 成功返回0，失败返回-1
 */
int high_precision_timer_destroy(HighPrecisionTimer *timer)
{
    if (!timer) return -1;
    
    // 停止定时器线程
    timer->running = 0;
    
    // 关闭timerfd，这将使select返回
    close(timer->timerfd);
    
    // 等待线程结束
    // pthread_join(timer->thread, NULL);
    
    // 释放内存
    free(timer);
    
    return 0;
}

/**
 * 创建一个1秒定时器（便捷函数）
 * @param callback 定时器回调函数
 * @param arg 回调函数参数
 * @return 成功返回定时器指针，失败返回NULL
 */
HighPrecisionTimer* create_one_second_timer(void (*callback)(void *arg), void *arg) 
{
    return high_precision_timer_create(1, 0, callback, arg);
}

// 示例回调函数
void timer_1s_callback(void *arg) 
{
    // printf("Timer triggered! Second: %d\n", *((int*)arg));
    // (*((int*)arg))++;
    // printf("FPS: %d\n", g_fps);
    if(g_detect_1s >= DETECT_N){
        SAMPLE_PRT("检测到了目标\n");
    }
    g_detect_1s = 0;
    g_fps = 0;
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */