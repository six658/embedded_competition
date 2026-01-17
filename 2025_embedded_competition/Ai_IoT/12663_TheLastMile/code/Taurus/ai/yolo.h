#ifndef YOLO_H
#define YOLO_H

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

// #define MODEL_FILE    "/userdata/models/hand_classify/hand_detect.wk" // darknet framework wk model
// #define MODEL_FILE    "/userdata/models/hand_classify/vis2019.wk" // darknet framework wk model
// #define MODEL_FILE    "/userdata/models/hand_classify/tank_detect.wk" // darknet framework wk model
#define MODEL_FILE    "/userdata/models/hand_classify/yolov2_16B.wk" // darknet framework wk model
// #define MODEL_FILE    "/userdata/models/hand_classify/yolov2_32B.wk" // darknet framework wk model
typedef struct _AI_PARA_S {
    VPSS_GRP VpssGrp; // AI所用的VPSS组
    VPSS_CHN VpssChn; // AI所用的VPSS通道
    VENC_CHN VencChn; // AI处理后视频帧发送给的编码通道号
} AI_PARA_S;

HI_VOID* Yolo_GetVpssChnFrame(HI_VOID* arg);



#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* End of #ifdef __cplusplus */

#endif