#ifndef APP_CALLBACKS_H
#define APP_CALLBACKS_H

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


void on_any_event(GPIOButton *btn, BtnEvent ev);
void F1_short_press(GPIOButton *btn, BtnEvent ev);
void F1_long_press(GPIOButton *btn, BtnEvent ev);
void F2_short_press(GPIOButton *btn, BtnEvent ev);
void F2_long_press(GPIOButton *btn, BtnEvent ev);


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif