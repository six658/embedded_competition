#ifndef CARTIMER_H
#define CARTIMER_H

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

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif /* End of #ifdef __cplusplus */


// 定时器结构体
typedef struct {
    int timerfd;
    void (*callback)(void *arg);
    void *arg;
    pthread_t thread;
    int running;
} HighPrecisionTimer;

HighPrecisionTimer* create_one_second_timer(void (*callback)(void *arg), void *arg);
int high_precision_timer_destroy(HighPrecisionTimer *timer);
HighPrecisionTimer* high_precision_timer_create(unsigned int interval_sec, unsigned int interval_nsec, void (*callback)(void *arg), void *arg);

void timer_1s_callback(void *arg);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif